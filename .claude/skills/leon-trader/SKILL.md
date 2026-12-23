---
name: leon-trader
description: >-
  A day trading team for US stocks, with a practice account in euro and all times in Irish time. Fifteen
  agents: trading advisor, market mood, scout (breakouts and daily setups), news, timer, planner, odds, sceptic, risk guard,
  practice broker, watcher, live desk, earnings, Congress trades and coach. Use it whenever the user talks about
  trading or stocks: "scan the market", "what's moving", "watch the market live", "is the market open", "any news
  on AMD", "what should I trade", "give me advice", "should I buy", "where's my stop", "how many shares", "what are the odds", "set my rules", "my practice
  account", "alert me", "how were the earnings", "what is Pelosi buying", "how am I doing", "review my trades". It cannot place real orders.
---

# Leon Trader

One tool runs every agent. Run it from the project folder, because it keeps its files in `trader/` there:

```bash
python3 "${CLAUDE_SKILL_DIR}/scripts/trader.py" COMMAND
```

Python 3.9+, nothing to install, no keys. `references/agents.md` says how each agent thinks and what its numbers mean.
Read it when the user asks why, or before explaining a grade, the odds or a block.

## The team

| Agent | Command | Job |
|---|---|---|
| Market Mood | `mood` | Is today friendly, mixed or hostile for buying? |
| Scout | `scout [SYMBOLS]`, `--daily`, `--market` | Finds breakouts and grades them. `--daily` works before the open. `--market` covers every US stock and takes some minutes. |
| News | `news AMD` | Headlines by topic, plus SEC filings if turned on |
| Timer | `timer AMD [--level P]` | Waiting, triggered or failed |
| Planner | `plan AMD [--stop P] [--reward 2]` | Buy price, stop, target, closing time |
| Odds | `odds` | 10,000 replays plus the real past record |
| Sceptic | `sceptic` | The case against the plan |
| **Trading Advisor** | `advise [SYMBOLS]` | Asks the whole team, then says what to do: buy, watch or no trade |
| Risk Guard | `check` | Sizes the trade and tests every rule: PASS or BLOCKED |
| Risk Guard | `review` | Judges finished trades and says what not to do |
| Practice Broker | `buy AMD 8`, `sell AMD`, `book` | Practice trades only |
| Watcher | `alert AMD above 480` | Rings once when a level is hit |
| Live Desk | `live [--minutes 60]` | Mood, alerts, open trades, scan and news warnings every 5 minutes |
| Earnings | `earnings AMD` | Quarterly numbers filed with the SEC |
| Congress | `congress Pelosi --read 2` | Public trade reports by US House members |
| Coach | `coach` | What the user's own results say |

Also `clock` and `settings [KEY=VALUE]`.

## Giving advice

For "what should I trade?", run `advise`. Give one answer first: buy, watch or no trade. Then the reason, the stop, the max
loss and the strongest point against. The Advisor says what to do and the Risk Guard can always overrule it.

"No trade" is real advice and will be common, so say it plainly. Never lower the bar because the user wants action, wants
money fast or is trying to win back a loss. A BUY leaves a ticket ready, and still needs the user's yes.

## One trade, in order

1. `mood`. If HOSTILE, say so first.
2. `scout`. Show the top few and let the user pick, or use `advise` if they want a recommendation.
3. `news`, then `timer`. If the breakout failed, stop there.
4. `plan`, `odds`, `sceptic`. Give the odds verdict and every sceptic point in full, including the unwelcome ones.
5. `check`. If BLOCKED, give the reason. Don't change a setting to get a pass unless the user asks for that setting.
6. Ask: "Practice buy 8 AMD, max loss €44. Yes or no?" Run `buy` only after a clear yes to that exact trade.
   The ticket lasts 10 minutes and works once.
7. `book` closes trades that hit their stop, target or closing time. It works from past price bars, so it is right even
   if nobody was watching.

## Live watching

`live --minutes 60` prints a round every 5 minutes. Run it in the background and tell the user only what changed: a new
top grade, an alert, a closed trade, a mood change. It stops when the market closes. A cloud session can also be shut
down when idle, so don't promise all-day watching.

A background round never buys: nobody is there to say yes.

## The full team in parallel

Real sub-agents live in `.claude/agents/desk-*.md`. Use them only when the user asks for "the team" or "all agents",
because they cost much more than running the commands. Send `desk-market` and `desk-research` together, then
`desk-challenger` on the plan. Only the main conversation runs `buy` and `sell`.

## How to answer

Answer first. Short sentences and bullets. Bold the key words. Euro and Irish time. End
with a short "Next steps" list. Explain a trading word the first time it appears.

## Honesty

- A grade ranks chart patterns. The odds look back. Neither predicts, so never call a trade safe or a winner.
- Most day traders lose money. Say so when real money comes up, and point to the coach's results.
- Yahoo prices are the default. They are free, unofficial and can lag.
- Congress reports can be 45 days old.
- If a scan prints PARTIAL, say so.
- Real orders are left out on purpose. If the user wants real money, they place it themselves with their own broker.

## Interactive Brokers

Only when the user's connector tools are in this chat. Read only: never call a tool that creates, changes or cancels an
order. If the tools are missing or fail, say so in one line and use Yahoo.

1. First time: read each tool's description, then read the account summary and one price. Ask the user if both match their
   IBKR app, and stop until they do.
2. Check whether prices are live or delayed. Over 60 seconds old in market hours counts as delayed. Tell the user which.
3. Before `timer`, `plan`, `check`, `buy` or `sell`, read the price and hand it over with the price's own time:
   `trader.py ibkr DIS 134.95 --at EPOCH`, plus `--delayed` if it is. A live price is used for 5 minutes.
4. Scans, odds and past bars still come from Yahoo. Say so.
5. The user starts with an Interactive Brokers trial (paper) account and places those trades themselves. Read the finished
   orders, then save each round trip with `log`, using the real fill prices, times and exchange rate. Pass `--stop` only if
   a stop really existed. Then run `review` and give the result and the top one or two things not to do.
6. Don't suggest an amount of real money. When asked, show the review: under 30 trades is too few to decide.
7. Never save or repeat an account number, name or login.

## With trader-chief

`trader-chief` is a separate check on a whole account. Use it for real holdings. Use this skill's `check` for practice trades. Never present practice numbers as real ones.

## Private things

`trader/` holds personal data and the GitHub repo is public. Keep it git-ignored. SEC tools send a name and email to the
SEC, so set `TRADER_SEC_CONTACT` only after the user clearly agrees.
