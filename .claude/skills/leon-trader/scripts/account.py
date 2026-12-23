"""Planner, Risk Guard, Practice Broker, Watcher, Coach. No real orders: there is no broker code here."""
import datetime as dt
import math

from core import (NY, Stop, both, chart, cutoff, load, save, session, usd_per)
from signals import breakout, closed_bars


def make_plan(sym, t, cfg, level=None, stop=None, reward=2.0):
    c = chart(sym)
    bars = closed_bars(c["bars"], t)
    hit = breakout(bars, level)
    if not hit:
        raise Stop("The first 15 minutes are not finished yet, so there is no plan to make.")
    if hit["i"] is None:
        raise Stop("%s has not broken out. It needs a 5-minute close above %.2f (now %.2f)." % (sym, hit["line"], bars[-1]["c"]))
    entry = c["price"]
    if level and not stop:
        raise Stop("A plan at your own level needs a stop. Add --stop PRICE.")
    stop = stop or math.floor((hit["high"] + hit["low"]) / 2 * 100) / 100
    risk = entry - stop
    if entry <= hit["line"] and not level:
        raise Stop("%s has fallen back under %.2f. The breakout failed, so no plan." % (sym, hit["line"]))
    if risk <= 0:
        raise Stop("The stop must be below the price (%.2f)." % entry)
    if risk / entry < .001:
        raise Stop("The stop is too close. Normal wobble would hit it.")
    if reward <= 0:
        raise Stop("The reward must be more than zero.")
    return {"symbol": sym, "setup": "level" if level else "breakout", "made": t.isoformat(), "entry": round(entry, 2),
            "stop": round(stop, 2), "target": round(entry + reward * risk, 2), "reward_risk": reward,
            "broke_at": (hit["bar"]["t"] + dt.timedelta(minutes=5)).isoformat(), "line": round(hit["line"], 2)}


def book():
    return load("book.json", {"open": [], "closed": []})


def day_of(text):
    return dt.datetime.fromisoformat(text).astimezone(NY).date()


def fees(cfg, shares, *prices):
    """Broker fees in USD for one order at each price."""
    return sum(min(max(cfg["fee_minimum_usd"], cfg["fee_per_share_usd"] * shares), .01 * shares * p) for p in prices)


def health(cfg, b, today):
    """How the account is doing: % below its best, losses in a row today, money lost this week."""
    run = best = cfg["budget"]
    for x in b["closed"]:
        run += x["pnl"]
        best = max(best, run)
    row = 0
    for x in reversed([x for x in b["closed"] if day_of(x["closed"]) == today]):
        if x["pnl"] >= 0:
            break
        row += 1
    monday = today - dt.timedelta(today.weekday())
    week = sum(max(-x["pnl"], 0) for x in b["closed"] if day_of(x["closed"]) >= monday)
    return round((1 - run / best) * 100, 2) if best else 0, row, week


def cash(cfg, b):
    return cfg["budget"] + sum(x["pnl"] for x in b["closed"]) - sum(x["cost"] for x in b["open"])


