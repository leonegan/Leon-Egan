"""Leon Investor: checks on shares held for months or years. Reads public prices and news. Cannot place orders.

  invest.py hold SYMBOL SHARES PAID_EUR [--date YYYY-MM-DD]   save a holding (PAID_EUR = total paid, fees included)
  invest.py drop SYMBOL                                       forget a holding
  invest.py portfolio                                         what everything is worth now, in euro
  invest.py checkup SYMBOL                                    price, trend, falls, swings and serious headlines
  invest.py whatif SYMBOL PRICE [PRICE ...]                   what the holding is worth at those dollar prices
  invest.py compare SYMBOL SYMBOL [...]                       the same facts side by side
  invest.py tax GAIN_EUR [--used EUR]                         Irish tax on a share gain
"""
import argparse
import datetime as dt
import os
import statistics
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "leon-trader", "scripts"))
import research
from core import Stop, chart, load, many, now, save, symbol, usd_per

FILE = "holdings.json"
CGT_RATE, CGT_FREE = .31, 1270      # Irish capital gains tax on shares sold from 7 October 2026
BIG_SHARE = 25                      # percent of the portfolio in one company


def say(*lines):
    for x in lines:
        print(x)


def eur(x):
    return ("-" if x < 0 else "") + "€{:,.2f}".format(abs(x))


def facts(sym):
    """Plain measurements from one year of daily closes."""
    d = chart(sym, "1y", "1d")
    c, p = [b["c"] for b in d["bars"]], d["price"]
    if len(c) < 30 or not p:
        raise Stop("Not enough price history for %s." % sym)
    peak, fall = c[0], 0
    for x in c:
        peak = max(peak, x)
        fall = min(fall, x / peak - 1)
    moves = [abs(b / a - 1) * 100 for a, b in zip(c, c[1:])]
    back = lambda n: (p / c[-n - 1] - 1) * 100 if len(c) > n else None
    return {"symbol": sym, "name": d["name"], "price": p, "time": d["time"], "month": back(21), "quarter": back(63),
            "year": (p / c[0] - 1) * 100 if len(c) > 240 else None, "off_high": (p / max(c) - 1) * 100, "worst": fall * 100,
            "average": sum(c[-200:]) / 200 if len(c) >= 200 else None, "swing": statistics.median(moves)}


def pct(x):
    return "n/a" if x is None else "%+.0f%%" % x


def flags(f, market):
    out = []
    if f["average"] and f["price"] < f["average"]:
        out.append("The long trend is down (price is under its 200-day average).")
    if f["worst"] <= -40:
        out.append("It fell %.0f%% from its best price at one point this year." % -f["worst"])
    if f["quarter"] is not None and market["quarter"] is not None and f["quarter"] < market["quarter"] - 10:
        out.append("It is doing much worse than the US market over 3 months (%s against %s)." % (pct(f["quarter"]), pct(market["quarter"])))
    if f["swing"] > 2 * market["swing"]:
        out.append("It moves about %.1f times as much as the market on a normal day." % (f["swing"] / market["swing"]))
    return out


def value(h, price, fx):
    worth = h["shares"] * price / fx
    return worth, worth - h["paid"]


def holding(sym):
    return next((h for h in load(FILE, []) if h["symbol"] == sym), None)


def hold(a, t):
    sym = symbol(a.symbol)
    if a.shares <= 0 or a.paid <= 0:
        raise Stop("Shares and the price paid must be above zero.")
    try:
        day = dt.date.fromisoformat(a.date) if a.date else None
    except ValueError:
        raise Stop("Use a date like 2026-12-28.")
    if day and day > t.date():
        raise Stop("That date is in the future.")
    chart(sym, "1y", "1d")                       # refuse a symbol with no price
    rows = [h for h in load(FILE, []) if h["symbol"] != sym]
    old = holding(sym)
    save(FILE, rows + [{"symbol": sym, "shares": a.shares, "paid": a.paid, "date": day.isoformat() if day else None}])
    say("%s: %g %s, %s paid in total." % ("REPLACED" if old else "SAVED", a.shares, sym, eur(a.paid)))


def drop(a, t):
    sym = symbol(a.symbol)
    if not holding(sym):
        raise Stop("%s is not in the portfolio." % sym)
    save(FILE, [h for h in load(FILE, []) if h["symbol"] != sym])
    say("Removed %s." % sym)


