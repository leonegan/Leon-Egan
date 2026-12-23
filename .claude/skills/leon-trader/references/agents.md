# How each agent thinks

**Market Mood.** Score from -5 to +5. SPY and QQQ each give a point for being up today and a point for being above
today's average traded price (VWAP), and lose a point for the opposite. Sectors add one if 65% are up and take one if
only 35% are. A VIX of 25 or more takes one. +3 or more is FRIENDLY, -3 or less is HOSTILE.

**Scout, breakouts.** The line is the highest price in the first 15 minutes. A breakout is the first finished 5-minute
bar that closes above it. A spike that falls back doesn't count. Stocks now back under the line are counted as failed.
Grade out of 100:

| Sign | Points |
|---|---|
| Beating SPY by half a percent (12 if by less) | 25 |
| 1.5 times its usual trading for this time of day (12 if just above usual) | 25 |
| Above today's average price | 20 |
| Within half the opening range of the line | 15 |
| Broke out in the last 15 minutes (5 if in the last hour) | 10 |

The most is 95. The points are a judgement, not fitted to results.

**Scout, daily.** Uses closing prices: a 20-day high, a flag (up over 10%, then five closes inside 5%), back above the
20-day average, oversold (RSI under 30), and the first up day from oversold.

**News.** Topics come from words in the title, so they can be wrong. Warnings show only when the title names the company.
Read the story before repeating a claim.

**Timer.** Same rule as the scout, on one stock, or on a level the user names.

**Planner.** The stop is the middle of the opening range. The target is twice the risk unless changed. It uses the price
now, not the price at the breakout. Everything closes by 15:55 New York time.

**Odds.** Rebuilds the rest of today from the stock's last 60 days, in 15-minute blocks at the same time of day. If one bar
touches both stop and target it counts as the stop. It also runs the rule on each real past day. "SOME EDGE IN THE PAST"
needs the past average to sit above zero by more than 1.65 standard errors, so most stocks get "NO PROVEN EDGE". That is
the honest answer. Even a pass can be luck when many stocks are tried.

**Sceptic.** Looks for a weak market, a failed or stale breakout, a price under today's average, quiet trading, chasing,
risky news and unproven odds. Three or more reasons means skip.

**Trading Advisor.** Judges the three best breakouts in full. BUY needs all of these: Risk Guard passes, the past record
shows an edge, the market isn't hostile, and the Sceptic has at most one objection. WATCH means a positive past average that
isn't proven, with at most three objections. Anything else is no trade.

**Risk Guard.** Shares are the smallest of three limits: max loss, biggest position, spare cash. It aims at 90% of the max
loss so a small price move before the fill stays inside the limit. It blocks on reward, entry hours, trades per day, open
trades, the daily and weekly loss limits, blocked stocks and old plans. All money includes broker fees, modelled on
Interactive Brokers' fixed US plan ($0.005 a share, minimum $1), and it blocks when fees pass 20% of the planned loss.
Account brakes: 5% below its best means half size, 10% below means no new trades, and 3 losses in a row ends the day. The daily limit counts today's losses plus the risk still open.

**Practice Broker.** Fills at the latest price plus a small cost (`slippage_pct`). A gap past the stop fills at the worse
price. Closed trades use the exchange rate at closing time, so euro results include currency moves.

**Earnings.** Fourth quarters are the full year minus the other three. Growth compares with the same quarter a year ago.

**Congress.** House only. Senate reports need a person to accept terms on the Senate site.

**Coach.** Under 30 trades is too few to judge. It flags selling by hand, trades with no proven edge and losses bigger
than planned.