def guard(plan, price, fx, cfg, b, t, room=0.9):
    """Size the trade, then check every rule. Money is in the account currency.

    Sizing aims at 90% of the max loss, so a small price move before the fill cannot push it over.
    """
    no, today = [], t.date()
    per = (price - plan["stop"]) / fx
    if per <= 0:
        raise Stop("The price is already at or under the stop. This trade is over.")
    worth = cash(cfg, b) + sum(x["cost"] for x in b["open"])
    down, row, week = health(cfg, b, today)
    aim = cfg["max_loss_per_trade"] * room * (.5 if down >= cfg["slow_down_pct"] else 1)
    limits = {"max loss per trade": aim / per,
              "biggest position": worth * cfg["max_position_pct"] / 100 * fx / price,
              "cash after your buffer": (cash(cfg, b) - worth * cfg["cash_buffer_pct"] / 100) * fx / price}
    decided = min(limits, key=limits.get)
    shares = max(math.floor(limits[decided] + 1e-9), 0)
    cost = lambda n: fees(cfg, n, price, plan["stop"]) / fx
    while shares and shares * per + cost(shares) > aim + 1e-9:
        shares -= 1
    risk = shares * per + cost(shares)
    rr = (shares * (plan["target"] - price) / fx - fees(cfg, shares, price, plan["target"]) / fx) / risk if shares else 0
    if down >= cfg["stop_trading_pct"]:
        no.append("the account is %.1f%% below its best. Review your trades before any new one" % down)
    if row >= cfg["max_losses_in_a_row"]:
        no.append("%d losses in a row today. Stop for the day" % row)
    if shares and cost(shares) / (shares * per) * 100 > cfg["max_fee_pct_of_risk"]:
        no.append("fees are %.0f%% of the planned loss. The trade is too small to be worth it" % (cost(shares) / (shares * per) * 100))
    if shares < 1:
        no.append("zero shares fit your limits (%s)" % decided)
    if shares and rr < cfg["min_reward_risk"] - .005:
        no.append("after fees, reward is only %.2f times the risk; your minimum is %s" % (rr, cfg["min_reward_risk"]))
    if plan["symbol"] in cfg["blocked"]:
        no.append("%s is on your blocked list" % plan["symbol"])
    if day_of(plan["made"]) != today:
        no.append("the plan is from another day")
    s = session(today)
    if not s or not s[0] <= t < s[1]:
        no.append("the market is closed")
    elif not cutoff(today, cfg["entry_from"]) <= t <= cutoff(today, cfg["entry_until"]):
        no.append("outside your entry hours")
    opened = [x for x in b["open"] + b["closed"] if day_of(x["opened"]) == today]
    if len(opened) >= cfg["max_trades_per_day"]:
        no.append("you already made %d trades today" % len(opened))
    if len(b["open"]) >= cfg["max_open_trades"]:
        no.append("you already have %d trades open" % len(b["open"]))
    if any(x["symbol"] == plan["symbol"] for x in b["open"]):
        no.append("you already hold %s" % plan["symbol"])
    used = sum(x["risk"] for x in b["open"]) + sum(max(-x["pnl"], 0) for x in b["closed"] if day_of(x["closed"]) == today)
    if used + risk > cfg["max_loss_per_day"] + .005:
        no.append("could take today's loss past your daily limit (%.2f used of %s)" % (used, cfg["max_loss_per_day"]))
    if week + sum(x["risk"] for x in b["open"]) + risk > cfg["max_loss_per_week"] + .005:
        no.append("could take this week's loss past your weekly limit (%.2f lost so far)" % week)
    return {"half_size": down >= cfg["slow_down_pct"], "fees": round(cost(shares), 2), "symbol": plan["symbol"], "shares": shares, "price": round(price, 2), "stop": plan["stop"], "target": plan["target"],
            "cost": round(shares * price / fx, 2), "risk": round(risk, 2), "reward_risk": round(rr, 2), "decided_by": decided,
            "fx": round(fx, 5), "pass": not no, "blocks": no, "made": t.isoformat()}


def quote(sym, t):
    c = chart(sym)
    if not c["price"] or not c["time"] or t - c["time"] > dt.timedelta(minutes=15):
        raise Stop("The latest price for %s is too old to use." % sym)
    return c["price"], c["source"]


def check(t, cfg):
    plan = load("plan.json")
    if not plan:
        raise Stop("No plan yet. Make one first: plan SYMBOL.")
    price, source = quote(plan["symbol"], t)
    ticket = dict(guard(plan, price, usd_per(cfg["currency"]), cfg, book(), t), source=source)
    save("ticket.json", ticket)
    return ticket


def buy(t, cfg, sym, shares):
    """Fill a practice buy. The caller names the stock and size the user said yes to."""
    k, plan = load("ticket.json"), load("plan.json")
    if not k or not plan or not k["pass"]:
        raise Stop("There is no passed ticket. Run check first.")
    if (sym, shares) != (k["symbol"], k["shares"]):
        raise Stop("That does not match the ticket (%d %s)." % (k["shares"], k["symbol"]))
    if t - dt.datetime.fromisoformat(k["made"]) > dt.timedelta(minutes=10):
        raise Stop("The ticket is over 10 minutes old. Run check again and ask again.")
    b, fx = book(), usd_per(cfg["currency"])
    fill = quote(sym, t)[0] * (1 + cfg["slippage_pct"] / 100)
    again = guard(plan, fill, fx, cfg, b, t, room=1)
    if again["blocks"] or again["shares"] < shares:
        raise Stop("The price moved and the trade no longer fits (%s). Run check again." %
                   ("; ".join(again["blocks"]) or "too many shares"))
    pos = {"symbol": sym, "shares": shares, "entry": round(fill, 4), "stop": k["stop"], "target": k["target"], "fx": fx,
           "cost": round(shares * fill / fx, 2), "risk": round((shares * (fill - k["stop"]) + fees(cfg, shares, fill, k["stop"])) / fx, 2),
           "opened": t.isoformat(), "setup": plan["setup"], "verdict": plan.get("verdict")}
    b["open"].append(pos)
    save("book.json", b)
    save("ticket.json", None)
    return pos


