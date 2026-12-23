"""Offline tests on made-up bars. Run: python3 -m unittest discover -s .claude/skills/leon-trader/tests"""
import datetime as dt
import io
import os
import re
import sys
import tempfile
import unittest
from contextlib import redirect_stdout
from unittest import mock

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "scripts"))
import account
import core
import odds
import research
import signals
import trader
from core import NY, Stop

DAY = dt.date(2026, 12, 22)


def at(h, m, day=DAY):
    return dt.datetime(day.year, day.month, day.day, h, m, tzinfo=NY)


def bars(closes, day=DAY, start=(9, 30), step=5, wick=0.2, vol=1000):
    t, out, prev = at(*start, day=day), [], closes[0]
    for c in closes:
        out.append({"t": t, "o": prev, "h": max(prev, c) + wick, "l": min(prev, c) - wick, "c": c, "v": vol})
        prev, t = c, t + dt.timedelta(minutes=step)
    return out


UP = bars([100, 101, 100.5, 101, 102, 102.5])      # range 99.8..101.2, breaks at bar 4


class Calendar(unittest.TestCase):
    def test_holidays(self):
        self.assertEqual(sorted(core.holidays(2026)), [dt.date(2026, *x) for x in
                         [(1, 1), (1, 19), (2, 16), (4, 3), (5, 25), (6, 19), (7, 3), (9, 7), (11, 26), (12, 25)]])
        self.assertEqual(sorted(core.holidays(2027)), [dt.date(2027, *x) for x in
                         [(1, 1), (1, 18), (2, 15), (3, 26), (5, 31), (6, 18), (7, 5), (9, 6), (11, 25), (12, 24)]])

    def test_half_day_moves_the_limits(self):
        eve = dt.date(2026, 12, 24)
        self.assertEqual(core.session(eve)[1].hour, 13)
        self.assertEqual(core.cutoff(eve, "15:55"), at(12, 55, eve))
        self.assertEqual(core.cutoff(eve, "09:45"), at(9, 45, eve))

    def test_irish_time_when_the_clocks_differ(self):
        self.assertIn("14:30 Irish", core.both(at(9, 30)))
        self.assertIn("13:30 Irish", core.both(at(9, 30, dt.date(2026, 3, 16))))   # US changes clocks first

    def test_next_open_skips_christmas(self):
        self.assertEqual(core.next_open(at(14, 0, dt.date(2026, 12, 24))).date(), dt.date(2026, 12, 28))


class Charts(unittest.TestCase):
    def test_breakout_needs_a_close(self):
        self.assertEqual(signals.breakout(UP)["i"], 4)
        wick = bars([100, 101, 100.5, 101]) + [dict(UP[4], c=101.1, h=105)]
        self.assertIsNone(signals.breakout(wick)["i"])

    def test_unfinished_bar_does_not_count(self):
        self.assertEqual(len(core.closed_bars(UP, at(9, 54))), 4)
        self.assertEqual(len(core.closed_bars(UP, at(9, 55))), 5)

    def test_live_tick_is_not_a_bar(self):
        t = int(at(10, 0).timestamp())
        q = {"open": [1, 1], "high": [1, 1], "low": [1, 1], "close": [1, 1], "volume": [1, 1]}
        self.assertEqual(len(core._bars({"timestamp": [t, t + 137], "indicators": {"quote": [q]}}, 300)), 1)

    def test_rsi(self):
        self.assertEqual(signals.rsi(list(range(1, 40))), 100)
        self.assertLess(signals.rsi(list(range(40, 1, -1))), 1)
        self.assertAlmostEqual(signals.rsi([1, 2] * 20), 50, delta=5)

    def test_daily_setups(self):
        self.assertIn("20-day high", signals.daily_setups([100 + i % 3 for i in range(40)] + [110]))
        self.assertIn("oversold", signals.daily_setups([100 - i for i in range(40)]))
        self.assertEqual(signals.daily_setups([1, 2]), [])


