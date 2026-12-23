"""Shared plumbing: time, NYSE calendar, settings, files and market data.

Standard library only. Network reads go through http(), which tests replace.
"""
import datetime as dt
import json
import os
import threading
import time
import urllib.error
import urllib.parse
import urllib.request
from concurrent.futures import ThreadPoolExecutor
from zoneinfo import ZoneInfo

NY, IE = ZoneInfo("America/New_York"), ZoneInfo("Europe/Dublin")
AGENT = "leon-trader/1.0"
FOLDER = "trader"
BAR = dt.timedelta(minutes=5)
GAP = 0.6                        # seconds between requests: free feeds block fast callers
_turn, _next = threading.Lock(), [0.0]
_refused = [0]                    # refusals in a row, across all requests

SETTINGS = {
    "currency": "EUR",            # your account currency; prices are in USD
    "budget": 5000,
    "max_loss_per_trade": 50,
    "max_loss_per_day": 150,
    "max_loss_per_week": 250,
    "max_trades_per_day": 3,
    "max_losses_in_a_row": 3,     # stop for the day
    "slow_down_pct": 5,           # account this far below its best: half size
    "stop_trading_pct": 10,       # this far below: no new trades
    "max_open_trades": 2,
    "max_position_pct": 75,
    "cash_buffer_pct": 10,
    "min_reward_risk": 1.5,
    "entry_from": "09:45",        # New York time
    "entry_until": "15:30",
    "flat_by": "15:55",
    "slippage_pct": 0.03,         # added against you on every paper fill
    "fee_per_share_usd": 0.005,   # like Interactive Brokers' fixed US plan
    "fee_minimum_usd": 1.0,
    "max_fee_pct_of_risk": 20,
    "blocked": [],
    "sec_contact": "",            # "Name email" - only if you agree to share it with the SEC
}


class Stop(Exception):
    """A plain-English reason to stop. Printed as one line."""


# ---------------------------------------------------------------- time

def now():
    return dt.datetime.now(NY)


def hhmm(text):
    try:
        return dt.time(*map(int, str(text).split(":")))
    except (TypeError, ValueError):
        raise Stop("'%s' is not a time. Use HH:MM, for example 15:55." % text)


def both(t):
    """10:15 New York (15:15 Irish)."""
    return "%s Irish (%s New York)" % (t.astimezone(IE).strftime("%H:%M"), t.astimezone(NY).strftime("%H:%M"))


def _nth(year, month, weekday, n):
    first = dt.date(year, month, 1)
    return first + dt.timedelta((weekday - first.weekday()) % 7 + 7 * (n - 1))