def close(b, pos, price, at, why, cfg, fx=None):
    if why != "target":
        price *= 1 - cfg["slippage_pct"] / 100
    fx = fx or pos["fx"]
    pnl = pos["shares"] * price / fx - pos["cost"] - fees(cfg, pos["shares"], pos["entry"], price) / fx
    done = dict(pos, exit=round(price, 4), closed=at.isoformat(), why=why, pnl=round(pnl, 2),
                r=round(pnl / pos["risk"], 2))
    b["open"].remove(pos)
    b["closed"].append(done)
    return done


def settle(pos, bars, flat_clock):
    """Walk the bars since entry. Returns (price, time, why) or None while the trade is still on."""
    start = dt.datetime.fromisoformat(pos["opened"])
    for x in bars:
        s = session(x["t"].date())
        if x["t"] < start or not s or not s[0] <= x["t"] < s[1]:
            continue
        if x["t"] >= cutoff(day_of(pos["opened"]), flat_clock):
            return x["o"], x["t"], "end of day"
        if x["l"] <= pos["stop"]:
            return min(x["o"], pos["stop"]), x["t"], "stop"
        if x["h"] >= pos["target"]:
            return pos["target"], x["t"], "target"
    return None


def update(t, cfg):
    """Close any practice trade that hit its stop, target or closing time."""
    b, news = book(), []
    if not b["open"]:
        return b, news, {}
    fx, prices = usd_per(cfg["currency"]), {}
    for pos in list(b["open"]):
        recent = t - dt.datetime.fromisoformat(pos["opened"]) < dt.timedelta(days=5)
        c = chart(pos["symbol"], *(("5d", "1m") if recent else ("60d", "5m")))
        step = dt.timedelta(minutes=1 if recent else 5)
        end = settle(pos, [x for x in c["bars"] if x["t"] + step <= t], cfg["flat_by"])
        if end:
            news.append(close(b, pos, end[0], end[1], end[2], cfg, fx))
        else:
            prices[pos["symbol"]] = c["price"]
    if news:
        save("book.json", b)
    return b, news, prices


def sell(t, cfg, sym):
    b, news, _ = update(t, cfg)
    pos = next((x for x in b["open"] if x["symbol"] == sym), None)
    if not pos:
        raise Stop("You do not hold %s in the practice account." % sym)
    s = session(t.date())
    if not s or not s[0] <= t < s[1]:
        raise Stop("The market is closed.")
    done = close(b, pos, quote(sym, t)[0], t, "sold by you", cfg, usd_per(cfg["currency"]))
    save("book.json", b)
    return done


# ---------------------------------------------------------------- alerts

def alerts(t):
    rules, rang = load("alerts.json", []), []
    waiting = [r for r in rules if not r.get("rang")]
    if not waiting:
        return rang
    price = {}
    for s in {r["symbol"] for r in waiting}:
        c = chart(s)
        price[s] = (c["price"], (c["price"] / c["prev"] - 1) * 100)
    for r in waiting:
        p, move = price[r["symbol"]]
        if (r["kind"] == "above" and p >= r["value"]) or (r["kind"] == "below" and p <= r["value"]) \
                or (r["kind"] == "move" and abs(move) >= r["value"]):
            r["rang"] = t.isoformat()
            rang.append("%s is at %.2f (%+.2f%% today): your '%s %s' alert" % (r["symbol"], p, move, r["kind"], r["value"]))
    if rang:
        save("alerts.json", rules)
    return rang


# ---------------------------------------------------------------- coach