class Replays(unittest.TestCase):
    def days(self, moves):
        return [bars([100 + m * i for i in range(78)], day=dt.date(2026, 9, 1) + dt.timedelta(n), wick=0) for n, m in enumerate(moves)]

    def test_up_days_hit_the_target_and_down_days_the_stop(self):
        up, r = odds.replay(self.days([.05] * 5), 100, 99, 101, 5, 77, 300)
        self.assertEqual((up["target"], round(r, 6)), (1, 1))
        down, r = odds.replay(self.days([-.05] * 5), 100, 99, 101, 5, 77, 300)
        self.assertEqual(down["stop"], 1)
        self.assertLessEqual(r, -1)

    def test_no_drift_is_about_even(self):
        import random
        rnd, days = random.Random(1), []
        for n in range(40):
            p, c = 100, []
            for _ in range(78):
                p *= 1 + rnd.choice((-.001, .001))
                c.append(p)
            days.append(bars(c, day=dt.date(2026, 9, 1) + dt.timedelta(n), wick=0))
        sim, r = odds.replay(days, 100, 99.5, 100.5, 5, 77, 4000)
        self.assertAlmostEqual(sim["target"], sim["stop"], delta=.08)
        self.assertAlmostEqual(r, 0, delta=.08)

    def test_verdicts(self):
        self.assertEqual(odds.judge(.2, [1] * 5)[0], "NOT ENOUGH HISTORY")
        self.assertEqual(odds.judge(.2, [1, -1] * 15)[0], "NO PROVEN EDGE")
        self.assertEqual(odds.judge(.2, [1, 1, 1, -1] * 10)[0], "SOME EDGE IN THE PAST")
        self.assertEqual(odds.judge(.2, [-1, -1, -1, 1] * 10)[0], "LOSING RECORD")
        self.assertIn("do not agree", odds.judge(-.1, [1, 1, 1, -1] * 10)[1])