def _easter(y):
    a, b, c = y % 19, y // 100, y % 100
    h = (19 * a + b - b // 4 - (b - (b + 8) // 25 + 1) // 3 + 15) % 30
    k = (32 + 2 * (b % 4) + 2 * (c // 4) - h - c % 4) % 7
    m = (a + 11 * h + 22 * k) // 451
    month, day = divmod(h + k - 7 * m + 114, 31)
    return dt.date(y, month, day + 1)


def holidays(y):
    """NYSE full-day closures, worked out from the exchange's rules."""
    def fixed(month, day):
        d = dt.date(y, month, day)
        return d + dt.timedelta({5: -1, 6: 1}.get(d.weekday(), 0))
    last_may = dt.date(y, 5, 31)
    days = {_nth(y, 1, 0, 3), _nth(y, 2, 0, 3), _easter(y) - dt.timedelta(2),
            last_may - dt.timedelta(last_may.weekday()), fixed(6, 19), fixed(7, 4),
            _nth(y, 9, 0, 1), _nth(y, 11, 3, 4), fixed(12, 25)}
    new_year = dt.date(y, 1, 1)
    if new_year.weekday() != 5:      # a Saturday New Year is not moved to Friday
        days.add(fixed(1, 1))
    return days


def session(day):
    """(open, close) in New York time, or None when the market is shut."""
    if day.weekday() > 4 or day in holidays(day.year):
        return None
    early = {_nth(day.year, 11, 3, 4) + dt.timedelta(1), dt.date(day.year, 12, 24), dt.date(day.year, 7, 3)}
    close = dt.time(13) if day in early else dt.time(16)
    return dt.datetime.combine(day, dt.time(9, 30), NY), dt.datetime.combine(day, close, NY)


def next_open(t):
    d = t.date()
    for _ in range(12):
        s = session(d)
        if s and s[0] > t:
            return s[0]
        d += dt.timedelta(1)


def cutoff(day, clock):
    """A clock limit, moved 3 hours earlier on a half day."""
    s = session(day)
    t = dt.datetime.combine(day, hhmm(clock), NY)
    return t - dt.timedelta(hours=3) if s and s[1].hour == 13 and t.hour >= 12 else t


# ---------------------------------------------------------------- files

def path(name):
    return os.path.join(FOLDER, name)


def load(name, default=None):
    try:
        with open(path(name), encoding="utf-8") as f:
            return json.load(f)
    except FileNotFoundError:
        return default
    except ValueError:
        raise Stop("%s is damaged (not valid JSON). Fix or delete it." % path(name))


def save(name, data):
    os.makedirs(FOLDER, exist_ok=True)
    tmp = path(name) + ".tmp"
    with open(tmp, "w", encoding="utf-8") as f:
        json.dump(data, f, indent=2)
    os.replace(tmp, path(name))


def settings():
    s = dict(SETTINGS)
    s.update(load("settings.json", {}))
    return s


# ---------------------------------------------------------------- data

def _wait(pause=GAP):
    with _turn:
        start = max(time.monotonic(), _next[0])
        _next[0] = start + pause
    time.sleep(max(start - time.monotonic(), 0))


def http(url, agent=AGENT, tries=8):
    for i in range(tries):
        try:
            _wait()
            req = urllib.request.Request(url, headers={"User-Agent": agent})
            with urllib.request.urlopen(req, timeout=25) as r:
                data = r.read()
                _refused[0] = 0
                return data
        except urllib.error.HTTPError as e:
            if e.code == 429:
                _refused[0] += 1
            # Shared cloud addresses get random refusals, so a short retry works. 15 in a row is a real block: stop.
            if e.code in (429, 500, 502, 503) and i < tries - 1 and _refused[0] < 15:
                time.sleep(1.5)
                continue
            raise Stop("%s is limiting requests. Wait a few minutes." % urllib.parse.urlsplit(url).netloc if e.code == 429 else
                       "%s answered with error %d." % (urllib.parse.urlsplit(url).netloc, e.code))
        except (urllib.error.URLError, OSError) as e:
            if i < 2:
                time.sleep(1)
                continue
            raise Stop("Could not reach %s (%s)." % (urllib.parse.urlsplit(url).netloc, e))


_kept = {}


def recent(url):
    """http(), but the same price page is not fetched twice within 45 seconds."""
    at, data = _kept.get(url, (0, None))
    if data is None or time.monotonic() - at > 45:
        data = http(url)
        _kept[url] = (time.monotonic(), data)
    return data


def symbol(text):
    s = text.strip().upper().lstrip("$")
    if not s or not all(c.isalnum() or c in ".-^=" for c in s):
        raise Stop("'%s' is not a stock symbol." % text)
    return s


def _yahoo(sym):
    return urllib.parse.quote(sym.replace(".", "-"))


def _bars(result, step):
    q = (result.get("indicators", {}).get("quote") or [{}])[0]
    cols = [q.get(k) or [] for k in ("open", "high", "low", "close", "volume")]
    out = []
    for i, ts in enumerate(result.get("timestamp") or []):
        if step and ts % step:       # Yahoo's live tick is off the grid: not a bar
            continue
        v = [c[i] if i < len(c) else None for c in cols]
        if None in v[:4]:
            continue
        out.append({"t": dt.datetime.fromtimestamp(ts, NY), "o": v[0], "h": v[1], "l": v[2],
                    "c": v[3], "v": v[4] or 0})
    return out


def broker_price(sym, t=None):
    """A live price read from Interactive Brokers in the last 5 minutes, if there is one."""
    p = load("ibkr-prices.json", {}).get(sym)
    if p and not p["delayed"] and -60 <= (t or now()).timestamp() - p["at"] <= 300:
        return p


def chart(sym, span="1d", every="5m"):
    url = "https://query2.finance.yahoo.com/v8/finance/chart/%s?range=%s&interval=%s" % (_yahoo(sym), span, every)
    doc = json.loads(recent(url))
    res = (doc.get("chart") or {}).get("result")
    if not res:
        raise Stop("No price data for %s." % sym)
    m = res[0]["meta"]
    step = {"1m": 60, "5m": 300}.get(every, 0)
    price, ts, source = m.get("regularMarketPrice"), m.get("regularMarketTime"), "Yahoo"
    live = broker_price(sym)
    if live and live["at"] >= (ts or 0) - 60:
        price, ts, source = live["price"], live["at"], "Interactive Brokers"
    return {"source": source, "symbol": sym, "name": m.get("longName") or m.get("shortName") or sym, "price": price, "prev": m.get("previousClose") or m.get("chartPreviousClose"),
            "time": dt.datetime.fromtimestamp(ts, NY) if ts else None, "volume": m.get("regularMarketVolume") or 0,
            "bars": _bars(res[0], step)}


def closed_bars(bars, t, day=None, step=BAR):
    """Finished bars inside the regular session of one day."""
    day = day or t.date()
    s = session(day)
    if not s:
        return []
    return [b for b in bars if s[0] <= b["t"] < s[1] and b["t"] + step <= t]


def many(fn, items, workers=3):
    """Run fn over items a few at a time. Failures come back as None."""
    def safe(x):
        try:
            return fn(x)
        except (Stop, KeyError, ValueError, IndexError, TypeError):
            return None
    with ThreadPoolExecutor(workers) as ex:
        return list(ex.map(safe, items))


def spark(symbols, span, every):
    """Closing prices for many symbols: {symbol: {price, volume, prev, closes}}."""
    groups = [symbols[i:i + 20] for i in range(0, len(symbols), 20)]

    def one(group):
        url = "https://query2.finance.yahoo.com/v7/finance/spark?symbols=%s&range=%s&interval=%s" % (
            ",".join(_yahoo(s) for s in group), span, every)
        back = {s.replace(".", "-"): s for s in group}
        out = {}
        for r in json.loads(http(url))["spark"]["result"] or []:
            body = (r.get("response") or [None])[0]
            if not body or r["symbol"] not in back:
                continue
            q = (body.get("indicators", {}).get("quote") or [{}])[0].get("close") or []
            m = body["meta"]
            out[back[r["symbol"]]] = {
                "price": m.get("regularMarketPrice") or 0, "volume": m.get("regularMarketVolume") or 0,
                "name": m.get("longName") or m.get("shortName") or r["symbol"], "prev": m.get("chartPreviousClose"),
                "closes": [(dt.datetime.fromtimestamp(t, NY), c) for t, c in zip(body.get("timestamp") or [], q) if c]}
        return out
    found = {}
    for part in many(one, groups):
        found.update(part or {})
    return found


def usd_per(currency):
    if currency == "USD":
        return 1.0
    rate = chart("%sUSD=X" % currency)["price"]
    if not rate:
        raise Stop("No %s to USD exchange rate right now." % currency)
    return float(rate)
