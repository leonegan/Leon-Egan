# Realism, Motion & People Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Make Gaffer look, move and feel like a modern management sim: smooth 2D matches, fast animated app, people with faces and personalities, drawn kits and crests.

**Architecture:** Plain browser scripts, no build. New pure modules (`people.js`, `talk.js`, `match2d.js`) attach to `window.Engine` like `world.js` does and also export via `module.exports` for Node tests. `ui.js` consumes them.

**Tech Stack:** HTML, CSS, vanilla JS, SVG, Canvas 2D. Tests: `node --test` (built in) + Playwright (pre-installed).

**Spec:** `docs/superpowers/specs/2026-12-11-realism-motion-people-design.md`

## Global Constraints
- No build step, no npm dependencies; works from `file://` and as a hosted artifact.
- No `alert`/`confirm`/`prompt`/`window.open` (blocked when hosted).
- Old saves (`gaffer-save-v2`) must load; new fields added lazily in `E.ensure`.
- Match view ≥ 50 fps on iPhone 13 emulation; tap feedback < 100 ms; view transitions 200–250 ms.
- All motion disabled under `prefers-reduced-motion: reduce`.
- No real names, crests, logos, or copied FM art. Faces are generic and procedural.
- Realism targets: goals/match 2.6–3.1, home win 40–50%, cards 3–5/match, injuries ~0.9/match.

## Review Focus
1. Old save loaded after upgrade → players without `traits`/`look` get them, no crash. (Task 2 test)
2. Phone-size screen during live match → canvas fits width, controls reachable, no horizontal scroll. (Task 5 Playwright)
3. Red card / sub mid-match → canvas removes/adds the right player without leftover sprites. (Task 5 test)
4. Reduced-motion user → no slide/count-up animations, match still playable. (Task 4 Playwright)
5. Same player, same situation twice → same personality-driven tone (not random contradictions). (Task 3 test)

---

### Task 1: Test harness + realism calibration

**Files:**
- Create: `tests/engine.test.js`
- Modify: `js/engine.js` (card and injury rates in `stepMatch`)

**Interfaces:**
- Produces: `tests/helpers.js` → `simSeasons(n, leagueId) -> {matches, goals, homeWins, cards, injuries}`

- [ ] Write `tests/engine.test.js` with `node:test`: sim 2 seasons; assert goals/match in [2.6, 3.1], home win % in [40, 50], cards/match in [3, 5], injuries/match in [0.6, 1.2], no `NaN` in any player attribute.
- [ ] Run `node --test tests/` → expect FAIL on cards and injuries (currently too low).
- [ ] Raise yellow-card chance to give ~4/match; injury chance to ~0.9/match; keep goals in range.
- [ ] Run `node --test tests/` → PASS.
- [ ] Commit `test: realism benchmarks; calibrate cards and injuries`.

### Task 2: People — traits, looks, faces, kits, crests

**Files:**
- Create: `js/people.js`, `tests/people.test.js`
- Modify: `index.html` (script tag after `world.js`), `js/world.js` (`ensure` calls `E.ensurePeople(state)`)

**Interfaces:**
- Produces:
  - `E.ensurePeople(state)` — adds `p.traits = {ambition, loyalty, temper, pro, pressure}` (1–20) and `p.look = {skin, hair, hairCol, beard, brow}` to every player lacking them; adds `club.kit = {home:{pattern, c1, c2}, away:{...}, third:{...}}` and `club.crest = {shape, pattern}`. Seeded by id so it is stable.
  - `E.personality(p) -> string` (e.g. "Model professional", "Volatile", "Ambitious").
  - `E.mood(p) -> 'happy'|'neutral'|'worried'|'angry'` from morale (≥75, ≥55, ≥40, else).
  - `E.faceSVG(p, mood?) -> string` SVG 0 0 100 100.
  - `E.kitSVG(kit) -> string` patterns: `plain|stripes|hoops|sash|halves|pinstripe`.
  - `E.crestSVG(club) -> string` shapes: `shield|round|classic`.
  - `E.clash(kitA, kitB) -> boolean` (colour distance < threshold).

- [ ] Test: `ensurePeople` on an old v2 save (strip `traits`/`look`) adds them to every player; running twice changes nothing.
- [ ] Test: `faceSVG(p)` returns a string starting `<svg` and contains the skin colour; two different ids give different SVG.
- [ ] Test: `mood` thresholds exactly as above; `kitSVG` for each pattern returns valid `<svg`; `clash` true for same colours.
- [ ] Run → FAIL. Implement. Run → PASS.
- [ ] Commit `feat: personalities, faces, kits and crests`.

### Task 3: Conversations that react like people

