"""News, Filings, Earnings, Congress: reading public information."""
import datetime as dt
import email.utils
import io
import json
import os
import re
import shutil
import subprocess
import tempfile
import xml.etree.ElementTree as ET
import zipfile

from core import NY, Stop, both, http

TOPICS = {
    "earnings": r"earnings|quarterly results|revenue|guidance|\bEPS\b",
    "analyst": r"upgrade|downgrade|price target|analyst|overweight|underweight",
    "deal": r"merger|acqui|takeover|buyout|stake|partnership",
    "legal": r"lawsuit|\bsued?\b|court|probe|investigat|antitrust|\bfine[ds]?\b",
    "new shares": r"offering|dilut|convertible|raises \$",
    "boss change": r"\bCEO\b.*(step|resign|leav|depart|appoint|name)|\bCFO\b.*(step|resign|leav|appoint|name)",
    "danger": r"halt|bankrupt|delist|fraud|recall|restat|data breach|hack",
    "economy": r"\bFed\b|interest rate|inflation|tariff|jobs report",
}
RISKY = {"earnings", "legal", "new shares", "danger"}
ITEMS = {"1.03": "bankruptcy", "1.05": "cyber attack", "2.02": "earnings results", "2.06": "write-down",
         "3.01": "delisting notice", "4.02": "past accounts not reliable", "5.02": "boss or director change"}


def topics(title):
    return [k for k, rx in TOPICS.items() if re.search(rx, title, re.I)]


def headlines(sym, t, hours=24):
    root = ET.fromstring(http("https://feeds.finance.yahoo.com/rss/2.0/headline?s=%s&region=US&lang=en-US" % sym.replace(".", "-")))
    out, seen = [], set()
    for item in root.iter("item"):
        title = (item.findtext("title") or "").strip()
        try:
            when = email.utils.parsedate_to_datetime(item.findtext("pubDate")).astimezone(NY)
        except (TypeError, ValueError):
            continue
        if title.lower() in seen or t - when > dt.timedelta(hours=hours):
            continue
        seen.add(title.lower())
        link = (item.findtext("link") or "").split("?")[0]
        out.append({"when": when, "title": title, "link": link, "topics": topics(title)})
    return sorted(out, key=lambda x: x["when"], reverse=True)


def warnings(sym, name, t, hours=24):
    """Risky headlines whose title is really about this company (feeds also carry other firms' news)."""
    first = re.sub(r"^The ", "", name).split()[0].strip(",.")
    rx = re.compile(r"\b(%s|%s)\b" % (re.escape(first), re.escape(sym)), re.I)
    return [h for h in headlines(sym, t, hours) if RISKY & set(h["topics"]) and rx.search(h["title"])]


# ---------------------------------------------------------------- SEC

def contact(cfg):
    c = (os.environ.get("TRADER_SEC_CONTACT") or cfg.get("sec_contact") or "").strip()
    if "@" not in c:
        raise Stop("Company filings are off. The SEC wants a name and email with each request. "
                   "To turn them on, agree first, then set TRADER_SEC_CONTACT or sec_contact in trader/settings.json.")
    return c


def company_id(sym, who):
    for row in json.loads(http("https://www.sec.gov/files/company_tickers.json", who)).values():
        if row["ticker"] == sym.replace(".", "-"):
            return int(row["cik_str"])
    raise Stop("The SEC list has no company for %s." % sym)


def filings(sym, cfg, days=7):
    who = contact(cfg)
    r = json.loads(http("https://data.sec.gov/submissions/CIK%010d.json" % company_id(sym, who), who))["filings"]["recent"]
    since = (dt.date.today() - dt.timedelta(days)).isoformat()
    out = []
    for form, day, items in zip(r["form"], r["filingDate"], r["items"]):
        if form == "8-K" and day >= since:
            out.append({"day": day, "about": [ITEMS[i] for i in items.split(",") if i in ITEMS] or ["other news"]})
    return out


SALES = ["RevenueFromContractWithCustomerExcludingAssessedTax", "Revenues", "RevenuesNetOfInterestExpense", "SalesRevenueNet"]


def quarters(facts, tags, unit):
    """{quarter end: value}. A missing fourth quarter is the year minus its other three."""
    best = {}
    for tag in tags:
        q, y = {}, {}
        rows = (facts.get(tag) or {}).get("units", {}).get(unit, [])
        for r in sorted(rows, key=lambda r: r.get("filed", "")):
            if not r.get("start"):
                continue
            a, b = dt.date.fromisoformat(r["start"]), dt.date.fromisoformat(r["end"])
            if 80 <= (b - a).days <= 100:
                q[b] = r["val"]
            elif 350 <= (b - a).days <= 380:
                y[b] = (a, r["val"])
        for end, (start, val) in y.items():
            inside = [v for d, v in q.items() if start < d < end - dt.timedelta(60)]
            if end not in q and len(inside) == 3:
                q[end] = val - sum(inside)
        if q and (not best or max(q) > max(best)):
            best = q
    return best


