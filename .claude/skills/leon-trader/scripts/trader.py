#!/usr/bin/env python3
"""Leon Trader: a team of trading agents with a practice account. It cannot place real orders.

  trader.py clock                      is the US market open?
  trader.py mood                       is today a good day to trade at all?
  trader.py scout [SYMBOLS] [--daily] [--market]
  trader.py news SYMBOL...             headlines, and SEC filings if turned on
  trader.py timer SYMBOL [--level P]   waiting or triggered
  trader.py plan SYMBOL [--stop P] [--level P] [--reward 2]
  trader.py odds                       replay the plan 10,000 times
  trader.py sceptic                    the case against the plan
  trader.py advise [SYMBOLS]           the Trading Advisor: buy, watch or no trade
  trader.py check                      size it and check every rule
  trader.py buy SYMBOL SHARES          practice buy, after the user says yes
  trader.py sell SYMBOL                practice sell
  trader.py book                       practice account
  trader.py alert SYMBOL above|below|move VALUE   |   alert list   |   alert clear
  trader.py live [--minutes N]         the whole team, every 5 minutes
  trader.py earnings SYMBOL            quarterly numbers from the SEC
  trader.py congress [NAME] [--read N] stock trades by members of Congress
  trader.py ibkr SYMBOL PRICE --at EPOCH [--delayed]   save a price read from Interactive Brokers
  trader.py log SYMBOL SHARES BUY SELL --opened T --closed T [--stop P] [--fx R]   a finished trial trade
  trader.py review                     Risk Manager: how you did and what not to do
  trader.py coach                      what your results say
  trader.py settings [KEY=VALUE...]
"""
import argparse
import datetime as dt
import json
import sys
import time

import account
import odds as replay
import research
import signals
from core import broker_price as core_price, many
from core import SETTINGS, Stop, both, chart, closed_bars, cutoff, hhmm, load, next_open, now, save, session, settings, symbol, usd_per

SIGN = {"EUR": "€", "USD": "$", "GBP": "£"}


def money(x, cfg):
    return "%s%s%s" % ("-" if x < 0 else "", SIGN.get(cfg["currency"], cfg["currency"] + " "), format(abs(x), ",.2f"))


def say(*lines):
    for x in lines:
        print(x)


def clock(a, cfg, t):
    s = session(t.date())
    if s and s[0] <= t < s[1]:
        say("OPEN. Closes at %s." % both(s[1]))
    else:
        n = next_open(t)
        say("CLOSED. Opens %s at %s." % (n.strftime("%A %d %B"), both(n)))


def show_mood(m):
    say("MARKET MOOD: %s (score %+d)" % (m["mood"], m["score"]), *("  - " + w for w in m["why"]))


def mood(a, cfg, t):
    s = session(t.date())
    if not s or t < s[0]:
        say("Note: the market is not open. These are the last prices.")
    show_mood(signals.mood(t))


def show_hits(r, top):
    say("Looked at %d of %d stocks." % (r["quick"], r["asked"]))
    if r["skipped"] or r["unread"]:
        say("PARTIAL: %d quieter candidates not checked, %d could not be read." % (r["skipped"], r["unread"]))
    say("%d broke out and are holding. %d broke out and failed." % (len(r["hits"]), r["failed"]))
    for h in r["hits"][:top]:
        say("  %-5s grade %3d  $%.2f (%+.2f%% today)  line %.2f  broke %s" % (h["symbol"], h["grade"], h["price"], h["day_pct"], h["line"], h["at"]))
        if h["missing"]:
            say("        missing: " + ", ".join(h["missing"]))


def scout(a, cfg, t):
    names = [symbol(s) for s in a.symbols] or (signals.universe() if a.market else signals.BIG)
    if a.daily:
        r = signals.scout_daily(names, t)
        say("Read %d of %d stocks. %d match a daily setup." % (r["read"], r["asked"], len(r["hits"])))
        for h in r["hits"][:a.top]:
            say("  %-5s last close $%.2f  %s" % (h["symbol"], h["price"], "; ".join(h["setups"])))
    else:
        r = signals.scout_breakouts(names, t, signals.mood(t)["spy"])
        show_hits(r, a.top)
    save("scout.json", {"made": t.isoformat(), "hits": r["hits"]})
    say("A match is a chart pattern, not a tip. The grade ranks matches; it does not predict.")