class Money(unittest.TestCase):
    def setUp(self):
        self.t = at(10, 0)
        self.cfg = dict(core.SETTINGS, slippage_pct=0)
        self.plan = {"symbol": "AMD", "setup": "breakout", "made": self.t.isoformat(), "entry": 100, "stop": 98, "target": 104, "reward_risk": 2}
        self.book = {"open": [], "closed": []}
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        for target, name, value in ((core, "FOLDER", tmp.name), (account, "usd_per", lambda c: 1.25)):
            p = mock.patch.object(target, name, value)
            p.start()
            self.addCleanup(p.stop)

    def guard(self, price=100, t=None, **kw):
        return account.guard(self.plan, price, 1.25, dict(self.cfg, **kw), self.book, t or self.t)

    def test_size_in_euro(self):
        k = self.guard()                    # EUR 45 aim, EUR 1.60 a share plus EUR 1.60 fees
        self.assertEqual((k["shares"], k["risk"], k["cost"], k["pass"]), (27, 44.8, 2160, True))
        self.assertEqual(self.guard(max_position_pct=20)["shares"], 12)

    def test_blocks(self):
        for words, kw in (("entry hours", dict(t=at(9, 40))), ("closed", dict(t=at(17, 0))), ("another day", dict(t=at(10, 0, dt.date(2026, 12, 23)))),
                          ("blocked list", dict(blocked=["AMD"])), ("reward", dict(price=102)), ("daily limit", dict(max_loss_per_day=40)),
                          ("zero shares", dict(max_loss_per_trade=1))):
            k = self.guard(**kw)
            self.assertFalse(k["pass"])
            self.assertIn(words, " ".join(k["blocks"]))

    def test_day_limits_count_losses_and_trades(self):
        old = {"symbol": "KO", "opened": self.t.isoformat(), "closed": self.t.isoformat(), "pnl": -50, "risk": 50, "cost": 1}
        self.book["closed"] = [old] * 3
        text = " ".join(self.guard()["blocks"])
        self.assertIn("already made 3", text)
        self.assertIn("daily limit", text)

    def test_brakes(self):
        lost = lambda pnl, day=DAY: {"symbol": "KO", "opened": at(9, 50, day).isoformat(), "closed": at(9, 55, day).isoformat(), "pnl": pnl, "risk": 1, "cost": 1}
        old = dt.date(2026, 12, 1)
        self.book["closed"] = [lost(-300, old)]
        k = self.guard()
        self.assertTrue(k["pass"] and k["half_size"])
        self.assertLessEqual(k["risk"], 22.5)
        self.book["closed"] = [lost(-500, old)]
        self.assertIn("below its best", " ".join(self.guard()["blocks"]))
        self.book["closed"] = [lost(-1)] * 3
        self.assertIn("in a row", " ".join(self.guard(max_trades_per_day=9)["blocks"]))
        self.book["closed"] = [lost(-240, dt.date(2026, 12, 21))]
        self.assertIn("weekly limit", " ".join(self.guard()["blocks"]))

    def test_small_trades_are_blocked_by_fees(self):
        self.assertIn("fees are", " ".join(self.guard(max_loss_per_trade=8)["blocks"]))

    def test_buy_needs_the_exact_fresh_ticket(self):
        core.save("plan.json", self.plan)
        with mock.patch.object(account, "quote", lambda s, t: (100, "test")):
            self.assertRaises(Stop, account.buy, self.t, self.cfg, "AMD", 27)
            account.check(self.t, self.cfg)
            self.assertRaises(Stop, account.buy, self.t, self.cfg, "AMD", 26)
            self.assertRaises(Stop, account.buy, self.t + dt.timedelta(minutes=11), self.cfg, "AMD", 27)
            p = account.buy(self.t, self.cfg, "AMD", 27)
            self.assertLessEqual(p["risk"], self.cfg["max_loss_per_trade"])
            self.assertRaises(Stop, account.buy, self.t, self.cfg, "AMD", 27)     # one yes, one trade
        self.assertEqual(len(account.book()["open"]), 1)

    def test_buy_refuses_when_the_price_ran(self):
        core.save("plan.json", self.plan)
        with mock.patch.object(account, "quote", lambda s, t: (100, "test")):
            account.check(self.t, self.cfg)
        with mock.patch.object(account, "quote", lambda s, t: (101, "test")):
            self.assertRaises(Stop, account.buy, self.t, self.cfg, "AMD", 27)

    def test_settle(self):
        pos = {"opened": self.t.isoformat(), "stop": 98, "target": 104}
        go = lambda c, **k: account.settle(pos, bars(c, start=(10, 0), **k), "15:55")
        self.assertEqual(go([100, 105])[::2], (104, "target"))
        self.assertEqual(go([100, 97])[::2], (98, "stop"))
        self.assertIsNone(go([100, 101]))
        self.assertEqual(go([100] * 80)[2], "end of day")
        gap = bars([100, 100], start=(10, 0))
        gap[1].update(o=95, l=94, c=95)
        self.assertEqual(account.settle(pos, gap, "15:55")[0], 95)              # a gap fills worse than the stop
        both = bars([100], start=(10, 0))
        both[0].update(h=110, l=90)
        self.assertEqual(account.settle(pos, both, "15:55")[2], "stop")         # unclear bar counts as the loss

    def test_profit_in_euro_and_cash(self):
        pos = {"symbol": "AMD", "shares": 10, "entry": 100, "stop": 98, "fx": 1.25, "cost": 800, "risk": 16, "opened": self.t.isoformat()}
        self.book["open"].append(pos)
        self.assertEqual(account.cash(self.cfg, self.book), 4200)
        done = account.close(self.book, pos, 104, self.t, "target", self.cfg)
        self.assertEqual((done["pnl"], done["r"]), (30.4, 1.9))
        self.assertEqual(account.cash(self.cfg, self.book), 5030.4)

    def test_alert_rings_once(self):
        core.save("alerts.json", [{"symbol": "AMD", "kind": "above", "value": 99}, {"symbol": "AMD", "kind": "move", "value": 50}])
        with mock.patch.object(account, "chart", lambda s: {"price": 100, "prev": 98}):
            self.assertEqual([len(account.alerts(self.t)), len(account.alerts(self.t))], [1, 0])

    def test_ibkr_price_is_used_only_when_live_and_fresh(self):
        stamp = int(core.now().timestamp())
        page = ('{"chart":{"result":[{"meta":{"regularMarketPrice":100,"previousClose":99,"regularMarketTime":%d}}]}}' % (stamp - 30)).encode()
        with mock.patch.object(core, "http", lambda *a: page), redirect_stdout(io.StringIO()):
            core._kept.clear()
            for extra, want in (([str(stamp)], 101), ([str(stamp), "--delayed"], 100), ([str(stamp - 900)], 100)):
                self.assertEqual(trader.main(["ibkr", "AMD", "101", "--at"] + extra), 0)
                self.assertEqual(core.chart("AMD")["price"], want)
            self.assertEqual(trader.main(["ibkr", "AMD", "101", "--at", str(stamp + 900)]), 1)

    def test_book_rings_alerts(self):
        core.save("alerts.json", [{"symbol": "AMD", "kind": "above", "value": 99}])
        with mock.patch.object(account, "chart", lambda s: {"price": 100, "prev": 98}), redirect_stdout(io.StringIO()) as out:
            self.assertEqual(trader.main(["book"]), 0)
        self.assertIn("ALERT: AMD", out.getvalue())

    def test_settings(self):
        with redirect_stdout(io.StringIO()) as out:
            self.assertEqual(trader.main(["settings", "budget=1000", "max_loss_per_trade=10", "blocked=tsla,gme"]), 0)
            self.assertEqual(trader.main(["settings", "budget=lots"]), 1)
            self.assertEqual(trader.main(["settings", "nonsense=1"]), 1)
        self.assertEqual((core.settings()["budget"], core.settings()["blocked"]), (1000, ["TSLA", "GME"]))