def portfolio(a, t):
    rows = load(FILE, [])
    if not rows:
        raise Stop("No holdings saved here yet. Use: hold SYMBOL SHARES TOTAL_PAID_IN_EURO")
    fx = usd_per("EUR")
    prices = many(lambda h: chart(h["symbol"], "1y", "1d")["price"], rows)
    seen = [(h, value(h, p, fx)) for h, p in zip(rows, prices) if p]
    total, paid = sum(v[0] for _, v in seen), sum(h["paid"] for h, _ in seen)
    say("PORTFOLIO: worth %s, paid %s, result %s (%+.1f%%)" % (eur(total), eur(paid), eur(total - paid), (total / paid - 1) * 100) if seen else "No prices right now.")
    for h, (worth, gain) in sorted(seen, key=lambda x: -x[1][0]):
        say("  %g %s: %s, result %s, %.0f%% of the total" % (h["shares"], h["symbol"], eur(worth), eur(gain), worth / total * 100))
        if worth / total * 100 > BIG_SHARE:
            say("    RISK: over %d%% in one company." % BIG_SHARE)
    for h, p in zip(rows, prices):
        if not p:
            say("  %s: price could not be read, so it is left out of the total." % h["symbol"])


def checkup(a, t):
    sym = symbol(a.symbol)
    fx = usd_per("EUR")
    f, m = facts(sym), facts("SPY")
    say("CHECK-UP %s (%s)" % (f["name"], sym),
        "  price    $%.2f, about %s (%s)" % (f["price"], eur(f["price"] / fx), f["time"].strftime("%d %b") if f["time"] else "time unknown"),
        "  moves    month %s, 3 months %s, year %s" % (pct(f["month"]), pct(f["quarter"]), pct(f["year"])),
        "  market   month %s, 3 months %s, year %s" % (pct(m["month"]), pct(m["quarter"]), pct(m["year"])),
        "  from its best price this year: %s" % pct(f["off_high"]))
    h = holding(sym)
    if h:
        worth, gain = value(h, f["price"], fx)
        say("  yours    %g shares worth %s, result %s" % (h["shares"], eur(worth), eur(gain)))
    say(*("  WATCH: " + x for x in flags(f, m)))
    try:
        risky = research.warnings(sym, f["name"], t, 168)
        say(*("  NEWS: %s  %s" % (x["title"], x["link"]) for x in risky[:5]))
        if not risky:
            say("  No serious headline found in the feed this week. The feed is short, so search the web too.")
    except Stop as e:
        say("  News not checked: %s" % e)


def whatif(a, t):
    sym = symbol(a.symbol)
    if min(a.prices) <= 0:
        raise Stop("Prices must be above zero.")
    h, fx = holding(sym), usd_per("EUR")
    p = chart(sym, "1y", "1d")["price"]
    say("WHAT IF %s, %s, at today's exchange rate" % (sym, "%g shares" % h["shares"] if h else "one share"))
    for x in sorted(a.prices, reverse=True):
        worth = (h["shares"] if h else 1) * x / fx
        say("  $%.2f (%+.0f%% from now): %s%s" % (x, (x / p - 1) * 100, eur(worth), ", result %s" % eur(worth - h["paid"]) if h else ""))


def compare(a, t):
    names = list(dict.fromkeys(symbol(x) for x in a.symbols))
    rows = many(facts, names)
    say("%-8s%10s%8s%10s%8s%14s%12s" % ("", "price", "month", "3 months", "year", "worst fall", "daily move"))
    for n, f in zip(names, rows):
        say("%-8s could not be read" % n if not f else "%-8s%10.2f%8s%10s%8s%14s%11.1f%%" % (
            n, f["price"], pct(f["month"]), pct(f["quarter"]), pct(f["year"]), pct(f["worst"]), f["swing"]))


def cgt(gain, used=0):
    return round(max(gain - max(CGT_FREE - used, 0), 0) * CGT_RATE, 2)


def tax(a, t):
    if not 0 <= a.used <= CGT_FREE:
        raise Stop("--used must be between 0 and %d." % CGT_FREE)
    say("On a gain of %s: about %s tax. The first %s of gains each year is free, then %d%%." % (
        eur(a.gain), eur(cgt(a.gain, a.used)), eur(CGT_FREE - a.used), CGT_RATE * 100),
        "Only when you sell. For ordinary shares, not funds (ETFs). Check Revenue for the current rate and dates.")


def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = p.add_subparsers(dest="cmd", required=True, metavar="COMMAND")
    num, one = dict(type=float), (["symbol"], {})
    for name, fn, args in (
            ("hold", hold, [one, (["shares"], num), (["paid"], num), (["--date"], {})]), ("drop", drop, [one]),
            ("portfolio", portfolio, []), ("checkup", checkup, [one]),
            ("whatif", whatif, [one, (["prices"], dict(type=float, nargs="+"))]),
            ("compare", compare, [(["symbols"], dict(nargs="+"))]),
            ("tax", tax, [(["gain"], num), (["--used"], dict(type=float, default=0))])):
        q = sub.add_parser(name)
        q.set_defaults(fn=fn)
        for flag, kw in args:
            q.add_argument(*flag, **kw)
    a = p.parse_args(argv)
    try:
        return a.fn(a, now()) or 0
    except Stop as e:
        print(e)
        return 1


if __name__ == "__main__":
    sys.exit(main())