**Files:**
- Create: `js/talk.js`, `tests/talk.test.js`
- Modify: `js/world.js` (`respond`, `pressConference`, `applyPress` use talk lines; journalists named)

**Interfaces:**
- Consumes: `E.personality`, `E.mood`, traits from Task 2.
- Produces:
  - `E.talk(p, situation, choice, ctx) -> {line, body, delta}` situations: `unhappy, contract, rumour, discipline, praise, criticise, teamtalk`.
  - `E.journalist(state) -> {name, outlet}` (6 made-up outlets, stable per season).
  - `E.assistant(state, when, ctx) -> string` when: `prematch|halftime|injury|fulltime`.
  - `E.leaders(state, club) -> [pid]` (top 3 by pro+age+apps); unhappy leader lowers friends' morale by 3 per round.
  - Messages from `respond()` gain `convo: [{who:'you'|'him', text}]` and `face: mood`.

- [ ] Test: same player + situation + choice twice → same `delta` sign and same tone bucket.
- [ ] Test: high-temper vs low-temper player, `criticise` → hot-head `delta` < calm `delta`.
- [ ] Test: line bank has ≥ 120 distinct lines; no line contains `undefined`.
- [ ] Run → FAIL. Implement. Run → PASS.
- [ ] Commit `feat: personality-driven conversations, journalists, assistant`.

### Task 4: App motion, speed and flow

**Files:**
- Modify: `css/style.css`, `js/ui.js`

**Interfaces:**
- Produces in `ui.js`: `transition(fn)` (wrap view swaps), `countUp(el, to)`, `processing(steps, done)` (FM-style bar ticking dates), `undoToast(text, undoFn)`.

- [ ] Playwright test `tests/ui.e2e.js`: click nav → content swaps < 300 ms; Continue shows `.processing` then press modal; setting XI shows Undo toast and Undo restores; with `reducedMotion: 'reduce'` no element has a running CSS animation.
- [ ] Run → FAIL. Implement: pressed states, 220 ms slide/fade views, count-up on bank and stats, processing overlay (≈1.2 s, skippable on tap), replace transfer-list/shortlist/selection confirms with undo toasts, SVG icons instead of emoji in nav.
- [ ] Run → PASS. Commit `feat: smooth app motion, processing flow, undo`.

### Task 5: 2D match engine view (canvas)

**Files:**
- Create: `js/match2d.js`, `tests/match2d.test.js`
- Modify: `js/engine.js` (add `setShout(m, si, shout)`; shouts: `press|wide|direct|calm`, small rating modifiers), `js/ui.js` (live match uses canvas)

**Interfaces:**
- Consumes: `stepMatch` events, `m.sides[].xi/formation/mentality`, `E.kitSVG` colours.
- Produces:
  - `M2D.shape(formation, side, ballX, mentality) -> [{pos, x, y}]` pure, x/y in 0–100.
  - `M2D.create(canvas, state, m, opts) -> view` with `view.onMinute(events)`, `view.setMode('key'|'extended'|'full')`, `view.replay()`, `view.destroy()`.
  - Sim 10 ticks/s, render via `requestAnimationFrame` with interpolation; ball has height (arc + shadow) for crosses/shots.

- [ ] Test: `shape` returns 11 spots per side inside 0–100; attacking mentality line higher than defensive; side 1 mirrored.
- [ ] Test: after a red card event the view's sprite count for that side is 10; after a sub the new id is present and old id absent.
- [ ] Playwright: live match on iPhone 13 emulation for 3 s → ≥ 120 frames drawn, no page errors, `scrollWidth` == viewport width.
- [ ] Run → FAIL. Implement: pitch stripes, lines, nets, crowd band, floodlights, shirt-coloured players with numbers and shadows, passes/crosses/shots/saves/throw-ins/corners animated from events, highlight modes (key = only chances), 6 s goal replay, shouts buttons, weather (rain overlay, night floodlight glow; random per match).
- [ ] Run → PASS. Commit `feat: 2D canvas match engine with highlights and replay`.

### Task 6: Wire people and graphics into every screen

**Files:**
- Modify: `js/ui.js`, `css/style.css`

- [ ] Playwright: player profile shows `<svg` face and personality label; inbox talk renders as chat bubbles with face; tactics pitch shows kit shirts; club crests are SVG (no `.crest` text badges remain); press modal shows journalist name; club screen shows stadium card (name, capacity).
- [ ] Run → FAIL. Implement. Run → PASS.
- [ ] Run full `node --test tests/` and `node tests/ui.e2e.js` → all PASS.
- [ ] Commit `feat: faces, kits, crests and chat talks across the app`; push; republish artifact `ceffedd3-4360-4bb5-b293-664a44c7b4dd` with `publish_files` (all files).


_Deferred (spec 7.6): optional real-names import file — not in this round._