class Reading(unittest.TestCase):
    def test_topics(self):
        self.assertIn("legal", research.topics("Court orders Acme to pay"))
        self.assertEqual(research.topics("Acme opens a shop"), [])

    def test_sec_is_off_without_contact(self):
        with mock.patch.dict(os.environ, {"TRADER_SEC_CONTACT": ""}), mock.patch.object(research, "http", side_effect=AssertionError):
            self.assertRaises(Stop, research.earnings, "AMD", dict(core.SETTINGS))

    def test_fourth_quarter_is_worked_out(self):
        rows = [("2025-01-01", "2025-03-31", 10), ("2025-04-01", "2025-06-30", 20), ("2025-07-01", "2025-09-30", 30), ("2025-01-01", "2025-12-31", 100)]
        facts = {"Revenues": {"units": {"USD": [dict(start=a, end=b, val=v, filed=b) for a, b, v in rows]}}}
        self.assertEqual(research.quarters(facts, research.SALES, "USD")[dt.date(2025, 12, 31)], 40)

    def test_congress_report(self):
        text = """
   SP          Example Motors, Inc. - Common          P                 07/24/2026 07/24/2026            $1,000,001 -
               Stock (EXM) [ST]                                                                          $5,000,000
           F      S         : New
           D              : Purchased 10,000 shares.
               Other Co (OTH) [ST]    S (partial)     07/01/2026 07/02/2026   $15,001 - $50,000
"""
        a, b = research.parse_report(text, dt.date(2026, 8, 21))
        self.assertEqual((a["ticker"], a["owner"], a["did"], a["amount"], a["days_late"], a["note"]),
                         ("EXM", "spouse", "bought", "$1,000,001 to $5,000,000", 28, "Purchased 10,000 shares."))
        self.assertEqual((b["ticker"], b["owner"], b["did"], b["amount"]), ("OTH", "member", "sold part of", "$15,001 to $50,000"))


