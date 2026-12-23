#!/usr/bin/env python3
"""Hands Interactive Brokers data that Claude has read to the trading team. Never contacts a broker, never places an order.
feed.py price DIS 134.95 --at 1798045507 [--delayed]    save one price
feed.py use DIS                                          which price to use now
feed.py account trader/ibkr-account.json                 check the file and print the Chief's report"""
import argparse, json, math, os, re, subprocess, sys, time
MAX_AGE = 300  # seconds; an older IBKR price is not used
def path(root): return os.path.join(root, "ibkr-prices.json")
def load(root):
    try: return json.load(open(path(root)))
    except (OSError, ValueError): return {}
def fresh(root, sym, now=None):
    """The IBKR price for sym if it is recent and not delayed, else None."""
    p = load(root).get(sym.upper()); now = now or time.time()
    return p if p and not p["delayed"] and -60 <= now - p["at"] <= MAX_AGE else None
def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter); p.add_argument("--root", default="trader"); s = p.add_subparsers(dest="cmd", required=True)
    a = s.add_parser("price"); a.add_argument("symbol"); a.add_argument("price", type=float); a.add_argument("--at", type=int, required=True); a.add_argument("--delayed", action="store_true")
    s.add_parser("use").add_argument("symbol"); s.add_parser("account").add_argument("file"); o = p.parse_args()
    if o.cmd == "price":
        if not re.fullmatch(r"[A-Za-z]{1,5}([.][A-Za-z])?", o.symbol) or not (math.isfinite(o.price) and o.price > 0): p.error("needs a plain ticker and a price above zero")
        if o.at > time.time() + 60: p.error("the price time is in the future")
        d = load(o.root); d[o.symbol.upper()] = dict(price=o.price, at=o.at, delayed=o.delayed); os.makedirs(o.root, exist_ok=True)
        json.dump(d, open(path(o.root) + ".tmp", "w"), indent=1); os.replace(path(o.root) + ".tmp", path(o.root)); print("Saved.", "Delayed: shown only, not used for stops." if o.delayed else "")
    elif o.cmd == "use":
        q = fresh(o.root, o.symbol); print(f"IBKR {q['price']}" if q else "YAHOO (no fresh live IBKR price)")
    else: sys.exit(subprocess.run([sys.executable, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "trader-chief", "chief.py"), "report", "--account", o.file]).returncode)
if __name__ == "__main__": main()
