#!/usr/bin/env python3
"""Chief Risk Officer: judges a trade against the WHOLE account, after fees. Reads files only; never places an order.
chief.py open                                  the trade that is open now
chief.py check --entry 50 --stop 49 --target 53 --qty 10    a trade you are thinking about
chief.py size --entry 50 --stop 49             the most shares the 1% rule allows
chief.py report [--account trader/ibkr-account.json]   every holding in the account, mock or real
Reads trader/mock-account.json (--account FILE), and trader/last.json for the latest price. Add --json for data."""
import argparse, json, math, os, sys, time
from datetime import datetime, timedelta
try:
    from zoneinfo import ZoneInfo; NY = ZoneInfo("America/New_York")
except Exception: NY = None
# Shares of the account. Stricter than trader-risk on purpose; only the user changes them.
L = dict(trade=.01, day=.02, week=.05, half=.05, halt=.10, gap=.05, gap_move=.10, fee_share=.20, net_rr=1.0, day_losses=3, proven=30)
def fee(q, p): return min(max(1.0, .005 * q), .01 * q * p)
def day(t): return datetime.fromtimestamp(t, NY).date()
def curve(a, now_total):
    v = [a["start"]]
    for h in a["history"]: v.append(v[-1] + h["net"])
    return v + [now_total]
def limits(a, price, now):
    pos = a["position"]; total = a["cash"] + (pos["qty"] * price if pos else 0); c = curve(a, total); peak = max(c); dd = max(0, 1 - total / peak)
    H = a["history"]; today = day(now); wk = today - timedelta(days=today.weekday())
    td = [h for h in H if day(h["exitT"]) == today]; streak = 0
    for h in reversed(td):
        if h["net"] >= 0: break
        streak += 1
    return dict(total=total, peak=peak, dd=dd, lost_day=-min(0, sum(h["net"] for h in td)), lost_week=-min(0, sum(h["net"] for h in H if day(h["exitT"]) >= wk)), streak=streak, done=len(H))
def judge(a, e, s, t, q, now, price=None, is_open=False):
    m = limits(a, price or (a["position"] or {}).get("entry") or e, now); T = m["total"]; out = []; add = lambda n, r, x: out.append(dict(name=n, result=r, say=x))
    if not (all(math.isfinite(v) for v in (e, s, t)) and 0 < s < e < t and q >= 1): return dict(verdict="STOP", checks=[dict(name="Exit plan", result="stop", say="The stop must be below the buy price, and the target above it.")], account=m)
    f = fee(q, e) + fee(q, s); lose = q * (e - s) + f; win = q * (t - e) - fee(q, e) - fee(q, t); cap = L["trade"] * T * (.5 if m["dd"] >= L["half"] else 1)
    add("Exit plan", "pass", f"Stop ${s:.2f} and target ${t:.2f} are set.")
    add("Loss on this trade", "pass" if lose <= cap else "stop", f"${lose:.2f} with fees. The limit is ${cap:.2f}" + (" (halved, the account is down)." if m["dd"] >= L["half"] else "."))
    rr = win / lose; need = 100 * lose / (win + lose) if win > 0 else 100
    add("Worth the risk", "pass" if rr >= L["net_rr"] else "stop", f"Win ${win:.2f} or lose ${lose:.2f} after fees." + (f" It must win {need:.0f}% of the time to break even." if win > 0 else " It cannot make money."))
    fs = f / (q * (e - s)); add("Fees", "pass" if fs <= L["fee_share"] else "stop", f"${f:.2f}, which is {100*fs:.0f}% of the planned loss. The limit is {100*L['fee_share']:.0f}%.")
    d = m["lost_day"] + lose; add("Today", "pass" if d <= L["day"] * T else "stop", f"${d:.2f} at risk or lost today. The limit is ${L['day']*T:.2f}.")
    w = m["lost_week"] + lose; add("This week", "pass" if w <= L["week"] * T else "stop", f"${w:.2f} at risk or lost this week. The limit is ${L['week']*T:.2f}.")
    add("Account drop", "stop" if m["dd"] >= L["halt"] else "warn" if m["dd"] >= L["half"] else "pass", f"Down {100*m['dd']:.1f}% from its best. Half size at 5%, stop at 10%.")
    g = q * e * L["gap_move"]; add("Sudden 10% fall", "pass" if g <= L["gap"] * T else "warn", f"Could lose ${g:.2f} if the price jumps past the stop. The comfort level is ${L['gap']*T:.2f}.")
    add("Losing streak", "stop" if m["streak"] >= L["day_losses"] else "pass", f"{m['streak']} losses in a row today. Stop at {L['day_losses']}.")
    add("Proof", "pass" if m["done"] >= L["proven"] else "warn", f"{m['done']} of {L['proven']} practice trades finished. Not proven yet." if m["done"] < L["proven"] else "30 or more trades logged. Check the average result after fees.")
    if not is_open and a["position"]: add("One at a time", "stop", "A trade is already open.")
    v = "STOP" if any(c["result"] == "stop" for c in out) else "CAREFUL" if any(c["result"] == "warn" for c in out) else "OK"
    return dict(verdict=v, checks=out, account=m)
def size(total, e, s, cap=.01):
    q = 0
    while q < 1e6 and (q + 1) * (e - s) + fee(q + 1, e) + fee(q + 1, s) <= cap * total: q += 1
    return q
