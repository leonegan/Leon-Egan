---
name: trader-live
description: >-
  Live data from Interactive Brokers. Once the user's IBKR connector is
  connected, reads prices, past prices, cash, holdings and orders from it and
  hands them to the trading team, with Yahoo as the backup. Read only. Use
  for "IBKR is connected", "use live data", "team report", "check my real
  account", "what is my account worth", or any trader-* request made while
  the IBKR tools are available.
---

# trader-live

Use IBKR first when its tools are in this chat. If they are missing or fail,
say so in one line and use Yahoo. Never call Yahoo data live.

## First time connected

1. Read each tool's own description before calling it. Do not guess inputs.
2. Call the account summary and one price snapshot. Show the user the total,
   the cash and the price, and ask if they match the IBKR app.
3. Find out if prices are live or delayed. If the result does not say,
   compare its time with the clock. Over 60 seconds old in market hours
   counts as delayed. Tell the user which it is.
4. Do not go further until the numbers match.

## Every check

1. Read the price of each stock held or planned. Save it:
   `python3 "${CLAUDE_SKILL_DIR}/feed.py" price DIS 134.95 --at EPOCH`, with
   `--delayed` when it is delayed. The time is the price's own time.
2. Read the summary, positions and orders. Write `trader/ibkr-account.json`
   as trader-chief describes, then run `feed.py account` on it.
3. Give the team report from trader-chief, one short line per member.
4. For the Time Machine and Entry Timer, use IBKR's past prices if they hold
   the bars those tools need. If not, say Yahoo was used.

## Rules

- Read only. Never create, change or cancel an order in a report.
- Checks run when asked, or every few minutes while a session is open. They
  do not run every second. The stop order at IBKR is the protection.
- Never save or repeat an account number, name or login. The files stay in
  `trader/`, which is git-ignored.
- Ask before real balances go on any page.
- Never show mock numbers as real ones, or real ones as mock.
