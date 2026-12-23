"""Market Mood, Scout, Timer: reading charts."""
import datetime as dt
import re

from core import Stop, both, chart, closed_bars, http, many, session, spark

BIG = ("AAPL MSFT NVDA AMZN GOOGL META TSLA AVGO AMD NFLX JPM BAC GS V MA UNH LLY JNJ XOM CVX WMT COST HD "
       "MCD NKE DIS KO PEP CRM ORCL ADBE INTC MU QCOM PLTR UBER COIN BA CAT GE").split()
SECTORS = {"XLK": "technology", "XLF": "banks", "XLE": "energy", "XLV": "health", "XLY": "shopping", "XLP": "staples",
           "XLI": "industry", "XLC": "media", "XLU": "utilities", "XLB": "materials", "XLRE": "property"}


def vwap(bars):
    vol = sum(b["v"] for b in bars)
    return sum((b["h"] + b["l"] + b["c"]) / 3 * b["v"] for b in bars) / vol if vol else None


def rsi(closes, n=14):
    if len(closes) <= n:
        return None
    ups = downs = 0.0
    for i, (a, b) in enumerate(zip(closes, closes[1:])):
        up, down = max(b - a, 0), max(a - b, 0)
        if i < n:
            ups, downs = ups + up / n, downs + down / n
        else:
            ups, downs = (ups * (n - 1) + up) / n, (downs * (n - 1) + down) / n
    return 100.0 if downs == 0 else 100 - 100 / (1 + ups / downs)


def opening_range(bars, minutes=15):
    if not bars:
        return None
    start = session(bars[0]["t"].date())[0]
    first = [b for b in bars if b["t"] < start + dt.timedelta(minutes=minutes)]
    if len(first) < minutes // 5:
        return None
    return max(b["h"] for b in first), min(b["l"] for b in first), len(first)


def breakout(bars, level=None):
    """First finished bar that closes above the opening range (or a level you name)."""
    r = opening_range(bars)
    if not r:
        return None
    high, low, n = r
    line = level or high
    for i in range(n, len(bars)):
        if bars[i]["c"] > line:
            return {"i": i, "bar": bars[i], "line": line, "high": high, "low": low}
    return {"i": None, "line": line, "high": high, "low": low}


# ---------------------------------------------------------------- market mood

def mood(t):
    funds = {s: chart(s) for s in ("SPY", "QQQ")}
    got = dict(spark(["^VIX"] + list(SECTORS), "1d", "5m"), **funds)
    score, why = 0, []
    for s in ("SPY", "QQQ"):
        c = got[s]
        bars = closed_bars(c["bars"], t)
        up = c["price"] > c["prev"]
        score += 1 if up else -1
        line = "%s %+.2f%% today" % (s, (c["price"] / c["prev"] - 1) * 100)
        w = vwap(bars)
        if w:
            score += 1 if c["price"] > w else -1
            line += ", %s its average price today" % ("above" if c["price"] > w else "below")
        why.append(line)
    live = [(SECTORS[s], got[s]["price"] / got[s]["prev"] - 1) for s in SECTORS if s in got and got[s]["prev"]]
    if live:
        green = sum(x > 0 for _, x in live)
        score += 1 if green >= len(live) * .65 else -1 if green <= len(live) * .35 else 0
        live.sort(key=lambda x: -x[1])
        why.append("%d of %d sectors up; best %s, worst %s" % (green, len(live), live[0][0], live[-1][0]))
    if "^VIX" in got:
        v = got["^VIX"]["price"]
        score += -1 if v >= 25 else 0
        why.append("fear gauge (VIX) %.1f: %s" % (v, "high, expect wild moves" if v >= 25 else "normal" if v >= 15 else "calm"))
    word = "FRIENDLY" if score >= 3 else "HOSTILE" if score <= -3 else "MIXED"
    return {"mood": word, "score": score, "why": why, "spy": got["SPY"]["price"] / got["SPY"]["prev"] - 1}


# ---------------------------------------------------------------- scout

BAD = re.compile(r"warrant|\bunits?\b|\brights?\b|preferred|preference|\bnotes?\b|debenture|\bETN\b|%|\bbond", re.I)
GOOD = re.compile(r"common|ordinary|american depositary|\bADS\b|\bADR\b|beneficial interest", re.I)


def universe():
    """US common stocks from Nasdaq Trader's public lists."""
    out = set()
    for name in ("nasdaqlisted.txt", "otherlisted.txt"):
        rows = http("https://www.nasdaqtrader.com/dynamic/SymDir/" + name).decode("latin-1").splitlines()
        head = rows[0].split("|")
        for row in rows[1:]:
            r = dict(zip(head, row.split("|")))
            s = r.get("Symbol") or r.get("ACT Symbol") or ""
            title = r.get("Security Name") or ""
            if r.get("ETF") == "N" and r.get("Test Issue") == "N" and re.fullmatch(r"[A-Z]{1,5}(\.[AB])?", s) \
                    and GOOD.search(title) and not BAD.search(title):
                out.add(s)
    return sorted(out)


