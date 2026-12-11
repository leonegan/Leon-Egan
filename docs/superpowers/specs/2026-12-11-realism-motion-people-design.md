# Gaffer — Realism, Motion & People (design)

Status: **draft, waiting for approval**

## 1. Why
- Leon wants Gaffer to **look and feel like FM27**: realistic, polished, alive.
- Three asks, in his words:
  - "good movements in game and on app"
  - "quick app responses, realistic character human response"
  - "detailed graphics / flow"
- Success = it feels like a real, finished management game, not a prototype.

## 2. Goals
1. **Match engine you can watch**: smooth 2D top-down match, 60 fps, real passes and runs.
2. **Fast, smooth app**: every tap answers in under 100 ms; screens move smoothly.
3. **People who feel human**: players, staff, journalists with personalities, faces, moods and varied replies.
4. **Detailed graphics**: kits, crests, faces, stadium — all drawn in code.
5. **FM-style flow**: Continue → processing → match day → press → match → post-match → back.

## 3. Non-goals (this round)
- No 3D match view.
- No real player/club names, crests, logos or FM data (legal — see research report).
- No online/multiplayer.

## 4. Anti-goals (would be a failure even if it "works")
- Slow or janky on a phone.
- Dots jumping around instead of football.
- Every player saying the same line.
- Copying FM27's actual art, layouts pixel-for-pixel, or branding.

## 5. Constraints
- Stays a plain HTML/CSS/JS web app. No build step. Works offline.
- Must run on phones (iPhone 13 class) at 60 fps in the match view.
- Existing saves (`gaffer-save-v2`) must still load (migrate, don't break).
- Respect "reduce motion" settings.
- Accessible: big text, high contrast, dyslexia-friendly copy.

## 6. Approaches considered
| Option | Trade-off | Pick |
|---|---|---|
| **A. 2D canvas engine + drawn graphics** | Closest to FM's 2D view, fast on phones, no legal risk | ✅ Recommended |
| B. 3D match view (Three.js) | Most TV-like, ~3× work, slow on older phones | Later, maybe |
| C. AI-generated photo images | Photo look, but static, heavy, can't animate | No |

## 7. Design

### 7.1 Match engine (2D, canvas)
- **Simulation at 10 ticks/sec**, drawn at 60 fps with smoothing between ticks.
- Each player has: position, velocity, role in shape, target spot.
- **Team shape** from formation; shifts with ball side, compacts when defending, pushes up when attacking (mentality changes line height and width).
- **Ball physics**: ground passes, lofted crosses (height + shadow), shots, keeper saves, deflections, out-of-play → throw-ins, corners, goal kicks.
- **Actions** chosen per possession from player attributes: pass / dribble / cross / shoot; defenders press and tackle.
- Match result still driven by the existing strength model (keeps results realistic: ~2.8 goals, ~45% home wins), the visual engine **plays out** each event.
- **Highlight modes** (like FM): Key, Extended, Full. Speed 1×/2×/4×.
- **Goal replay** (slow-mo of last 6 s).
- Visuals: mown stripes, line markings, nets, shadows, kit colours on players, shirt numbers, ball trail, stadium edge with crowd and floodlights, simple weather (rain, night).
- In-match changes kept: formation, mentality, subs, team talk; add **shouts** (e.g. "Press higher", "Get it wide").

### 7.2 App motion & responsiveness
- Every tap: visual response < 100 ms (pressed state, ripple).
- **Screen transitions**: 200–250 ms slide/fade between views.
- **Continue button**: FM-style processing bar showing days ticking ("Processing… Tue 10 Aug").
- Numbers **count up** (money, ratings), bars **grow** in.
- Skeleton loaders only if work takes > 300 ms.
- **Undo instead of "Are you sure?"** for reversible actions (picks, shortlist, transfer list).
- Toasts for routine feedback; modals only for real decisions.
- All motion off under `prefers-reduced-motion`.

### 7.3 People who feel human
- **Personality** per person (hidden traits): ambition, loyalty, temperament, professionalism, pressure handling. Shown as a plain label ("Model professional", "Volatile").
- **Faces**: procedural SVG portraits (skin tone, hair style/colour, beard, eyebrows) — unique per player, generic, not real people.
- **Mood expressions** on portraits: happy / neutral / worried / angry, from morale.
- **Conversations** (player talks, contract talks, press, team talks):
  - Chat-style screen with the person's face.
  - Replies built from **trait + situation + mood**, many lines per case, so the same player reacts the same way and different players react differently.
  - Body-language line ("He folds his arms.", "He nods slowly.").
  - Outcome shown as a mood change on the face.
- **Staff**: assistant manager gives advice in his own voice (pre-match, half-time, injuries).
- **Journalists**: named reporters from made-up outlets; follow-up questions react to your last answer.
- **Dressing room**: team leaders, happy/unhappy groups; unhappy players can affect friends.

### 7.4 Graphics
- **Kits**: SVG shirt with pattern (plain, stripes, hoops, sash, halves, pinstripes), home + away + third, colour-clash check.
- **Crests**: SVG shield/round/classic badge shapes with patterns and initials.
- **Stadium card** per club with name and capacity.
- Polished panels: subtle depth, consistent icons (drawn SVG, not emoji).

### 7.5 Flow (FM-style)
1. Home → **Continue**
2. Processing bar → news/inbox items pop in
3. **Match day**: press conference (optional) → team selection check → pre-match
4. **Match**: 2D view → half-time talk → full time
5. **Post-match**: ratings, stats, press reaction, board/fan mood change
6. Back to Home

### 7.6 Realism data (from research)
- Targets: goals ~2.6–3.1 per league, home wins ~45%, xG ~0.12 per shot, cards ~4–5 per match, injuries ~0.9 per match.
- Age curves: peak 25–28; keepers/centre-backs later.
- Real-names **import file** (user's own), optional — off by default.

## 8. What's left to the builder
- Exact animation curves and tick rate tuning.
- Line bank wording for conversations (aim 200+ lines).
- Save migration details.

## 9. Size
**A project** — built in phases:
1. App motion + flow + processing (fast win)
2. Faces, kits, crests
3. 2D match engine
4. Human conversations + personalities