def report(b, now):
    """b: {source, as_of (epoch), currency, total, cash, peak, positions:[{symbol, qty, price, stop or null}]}, money in one currency."""
    out = []; add = lambda n, r, x: out.append(dict(name=n, result=r, say=x)); T = b["total"]; c = {"USD": "$", "EUR": "\u20ac"}.get(b.get("currency", "USD"), b.get("currency", "") + " ")
    age = (now - b["as_of"]) / 60
    add("Fresh data", "pass" if -1 <= age <= 15 else "stop", f"Read {max(0, age):.0f} min ago." + ("" if -1 <= age <= 15 else " Read the account again first."))
    if not (isinstance(T, (int, float)) and T > 0): add("Account total", "stop", "The total is missing or not above zero."); return dict(verdict="STOP", source=b["source"], checks=out)
    add("Borrowed money", "pass" if b["cash"] >= 0 else "stop", f"Cash is {c}{b['cash']:.2f}." + ("" if b["cash"] >= 0 else " Below zero means margin."))
    risk = 0
    for x in b["positions"]:
        v = x["qty"] * x["price"]
        if x["qty"] < 0: add(x["symbol"], "stop", "This is a short position. Losses have no limit."); continue
        if not x.get("stop"): add(x["symbol"], "stop", f"{c}{v:.2f} with no stop order found."); risk += v; continue
        k = max(0, x["qty"] * (x["price"] - x["stop"])); risk += k
        add(x["symbol"], "pass" if k <= L["trade"] * T else "stop", f"Could lose {c}{k:.2f} from here to the stop. The limit is {c}{L['trade']*T:.2f}.")
        if v > .25 * T: add(x["symbol"] + " size", "warn", f"It is {100*v/T:.0f}% of the account. Over 25% is a lot in one stock.")
    add("All open risk", "pass" if risk <= L["week"] * T else "stop", f"{c}{risk:.2f} at risk in total. The limit is {c}{L['week']*T:.2f}.")
    if b.get("peak"): d = max(0, 1 - T / b["peak"]); add("Account drop", "stop" if d >= L["halt"] else "warn" if d >= L["half"] else "pass", f"Down {100*d:.1f}% from its best.")
    else: add("Account drop", "warn", "No record of the best total yet, so this can't be checked.")
    v = "STOP" if any(k["result"] == "stop" for k in out) else "CAREFUL" if any(k["result"] == "warn" for k in out) else "OK"
    return dict(verdict=v, source=b["source"], checks=out)
def from_mock(a, price, t):
    x = a["position"]; T = a["cash"] + (x["qty"] * price if x else 0)
    return dict(source="Mock account", as_of=t, currency="USD", total=T, cash=a["cash"], peak=max(curve(a, T)), positions=[dict(symbol=x["symbol"], qty=x["qty"], price=price, stop=x["stop"])] if x else [])
def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter); p.add_argument("cmd", choices=["open", "check", "size", "report"])
    for k in ("entry", "stop", "target", "price"): p.add_argument("--" + k, type=float)
    p.add_argument("--qty", type=int); p.add_argument("--account", default="trader/mock-account.json"); p.add_argument("--json", action="store_true"); o = p.parse_args()
    try: a = json.load(open(o.account))
    except OSError: sys.exit("No account file. Set up the mock account first.")
    if o.cmd == "report":
        if "positions" not in a:
            try: z = json.load(open(os.path.join(os.path.dirname(o.account), "last.json"))); a = from_mock(a, z["c"][-1], z["updated"])
            except (OSError, ValueError, KeyError, IndexError): sys.exit("No fresh price for the mock account.")
        try: r = report(a, time.time())
        except (KeyError, TypeError) as x: sys.exit(f"The account file is incomplete: {x!r}. Do not guess the missing part.")
        print(json.dumps(r) if o.json else f"{r['source']}: {r['verdict']}\n" + "\n".join(f"  {k['result'].upper():4}  {k['name']}: {k['say']}" for k in r["checks"])); sys.exit(1 if r["verdict"] == "STOP" else 0)
    price = o.price
    if price is None:
        try: price = json.load(open(os.path.join(os.path.dirname(o.account), "last.json")))["c"][-1]
        except (OSError, ValueError, KeyError, IndexError): price = a["position"]["entry"] if a["position"] else None
    if o.cmd == "size":
        if not (o.entry and o.stop and 0 < o.stop < o.entry): p.error("size needs --entry and a lower --stop")
        m = limits(a, price or o.entry, time.time()); n = size(m["total"], o.entry, o.stop, .005 if m["dd"] >= L["half"] else .01); print(f"At most {n} shares (${n*o.entry:.2f}). Loss at the stop with fees stays within the limit." if n else "0 shares: even 1 share breaks the limit."); return
    if o.cmd == "open":
        x = a["position"]
        if not x: sys.exit("No trade is open.")
        r = judge(a, x["entry"], x["stop"], x["target"], x["qty"], time.time(), price, True)
    else:
        if None in (o.entry, o.stop, o.target, o.qty): p.error("check needs --entry --stop --target --qty")
        r = judge(a, o.entry, o.stop, o.target, o.qty, time.time(), price)
    if o.json: print(json.dumps(r))
    else:
        print(f"VERDICT: {r['verdict']}"); [print(f"  {c['result'].upper():4}  {c['name']}: {c['say']}") for c in r["checks"]]
    sys.exit(1 if r["verdict"] == "STOP" else 0)
if __name__ == "__main__": main()