class Review(unittest.TestCase):
    def row(self, pnl=10, start=at(10, 0), end=at(11, 0), **kw):
        return dict({"symbol": "KO", "stop": 9, "risk": 40, "pnl": pnl, "opened": start.isoformat(), "closed": end.isoformat()}, **kw)

    def dont(self, *rows):
        return " ".join(account.review(list(rows), core.SETTINGS)["dont"])

    def test_what_not_to_do(self):
        self.assertEqual(self.dont(self.row()), "")
        for words, rows in (("without a stop", [self.row(stop=None, risk=None)]), ("more than your limit", [self.row(risk=80)]),
                            ("past your stop", [self.row(-60)]), ("after", []), ("overnight", [self.row(end=at(11, 0, dt.date(2026, 12, 23)))]),
                            ("entry hours", [self.row(start=at(9, 35))]), ("trades-per-day", [self.row()] * 4),
                            ("average loss is bigger", [self.row(5), self.row(-30)]),
                            ("of a loss", [self.row(-10), self.row(start=at(11, 5), end=at(11, 30))])):
            if rows:
                self.assertIn(words, self.dont(*rows))

    def test_log(self):
        with tempfile.TemporaryDirectory() as d, mock.patch.object(core, "FOLDER", d), redirect_stdout(io.StringIO()) as out:
            args = ["log", "KO", "10", "100", "104", "--stop", "98", "--fx", "1.25", "--opened", "2026-12-22T15:00+00:00", "--closed", "2026-12-22T16:00+00:00"]
            self.assertEqual(trader.main(args), 0)
            self.assertEqual(trader.main(args), 1)                       # the same trade twice
            self.assertEqual(trader.main(args[:-1] + ["2026-12-22T14:00+00:00"]), 1)
            self.assertEqual(trader.main(["review"]), 0)
        self.assertEqual(len([x for x in out.getvalue().splitlines() if x.startswith("LOGGED")]), 1)
        self.assertIn("TRIAL ACCOUNT: 1 trades, 1 winners, total €30.40", out.getvalue())


class Advice(unittest.TestCase):
    def test_buy_needs_everyone_to_agree(self):
        edge, none = "SOME EDGE IN THE PAST", "NO PROVEN EDGE"
        d = trader.decide
        self.assertEqual(d("FRIENDLY", True, edge, .4, []), "BUY")
        self.assertEqual(d("FRIENDLY", True, none, .4, ["x"]), "WATCH")
        self.assertEqual(d("FRIENDLY", True, none, -.1, ["x"]), "NO")
        self.assertEqual(d("FRIENDLY", False, edge, .4, []), "NO")
        self.assertEqual(d("HOSTILE", True, edge, .4, []), "NO")
        self.assertEqual(d("FRIENDLY", True, edge, .4, ["x"] * 4), "NO")


class Safety(unittest.TestCase):
    ALLOWED = {"query2.finance.yahoo.com", "feeds.finance.yahoo.com", "www.nasdaqtrader.com", "www.sec.gov", "data.sec.gov",
               "disclosures-clerk.house.gov"}

    def test_only_public_data_sites_and_no_orders(self):
        folder = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "scripts")
        hosts = set()
        for name in os.listdir(folder):
            if name.endswith(".py"):
                with open(os.path.join(folder, name), encoding="utf-8") as f:
                    text = f.read()
                hosts |= set(re.findall(r"https?://([^/\"'\s]+)", text))
                for bad in (r"place_\w*order", r"api_?key", r"method\s*=", r"data\s*=\s*urllib", r"\bimport (requests|socket|http)\b", r"alpaca"):
                    self.assertIsNone(re.search(bad, text, re.I), "%s in %s" % (bad, name))
        self.assertEqual(hosts, self.ALLOWED)


if __name__ == "__main__":
    unittest.main()