def news(a, cfg, t):
    for s in map(symbol, a.symbols):
        found = research.headlines(s, t, a.hours)
        say("%s: %d headlines in %d hours" % (s, len(found), a.hours))
        for h in found[:a.top]:
            say("  %s  %s%s" % (h["when"].strftime("%d %b ") + both(h["when"]), h["title"], "  [%s]" % ", ".join(h["topics"]) if h["topics"] else ""), "      " + h["link"])
        try:
            for f in research.filings(s, cfg):
                say("  FILING %s: %s" % (f["day"], ", ".join(f["about"])))
        except Stop as e:
            say("  " + str(e))


def timer(a, cfg, t):
    sym = symbol(a.symbol)
    c = chart(sym)
    bars = closed_bars(c["bars"], t)
    hit = signals.breakout(bars, a.level)
    if not hit:
        raise Stop("NOT READY. The first 15 minutes of trading are not finished.")
    if hit["i"] is None:
        say("WAITING. %s last closed at %.2f. It needs a 5-minute close above %.2f (%.2f away)." % (sym, bars[-1]["c"], hit["line"], hit["line"] - bars[-1]["c"]))
        return
    at = hit["bar"]["t"] + dt.timedelta(minutes=5)
    late = int((t - at).total_seconds() // 60)
    held = bars[-1]["c"] > hit["line"]
    say("TRIGGERED at %s, price %.2f, line %.2f." % (both(at), hit["bar"]["c"], hit["line"]),
        "That was %d minutes ago. Price now %.2f: %s." % (late, c["price"], "still above the line" if held else "back under the line, so it FAILED"))
    if t > cutoff(t.date(), cfg["entry_until"]):
        say("It is past your last entry time today.")


def plan(a, cfg, t):
    p = account.make_plan(symbol(a.symbol), t, cfg, a.level, a.stop, a.reward)
    save("plan.json", p)
    save("ticket.json", None)
    say("PLAN %s" % p["symbol"], "  buy near  $%.2f" % p["entry"], "  stop      $%.2f" % p["stop"], "  target    $%.2f (%s times the risk)" % (p["target"], p["reward_risk"]),
        "  out by    %s" % both(cutoff(t.date(), cfg["flat_by"])), "A stop can fill at a worse price in a fast market.")


def need_plan():
    p = load("plan.json")
    if not p:
        raise Stop("No plan yet. Make one first: plan SYMBOL.")
    return p


def odds(a, cfg, t):
    p = need_plan()
    if account.day_of(p["made"]) != t.date():
        raise Stop("The plan is from another day. Make a new one.")
    r = replay.run(p, t, cutoff(t.date(), cfg["flat_by"]), a.runs)
    p["verdict"], p["odds"] = r["verdict"], r
    save("plan.json", p)
    say("ODDS for %s, %s replays from its last %d full days" % (p["symbol"], format(r["replays"], ","), r["days"]),
        "  target first  %.0f%%" % (r["sim"]["target"] * 100), "  stop first    %.0f%%" % (r["sim"]["stop"] * 100),
        "  neither       %.0f%%" % (r["sim"]["neither"] * 100), "  average       %+.2f times the risk" % r["sim_avg_r"])
    if r["past_trades"]:
        say("  real record   %d of %d past trades made money, average %+.2f times the risk" % (r["past_wins"], r["past_trades"], r["past_avg_r"]))
    say("VERDICT: %s (%s)" % (r["verdict"], r["why"]), "This looks back, not forward. News can break any pattern.")


def objections(p, m, t):
    """Every reason to say no to a plan."""
    against = []
    if m["mood"] != "FRIENDLY":
        against.append("The market mood is %s. Breakouts fail more easily without the market behind them." % m["mood"])
    c = chart(p["symbol"])
    bars = closed_bars(c["bars"], t)
    if bars:
        w = signals.vwap(bars)
        if c["price"] <= p["line"]:
            against.append("The price is back under the breakout line.")
        if w and c["price"] < w:
            against.append("Most of today's buyers are losing money (price is under today's average).")
        rel = signals.usual_volume(chart(p["symbol"], "5d", "5m")["bars"], bars)
        if rel and rel < 1:
            against.append("It is quieter than usual (%.1f times normal trading). Few people back this move." % rel)
        if c["price"] - p["entry"] > (p["entry"] - p["stop"]) * .3:
            against.append("The price has already run on from the plan. You would be chasing.")
    late = t - dt.datetime.fromisoformat(p["broke_at"])
    if late > dt.timedelta(minutes=60):
        against.append("The breakout is %d minutes old. That is stale." % (late.total_seconds() // 60))
    risky = research.warnings(p["symbol"], c["name"], t)
    if risky:
        against.append("Risky headlines today, read them first: " + " | ".join(h["title"] for h in risky[:3]))
    v = p.get("verdict")
    if v != "SOME EDGE IN THE PAST":
        against.append("The odds agent says: %s." % v if v else "Nobody has checked the odds yet.")
    return against


def sceptic(a, cfg, t):
    p = need_plan()
    against = objections(p, signals.mood(t), t)
    say("SCEPTIC on %s: %d reasons to say no" % (p["symbol"], len(against)), *("  - " + x for x in against))
    say("Advice: %s" % ("skip it" if len(against) >= 3 else "be careful" if against else "no strong objection. It can still lose."))


def decide(mood_word, passed, verdict, past_avg, against):
    """The Advisor's rule. BUY needs the rules, the record and the Sceptic to agree. Most days that is nobody."""
    if not passed or mood_word == "HOSTILE" or verdict == "LOSING RECORD" or len(against) >= 4:
        return "NO"
    if verdict == "SOME EDGE IN THE PAST" and len(against) <= 1:
        return "BUY"
    return "WATCH" if (past_avg or 0) > 0 and len(against) <= 3 else "NO"


def advise(a, cfg, t):
    m = signals.mood(t)
    b, closed, prices = account.update(t, cfg)
    say(*(finished(x, cfg) for x in closed))
    for x in b["open"]:
        say("HOLD %s: now $%.2f. Keep the stop at $%.2f and the target at $%.2f." % (x["symbol"], prices[x["symbol"]], x["stop"], x["target"]))
    if m["mood"] == "HOSTILE":
        say("ADVICE: NO NEW TRADE. The market is hostile today. Keeping your money is the right move.")
        return
    if t > cutoff(t.date(), cfg["entry_until"]):
        say("ADVICE: NO NEW TRADE. It is past your last entry time today.")
        return
    r = signals.scout_breakouts([symbol(x) for x in a.symbols] or signals.BIG, t, m["spy"])
    fx, looked = usd_per(cfg["currency"]), []
    def judge(h):
        try:
            p = account.make_plan(h["symbol"], t, cfg)
            o = replay.run(p, t, cutoff(t.date(), cfg["flat_by"]), 3000)
            p["verdict"], p["odds"] = o["verdict"], o
            price, source = account.quote(h["symbol"], t)
            k = dict(account.guard(p, price, fx, cfg, b, t), source=source)
            against = objections(p, m, t)
        except Stop as e:
            return "Could not judge %s: %s" % (h["symbol"], e)
        return decide(m["mood"], k["pass"], o["verdict"], o["past_avg_r"], against), against, h, p, k, o
    for x in many(judge, r["hits"][:a.top]):
        if isinstance(x, tuple):
            looked.append(x)
        else:
            say(x or "One stock could not be judged.")
    looked.sort(key=lambda x: ({"BUY": 0, "WATCH": 1, "NO": 2}[x[0]], len(x[1]), -x[2]["grade"]))
    say("Market %s. %d stocks broke out, %d judged in full." % (m["mood"], len(r["hits"]), len(looked)))
    if not looked or looked[0][0] == "NO":
        say("ADVICE: NO TRADE right now. Nothing is good enough.")
    else:
        word, against, h, p, k, o = looked[0]
        if word == "BUY":
            save("plan.json", p)
            save("ticket.json", k)
            say("ADVICE: PRACTICE BUY %d %s at about $%.2f" % (k["shares"], k["symbol"], k["price"]))
        else:
            say("ADVICE: WATCH %s, do not buy yet. It is the best of today's, but not proven." % h["symbol"])
        say("  stop $%.2f, target $%.2f, max loss %s" % (k["stop"], k["target"], money(k["risk"], cfg)),
            "  why: grade %d, %d of %d past trades made money, average %+.2f times the risk" % (h["grade"], o["past_wins"], o["past_trades"], o["past_avg_r"] or 0))
        say(*("  against: " + x for x in against))
    for word, against, h, p, k, o in looked[0 if not looked or looked[0][0] == "NO" else 1:]:
        say("  %s %s: %s" % ("also watch" if word != "NO" else "skip", h["symbol"], (k["blocks"] or against or ["less strong"])[0]))
    say("This is rule-based advice from past patterns. It can be wrong, and you decide.")


def check(a, cfg, t):
    k = account.check(t, cfg)
    say("%s: buy %d %s at about $%.2f" % ("PASS" if k["pass"] else "BLOCKED", k["shares"], k["symbol"], k["price"]),
        "  costs     %s" % money(k["cost"], cfg), "  max loss  %s if the stop fills at $%.2f" % (money(k["risk"], cfg) + " with fees", k["stop"]),
        "  target    $%.2f, reward %.2f times the risk" % (k["target"], k["reward_risk"]), "  size set by: %s   price from: %s%s" % (k["decided_by"], k["source"], " (HALF SIZE: the account is down)" if k["half_size"] else ""))
    say(*("  BLOCK: " + b for b in k["blocks"]))
    if k["pass"]:
        say("PRACTICE MONEY ONLY. Ask the user yes or no. If yes: buy %s %d" % (k["symbol"], k["shares"]))
    return 0 if k["pass"] else 1


def buy(a, cfg, t):
    p = account.buy(t, cfg, symbol(a.symbol), a.shares)
    say("PRACTICE BUY done: %d %s at $%.2f. Stop $%.2f, target $%.2f, max loss %s." %
        (p["shares"], p["symbol"], p["entry"], p["stop"], p["target"], money(p["risk"], cfg)))


def finished(x, cfg):
    return "CLOSED %s (%s) at $%.2f: %s, %+.2f times the risk" % (x["symbol"], x["why"], x["exit"], money(x["pnl"], cfg), x["r"])


def sell(a, cfg, t):
    say(finished(account.sell(t, cfg, symbol(a.symbol)), cfg))


def show_book(cfg, t):
    b, closed, prices = account.update(t, cfg)
    say(*(finished(x, cfg) for x in closed))
    say("PRACTICE ACCOUNT: cash %s, finished trades %d, total result %s" % (money(account.cash(cfg, b), cfg), len(b["closed"]), money(sum(x["pnl"] for x in b["closed"]), cfg)))
    for x in b["open"]:
        p = prices[x["symbol"]]
        say("  HOLDING %d %s: bought $%.2f, now $%.2f, stop $%.2f, target $%.2f, result so far %s" %
            (x["shares"], x["symbol"], x["entry"], p, x["stop"], x["target"], money(x["shares"] * (p - x["entry"]) / x["fx"], cfg)))


def book(a, cfg, t):
    say(*("ALERT: " + x for x in account.alerts(t)))
    show_book(cfg, t)


def alert(a, cfg, t):
    rules = load("alerts.json", [])
    if a.what == ["clear"]:
        save("alerts.json", [])
        say("All alerts removed.")
    elif a.what == ["list"]:
        say(*(["%s %s %s%s" % (r["symbol"], r["kind"], r["value"], " (already rang)" if r.get("rang") else "") for r in rules] or ["No alerts set."]))
    elif len(a.what) == 3 and a.what[1] in ("above", "below", "move"):
        try:
            value = float(a.what[2])
        except ValueError:
            raise Stop("'%s' is not a number." % a.what[2])
        rules.append({"symbol": symbol(a.what[0]), "kind": a.what[1], "value": value})
        save("alerts.json", rules)
        say("Alert set: %s %s %s. It is checked when 'live' or 'book' runs, not all the time." % (rules[-1]["symbol"], a.what[1], a.what[2]))
    else:
        raise Stop("Use: alert AMD above 480, alert AMD below 470, alert AMD move 3, alert list, or alert clear.")


def team(a, cfg, t):
    say("", "===== %s =====" % both(t))
    m = signals.mood(t)
    show_mood(m)
    for step in (lambda: say(*("ALERT: " + x for x in account.alerts(t))), lambda: show_book(cfg, t)):
        try:
            step()
        except Stop as e:
            say("Skipped: %s" % e)
    s = session(t.date())
    if t < s[0] + dt.timedelta(minutes=20):
        say("Breakouts start 20 minutes after the open.")
        return
    if t > cutoff(t.date(), cfg["entry_until"]):
        say("Past your last entry time. Only watching open trades now.")
        return
    names = [symbol(x) for x in a.symbols] or signals.BIG
    r = signals.scout_breakouts(names, t, m["spy"])
    show_hits(r, a.top)
    save("scout.json", {"made": t.isoformat(), "hits": r["hits"]})
    for h in r["hits"][:2]:
        risky = research.warnings(h["symbol"], h["name"], t)
        if risky:
            say("  NEWS %s: %s" % (h["symbol"], risky[0]["title"]))


def live(a, cfg, t):
    stop = t + dt.timedelta(minutes=a.minutes)
    while True:
        s = session(t.date())
        if not s or not s[0] <= t < s[1]:
            say("The market is closed.")
            clock(a, cfg, t)
            show_book(cfg, t)
            return
        try:
            team(a, cfg, t)
        except Stop as e:
            say("This round failed: %s" % e)
        sys.stdout.flush()
        wait = 300 - now().timestamp() % 300 + 15          # just after the next 5-minute bar ends
        if now() + dt.timedelta(seconds=wait) > stop:
            return
        time.sleep(wait)
        t = now()


def earnings(a, cfg, t):
    big = lambda v: "n/a" if v is None else "$%.2fB" % (v / 1e9)
    for r in research.earnings(symbol(a.symbol), cfg):
        g, m = r["growth_pct"], r["profit"] / r["sales"] * 100 if r["profit"] is not None and r["sales"] else None
        say("%s  sales %s (%s on a year ago)  operating profit %s  net profit %s%s" % (r["quarter_end"], big(r["sales"]), "n/a" if g is None else "%+.1f%%" % g,
            big(r["operating"]), big(r["profit"]), "" if m is None else " (%.1f%% of sales)" % m))


def congress(a, cfg, t):
    name = " ".join(a.name) or "Pelosi"
    rows = research.reports(name, t.year) + (research.reports(name, t.year - 1) if t.month == 1 else [])
    say("%d trade reports for '%s' this year." % (len(rows), name))
    for i, r in enumerate(rows[:max(a.top, a.read)]):
        say("%s  %s  %s" % (r["filed"], r["member"], r["link"]))
        if i < a.read:
            trades = research.read_report(r)
            if not trades:
                say("   Could not read this one automatically. Open the link.")
            for x in trades or []:
                say("   %s %s %s, %s, on %s (made public %d days later)" % (x["owner"], x["did"], x["asset"], x["amount"], x["traded"], x["days_late"]))
                if x["note"]:
                    say("      " + x["note"])
    say("These are public reports, up to 45 days old. They are not inside tips.")


def coach(a, cfg, t):
    b, _, _ = account.update(t, cfg)
    r = account.coach(b)
    if r["trades"]:
        say("COACH: %d trades, %d winners, total %s, average %+.2f times the risk, worst drop %s" % (r["trades"], r["wins"], money(r["total"], cfg), r["avg_r"], money(r["worst_drop"], cfg)))
    say(*("  - " + n for n in r["notes"]))


def when(text):
    try:
        x = dt.datetime.fromisoformat(text)
    except ValueError:
        raise Stop("Use a time like 2026-12-23T15:10+00:00.")
    if x.tzinfo is None:
        raise Stop("Add the time zone, like 2026-12-23T15:10+00:00.")
    return x


def log(a, cfg, t):
    fx = a.fx or usd_per(cfg["currency"])
    if fx <= 0:
        raise Stop("The exchange rate must be above zero.")
    x = account.log_trade(cfg, symbol(a.symbol), a.shares, a.buy, a.sell, a.stop, when(a.opened), when(a.closed), fx)
    say("LOGGED %s: %s%s" % (x["symbol"], money(x["pnl"], cfg), "" if x["r"] is None else ", %+.2f times the risk" % x["r"]))


def review(a, cfg, t):
    b, _, _ = account.update(t, cfg)
    for name, rows in (("TRIAL ACCOUNT", load("trial.json", [])), ("PRACTICE ACCOUNT", b["closed"])):
        if not rows:
            continue
        r = account.review(rows, cfg)
        say("%s: %d trades, %d winners, total %s" % (name, r["trades"], r["wins"], money(r["total"], cfg)))
        say(*("  - " + x for x in r["dont"] or ["No rule broken so far."]))
        if r["trades"] < 30:
            say("  %d more trades before this can be judged." % (30 - r["trades"]))
    if not b["closed"] and not load("trial.json", []):
        say("No finished trades to review yet.")


def ibkr(a, cfg, t):
    """Claude reads the price through the user's connector and hands it over. This never contacts the broker."""
    sym = symbol(a.symbol)
    if not 0 < a.price < 1e7:
        raise Stop("The price must be above zero.")
    if a.at > t.timestamp() + 60:
        raise Stop("The price time is in the future. Use the price's own time, in seconds.")
    d = load("ibkr-prices.json", {})
    d[sym] = {"price": a.price, "at": a.at, "delayed": a.delayed}
    save("ibkr-prices.json", d)
    say("Saved. " + ("Used for the next 5 minutes." if core_price(sym, t) else "It is delayed or old, so Yahoo is still used."))


def config(a, cfg, t):
    mine = load("settings.json", {})
    for pair in a.pairs:
        k, _, v = pair.partition("=")
        if k not in SETTINGS:
            raise Stop("No setting called '%s'. Choose from: %s" % (k, ", ".join(SETTINGS)))
        old = SETTINGS[k]
        if isinstance(old, list):
            v = [symbol(x) for x in v.split(",") if x.strip()]
        elif isinstance(old, (int, float)):
            try:
                v = float(v)
            except ValueError:
                raise Stop("%s must be a number." % k)
            if not 0 <= v < 1e12:
                raise Stop("%s must be zero or more." % k)
            v = int(v) if v == int(v) else v
        elif k in ("entry_from", "entry_until", "flat_by"):
            hhmm(v)
        elif k == "currency":
            v = v.upper()
        mine[k] = v
    if a.pairs:
        save("settings.json", mine)
    for k, v in settings().items():
        say("  %-20s %s" % (k, ("set" if v else "off") if k == "sec_contact" else v))


def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = p.add_subparsers(dest="cmd", required=True, metavar="COMMAND")

    def add(name, fn, *args):
        q = sub.add_parser(name)
        q.set_defaults(fn=fn)
        for flags, kw in args:
            q.add_argument(*flags, **kw)
    top = (["--top"], dict(type=int, default=10))
    one, level = (["symbol"], {}), (["--level"], dict(type=float))
    add("clock", clock)
    add("mood", mood)
    add("scout", scout, (["symbols"], dict(nargs="*")), (["--daily"], dict(action="store_true")), (["--market"], dict(action="store_true")), top)
    add("news", news, (["symbols"], dict(nargs="+")), (["--hours"], dict(type=int, default=24)), top)
    add("timer", timer, one, level)
    add("plan", plan, one, level, (["--stop"], dict(type=float)), (["--reward"], dict(type=float, default=2.0)))
    add("odds", odds, (["--runs"], dict(type=int, default=10000)))
    add("sceptic", sceptic)
    add("advise", advise, (["symbols"], dict(nargs="*")), (["--top"], dict(type=int, default=3)))
    add("check", check)
    add("buy", buy, one, (["shares"], dict(type=int)))
    add("sell", sell, one)
    add("book", book)
    add("alert", alert, (["what"], dict(nargs="+")))
    add("live", live, (["symbols"], dict(nargs="*")), (["--minutes"], dict(type=int, default=0)), top)
    add("earnings", earnings, one)
    add("congress", congress, (["name"], dict(nargs="*")), (["--read"], dict(type=int, default=0)), top)
    add("coach", coach)
    add("review", review)
    num = dict(type=float)
    add("log", log, one, (["shares"], num), (["buy"], num), (["sell"], num), (["--stop"], num), (["--fx"], num),
        (["--opened"], dict(required=True)), (["--closed"], dict(required=True)))
    add("ibkr", ibkr, one, (["price"], dict(type=float)), (["--at"], dict(type=int, required=True)), (["--delayed"], dict(action="store_true")))
    add("settings", config, (["pairs"], dict(nargs="*")))
    a = p.parse_args(argv)
    try:
        return a.fn(a, settings(), now()) or 0
    except Stop as e:
        print(e)
        return 1


if __name__ == "__main__":
    sys.exit(main())