def earnings(sym, cfg, n=5):
    who = contact(cfg)
    facts = json.loads(http("https://data.sec.gov/api/xbrl/companyfacts/CIK%010d.json" % company_id(sym, who), who))["facts"].get("us-gaap", {})
    sales = quarters(facts, SALES, "USD")
    profit = quarters(facts, ["NetIncomeLoss", "ProfitLoss"], "USD")
    ops = quarters(facts, ["OperatingIncomeLoss"], "USD")
    if not sales:
        raise Stop("No quarterly sales found for %s in SEC data." % sym)
    out = []
    for end in sorted(sales, reverse=True)[:n]:
        ago = next((sales[d] for d in sales if abs((end - d).days - 364) <= 12), None)
        out.append({"quarter_end": end.isoformat(), "sales": sales[end], "profit": profit.get(end), "operating": ops.get(end),
                    "growth_pct": round((sales[end] / ago - 1) * 100, 1) if ago else None})
    return out


# ---------------------------------------------------------------- Congress

HOUSE = "https://disclosures-clerk.house.gov/public_disc/"
KIND = {"P": "bought", "S": "sold", "S (partial)": "sold part of", "E": "exchanged"}
OWNER = {"SP": "spouse", "JT": "joint", "DC": "child", None: "member"}
ROW = re.compile(r"^\s*(?:(SP|JT|DC)\s+)?(\S.*?)\s+(P|S \(partial\)|S|E)\s+(\d\d/\d\d/\d{4})\s*(\d\d/\d\d/\d{4})\s+(\$[\d,]+)\s*-?\s*(\$[\d,]+)?")


def reports(name, year):
    z = zipfile.ZipFile(io.BytesIO(http(HOUSE + "financial-pdfs/%dFD.zip" % year)))
    root = ET.fromstring(z.read(next(n for n in z.namelist() if n.lower().endswith(".xml"))))
    out = []
    for m in root.iter("Member"):
        g = lambda k: (m.findtext(k) or "").strip()
        full = (g("First") + " " + g("Last")).strip()
        if g("FilingType") == "P" and name.lower() in full.lower():
            out.append({"member": full, "filed": dt.datetime.strptime(g("FilingDate"), "%m/%d/%Y").date(), "id": g("DocID"),
                        "link": HOUSE + "ptr-pdfs/%d/%s.pdf" % (year, g("DocID"))})
    return sorted(out, key=lambda r: r["filed"], reverse=True)


def parse_report(text, filed):
    lines, out = text.replace("\0", "").splitlines(), []
    for i, line in enumerate(lines):
        m = ROW.match(line)
        if not m:
            continue
        owner, asset, kind, traded, _, low, high = m.groups()
        note = ""
        for extra in lines[i + 1:i + 9]:
            if ROW.match(extra):
                break
            tail = re.search(r"\s(\$[\d,]+)\s*$", extra)
            if not high and tail:
                high, extra = tail.group(1), extra[:tail.start()]
            d = re.match(r"\s*D\s*(?:escription)?\s*:\s*(.+)", extra)
            if d:
                note = d.group(1).strip()
            elif ":" not in extra and extra.strip() and not note and len(extra.strip()) < 70:
                asset += " " + extra.strip()
        day = dt.datetime.strptime(traded, "%m/%d/%Y").date()
        ticker = re.search(r"\(([A-Z]{1,5}(?:\.[A-Z])?)\)", asset)
        out.append({"owner": OWNER[owner], "did": KIND[kind], "asset": " ".join(asset.split()), "ticker": ticker and ticker.group(1),
                    "traded": day.isoformat(), "amount": low + (" to " + high if high else ""), "days_late": (filed - day).days, "note": note})
    return out


def read_report(r):
    tool = shutil.which("pdftotext")
    if not tool:
        return None
    with tempfile.NamedTemporaryFile(suffix=".pdf") as f:
        f.write(http(r["link"]))
        f.flush()
        text = subprocess.run([tool, "-layout", f.name, "-"], capture_output=True, timeout=60).stdout.decode("utf-8", "replace")
    return parse_report(text, r["filed"])