def usual_volume(week, bars):
    """Today's volume so far against the same minutes on the last few days."""
    clock, days = bars[-1]["t"].time(), {}
    for b in week:
        d = b["t"].date()
        if d < bars[-1]["t"].date() and dt.time(9, 30) <= b["t"].time() <= clock:
            days[d] = days.get(d, 0) + b["v"]
    return sum(b["v"] for b in bars) / (sum(days.values()) / len(days)) if days and sum(days.values()) else None


def grade(prev, bars, hit, spy, rel):
    """0 to 100: how many good signs a breakout has. A ranking, not a forecast."""
    price, high, low = bars[-1]["c"], hit["high"], hit["low"]
    w, width = vwap(bars), max(high - low, 0.01)
    age = len(bars) - 1 - hit["i"]
    parts = {
        "beating the market": 25 if price / prev - 1 > spy + .005 else 12 if price / prev - 1 > spy else 0,
        "busier than usual": 0 if rel is None else 25 if rel >= 1.5 else 12 if rel >= 1 else 0,
        "above today's average price": 20 if w and price > w else 0,
        "not already run away": 15 if 0 <= price - hit["line"] <= width * .5 else 0,
        "fresh": 10 if age <= 3 else 5 if age <= 12 else 0,
    }
    return sum(parts.values()), [k for k, v in parts.items() if v == 0]


def scout_breakouts(symbols, t, spy, confirm=30):
    """A quick look at every stock in batches, then real highs and lows for the candidates."""
    s = session(t.date())
    if not s or t < s[0] + dt.timedelta(minutes=20):
        raise Stop("The breakout scan needs the market open for 20 minutes. Use 'scout --daily' before then.")
    quick, keep = spark(symbols, "1d", "5m"), []
    for sym, d in quick.items():
        done = [c for at, c in d["closes"] if s[0] <= at and at + dt.timedelta(minutes=5) <= t]
        if d["price"] >= 5 and d["prev"] and len(done) > 3 and max(done[3:]) >= max(done[:3]):
            keep.append((d["price"] * d["volume"], sym))
    chosen = [x for _, x in sorted(keep, reverse=True)[:confirm]]

    def one(sym):
        week = chart(sym, "5d", "5m")["bars"]
        bars = closed_bars(week, t)
        hit = breakout(bars)
        if not hit:
            return None
        if hit["i"] is None:
            return {"symbol": sym, "state": "no"}
        if bars[-1]["c"] <= hit["line"]:
            return {"symbol": sym, "state": "failed"}
        prev = quick[sym]["prev"]
        points, missing = grade(prev, bars, hit, spy, usual_volume(week, bars))
        return {"symbol": sym, "name": quick[sym]["name"], "state": "hit", "grade": points, "missing": missing, "price": bars[-1]["c"],
                "line": hit["line"], "at": both(hit["bar"]["t"] + dt.timedelta(minutes=5)),
                "day_pct": round((bars[-1]["c"] / prev - 1) * 100, 2)}
    rows = [r for r in many(one, chosen) if r]
    return {"asked": len(symbols), "quick": len(quick), "skipped": len(keep) - len(chosen), "unread": len(chosen) - len(rows),
            "failed": sum(r["state"] == "failed" for r in rows),
            "hits": sorted((r for r in rows if r["state"] == "hit"), key=lambda r: -r["grade"])}


def daily_setups(closes):
    """Setups from daily closing prices only."""
    if len(closes) < 35:
        return []
    last, before, out = closes[-1], closes[-2], []
    avg = lambda end: sum(closes[end - 20:end]) / 20
    n = len(closes)
    if last > max(closes[-21:-1]):
        out.append("20-day high")
    run, rest = closes[-6] / closes[-16] - 1, closes[-5:]
    if run > .10 and (max(rest) - min(rest)) / min(rest) < .05:
        out.append("flag: strong run, now resting")
    if before < avg(n - 1) and last > avg(n):
        out.append("back above its 20-day average")
    r0, r1 = rsi(closes[:-1]), rsi(closes)
    if r0 < 30 and last > before:
        out.append("bounce from oversold")
    elif r1 < 30:
        out.append("oversold")
    return out


def scout_daily(symbols, t):
    today = session(t.date())
    data = spark(symbols, "3mo", "1d")
    hits = []
    for sym, d in data.items():
        closes = [c for at, c in d["closes"] if at.date() < t.date() or (today and t >= today[1])]
        if d["price"] < 5 or d["price"] * d["volume"] < 2e7:
            continue
        found = daily_setups(closes)
        if found:
            hits.append({"symbol": sym, "price": round(closes[-1], 2), "setups": found, "traded": d["price"] * d["volume"]})
    hits.sort(key=lambda h: (-len(h["setups"]), -h["traded"]))
    return {"asked": len(symbols), "read": len(data), "hits": hits}
