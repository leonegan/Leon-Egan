"""Offline tests. Run: python3 -m unittest discover -s .claude/skills/leon-investor/tests"""
import datetime as dt
import io
import os
import re
import sys
import tempfile
import unittest
from contextlib import redirect_stdout
from unittest import mock

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "scripts"))
import invest
import core


def fake(closes, price=None):
    return lambda sym, *a: {"name": "Acme Corp", "price": price or closes[-1], "time": None, "bars": [{"c": x} for x in closes]}


class Investor(unittest.TestCase):
    def setUp(self):
        d = tempfile.TemporaryDirectory()
        self.addCleanup(d.cleanup)
        for p in (mock.patch.object(core, "FOLDER", d.name), mock.patch.object(invest, "usd_per", lambda c: 1.25),
                  mock.patch.object(invest, "chart", fake([100.0] * 250)), mock.patch.object(invest.research, "warnings", lambda *a: [])):
            p.start()
            self.addCleanup(p.stop)

    def run_it(self, *args):
        with redirect_stdout(io.StringIO()) as out:
            code = invest.main(list(args))
        return code, out.getvalue()

    def test_holding_in_euro(self):
        self.assertEqual(self.run_it("portfolio")[0], 1)
        self.assertEqual(self.run_it("hold", "ACME", "2", "150")[0], 0)
        out = self.run_it("portfolio")[1]
        self.assertIn("worth €160.00, paid €150.00, result €10.00 (+6.7%)", out)     # 2 x $100 / 1.25
        self.assertIn("RISK: over 25% in one company", out)
        self.assertIn("result €90.00", self.run_it("whatif", "ACME", "150")[1])
        self.assertIn("REPLACED", self.run_it("hold", "ACME", "1", "80")[1])
        self.assertEqual(len(core.load(invest.FILE)), 1)
        self.assertEqual(self.run_it("drop", "ACME")[0], 0)
        self.assertEqual(self.run_it("drop", "ACME")[0], 1)

    def test_bad_input_is_refused(self):
        for args in (("hold", "ACME", "0", "10"), ("hold", "ACME", "1", "10", "--date", "2099-01-01"), ("whatif", "ACME", "0"), ("tax", "10", "--used", "2000")):
            self.assertEqual(self.run_it(*args)[0], 1)

    def test_missing_price_is_said(self):
        self.run_it("hold", "ACME", "1", "80")
        self.run_it("hold", "GONE", "1", "80")
        good = fake([100.0] * 250)

        def some(sym, *a):
            if sym == "GONE":
                raise core.Stop("no")
            return good(sym)
        with mock.patch.object(invest, "chart", some):
            out = self.run_it("portfolio")[1]
        self.assertIn("worth €80.00, paid €80.00", out)
        self.assertIn("GONE: price could not be read", out)

    def test_flags(self):
        with mock.patch.object(invest, "chart", fake([100.0] * 50 + [200.0] * 150 + [100.0] * 50)):
            f = invest.facts("ACME")
        self.assertAlmostEqual(f["worst"], -50)
        self.assertEqual(f["year"], 0)
        calm = dict(f, quarter=5, swing=1)
        text = " ".join(invest.flags(dict(f, swing=3), calm))
        for words in ("trend is down", "fell 50%", "worse than the US market", "3.0 times"):
            self.assertIn(words, text)
        self.assertEqual(self.run_it("checkup", "ACME")[0], 0)
        self.assertIn("ACME", self.run_it("compare", "ACME", "SPY")[1])

    def test_irish_tax(self):
        self.assertEqual(invest.cgt(1270), 0)
        self.assertEqual(invest.cgt(2270), 310)
        self.assertEqual(invest.cgt(500, used=1270), 155)
        self.assertEqual(invest.cgt(-50), 0)

    def test_no_order_code(self):
        with open(os.path.join(HERE, "..", "scripts", "invest.py"), encoding="utf-8") as f:
            self.assertIsNone(re.search(r"place_\w*order|api_?key|https?://|import (requests|socket|http)\b", f.read(), re.I))


if __name__ == "__main__":
    unittest.main()
