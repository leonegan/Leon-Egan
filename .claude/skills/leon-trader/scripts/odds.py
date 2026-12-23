"""Odds: replay the rest of the day many times, and check the real record."""
import datetime as dt
import math
import random

from core import Stop, chart, session
from signals import breakout

BLOCK = 3     # bars drawn together (15 minutes), so short runs of momentum survive


def full_days(bars, before):
    days = {}
    for b in bars:
        d = b["t"].date()
        s = session(d)
        if d < before and s and s[1].hour == 16 and s[0] <= b["t"] < s[1]:
            days.setdefault(d, []).append(b)
    return [v for _, v in sorted(days.items()) if len(v) == 78]


def replay(days, entry, stop, target, start, end, runs=10000, seed=7):
    """Bars start..end-1 are rebuilt from the stock's own past days, in 15-minute blocks."""
    shapes = [[None] + [(b["o"] / a["c"], b["h"] / a["c"], b["l"] / a["c"], b["c"] / a["c"])
                        for a, b in zip(d, d[1:])] for d in days]
    rnd, risk = random.Random(seed), entry - stop
    hit = {"target": 0, "stop": 0, "neither": 0}
    total = 0.0
    for _ in range(runs):
        p, k, result = entry, start, None
        while k < end and result is None:
            day, shift = rnd.choice(shapes), rnd.randint(-2, 2)
            for j in range(k, min(k + BLOCK, end)):
                o, h, l, c = day[min(max(j + shift, 1), 77)]
                if p * l <= stop:                       # stop first when a bar touches both
                    result, r = "stop", (min(p * o, stop) - entry) / risk
                    break
                if p * h >= target:
                    result, r = "target", (target - entry) / risk
                    break
                p *= c
            k += BLOCK
        if result is None:
            result, r = "neither", (p - entry) / risk
        hit[result] += 1
        total += r
    return {k: v / runs for k, v in hit.items()}, total / runs


def record(days, reward, end, stop_at=0.5):
    """The same breakout rule on each real past day. Returns the result of each trade in R."""
    out = []
    for d in days:
        h = breakout(d)
        if not h or h["i"] is None or h["i"] + 1 >= end:
            continue
        entry, stop = h["bar"]["c"], h["low"] + (h["high"] - h["low"]) * stop_at
        risk = entry - stop
        target, r = entry + reward * risk, None
        for b in d[h["i"] + 1:end]:
            if b["l"] <= stop:
                r = (min(b["o"], stop) - entry) / risk
            elif b["h"] >= target:
                r = reward
            if r is not None:
                break
        out.append(r if r is not None else (d[end - 1]["c"] - entry) / risk)
    return out


def judge(sim_r, results):
    """Only call it an edge when the real record is clearly above zero, not just lucky."""
    n = len(results)
    if n < 15:
        return "NOT ENOUGH HISTORY", "only %d past trades to learn from" % n
    mean = sum(results) / n
    err = math.sqrt(sum((x - mean) ** 2 for x in results) / (n - 1) / n)
    if mean - 1.65 * err > 0 and sim_r > 0:
        return "SOME EDGE IN THE PAST", "the past record is above zero by more than luck usually explains"
    if mean - 1.65 * err > 0:
        return "NO PROVEN EDGE", "the past record looks good, but the replays of the rest of today do not agree"
    if mean + 1.65 * err < 0:
        return "LOSING RECORD", "this setup has lost on this stock lately"
    return "NO PROVEN EDGE", "the results cannot be told apart from luck"


def run(plan, t, flat, runs=10000):
    days = full_days(chart(plan["symbol"], "60d", "5m")["bars"], t.date())
    if len(days) < 20:
        raise Stop("Only %d full past days of data for %s. The odds need 20." % (len(days), plan["symbol"]))
    opening = session(t.date())
    if not opening:
        raise Stop("The market is shut today.")
    slot = lambda x: int((x - opening[0]) / dt.timedelta(minutes=5))
    start, end = max(slot(t), 1), slot(flat)
    if start >= end:
        raise Stop("It is too late in the day to replay this trade.")
    sim, sim_r = replay(days, plan["entry"], plan["stop"], plan["target"], start, end, runs)
    past = record(days, plan["reward_risk"], end) if plan["setup"] == "breakout" else []
    word, why = judge(sim_r, past)
    return {"replays": runs, "days": len(days), "sim": sim, "sim_avg_r": round(sim_r, 3), "past_trades": len(past),
            "past_wins": sum(r > 0 for r in past), "past_avg_r": round(sum(past) / len(past), 3) if past else None,
            "verdict": word, "why": why}