def coach(b):
    c = b["closed"]
    if not c:
        return {"trades": 0, "notes": ["No finished practice trades yet."]}
    rs = [x["r"] for x in c]
    wins = [x for x in c if x["pnl"] > 0]
    top = low = run = 0.0
    for x in c:
        run += x["pnl"]
        top = max(top, run)
        low = min(low, run - top)
    notes = []
    if len(c) < 30:
        notes.append("Only %d trades. Under 30 is too few to judge a method." % len(c))
    early = [x for x in c if x["why"] == "sold by you"]
    if len(early) > len(c) / 3:
        notes.append("You close many trades by hand (%d of %d). Check if that helps or hurts." % (len(early), len(c)))
    ignored = [x for x in c if x.get("verdict") in ("NO PROVEN EDGE", "LOSING RECORD", "NOT ENOUGH HISTORY")]
    if ignored:
        notes.append("%d of %d trades had no proven edge. Their total: %+.2f." % (len(ignored), len(c), sum(x["pnl"] for x in ignored)))
    if any(x["r"] < -1.3 for x in c):
        notes.append("At least one loss was much bigger than planned (a gap past the stop).")
    avg = sum(rs) / len(rs)
    if len(c) >= 30:
        notes.append("Do not move to real money: the average trade loses." if avg <= 0 else
                     "The average trade is positive. That is still a practice result, not a promise.")
    return {"trades": len(c), "wins": len(wins), "total": round(run, 2), "avg_r": round(avg, 2),
            "worst_drop": round(low, 2), "notes": notes}


# ---------------------------------------------------------------- performance review

def log_trade(cfg, sym, shares, entry, exit_, stop, opened, closed, fx):
    """Record a finished trade the user made elsewhere, such as an Interactive Brokers trial account."""
    if min(shares, entry, exit_) <= 0:
        raise Stop("Shares and prices must be above zero.")
    if closed < opened:
        raise Stop("The trade cannot close before it opened.")
    if stop is not None and not 0 < stop < entry:
        raise Stop("The stop must be below the buy price.")
    cost = fees(cfg, shares, entry, exit_)
    pnl = (shares * (exit_ - entry) - cost) / fx
    risk = (shares * (entry - stop) + cost) / fx if stop is not None else None
    row = {"symbol": sym, "shares": shares, "entry": entry, "exit": exit_, "stop": stop, "opened": opened.isoformat(),
           "closed": closed.isoformat(), "pnl": round(pnl, 2), "risk": risk and round(risk, 2), "r": round(pnl / risk, 2) if risk else None}
    rows = load("trial.json", [])
    if any(all(x[k] == row[k] for k in ("symbol", "shares", "entry", "exit", "opened", "closed")) for x in rows):
        raise Stop("That trade is already logged.")
    save("trial.json", sorted(rows + [row], key=lambda x: x["closed"]))
    return row


def review(rows, cfg):
    """What not to do, from the user's own finished trades."""
    dont, when = [], lambda x, k: dt.datetime.fromisoformat(x[k]).astimezone(NY)
    wins, losses = [x["pnl"] for x in rows if x["pnl"] > 0], [-x["pnl"] for x in rows if x["pnl"] < 0]
    add = lambda n, text: dont.append("%s (%d time%s)" % (text, n, "" if n == 1 else "s")) if n else None
    add(sum(x.get("stop") is None for x in rows), "Don't trade without a stop")
    add(sum(bool(x["risk"]) and x["risk"] > cfg["max_loss_per_trade"] * 1.02 for x in rows), "Don't risk more than your limit on one trade")
    add(sum(bool(x["risk"]) and x["pnl"] < -1.3 * x["risk"] for x in rows), "Don't let a loss run past your stop")
    add(sum(any(y["pnl"] < 0 and 0 <= (when(x, "opened") - when(y, "closed")).total_seconds() < 900 for y in rows if y is not x) for x in rows),
        "Don't jump into a new trade within 15 minutes of a loss")
    days = {}
    for x in rows:
        days[day_of(x["opened"])] = days.get(day_of(x["opened"]), 0) + 1
    add(sum(n > cfg["max_trades_per_day"] for n in days.values()), "Don't go over your trades-per-day limit")
    add(sum(day_of(x["opened"]) != day_of(x["closed"]) for x in rows), "Don't hold a day trade overnight")
    add(sum(not cutoff(day_of(x["opened"]), cfg["entry_from"]) <= when(x, "opened") <= cutoff(day_of(x["opened"]), cfg["entry_until"]) for x in rows),
        "Don't buy outside your entry hours")
    if wins and losses and sum(losses) / len(losses) > sum(wins) / len(wins):
        dont.append("Don't cut winners early: your average loss is bigger than your average win")
    return {"trades": len(rows), "wins": len(wins), "total": round(sum(x["pnl"] for x in rows), 2), "dont": dont}
