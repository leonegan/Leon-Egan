# DropCrowd — Design

A Mac audio plugin for FL Studio that lets a producer hear their track as if
they were standing **in a club crowd**, with a real-sounding audience that
**rises during the build-up** and **erupts on the drop**.

Original product. Its own name, look and sound. Not a copy of any existing plugin.

## 1. Intent (the why)

- The producer wants to **test if a drop "hits"** before playing it out.
- Hearing a crowd react in a club room gives a gut check that a dry mix can't.
- Success = they put it on the Master, press play, and it **feels like being
  in the crowd** — without touching anything.

## 2. Goals

1. **Mac**, loads in **FL Studio** (VST3 + AU, Intel + Apple Silicon).
2. **Real crowd recordings** (sourced by us, free licence), not synthesis.
3. **Auto-detect**: crowd energy follows the song's build-up, then a big
   reaction on the drop.
4. **Manual mode**: producer triggers BUILD / DROP themselves for testing.
5. **Club** venue only. **Crowd size 200–1,500** people.
6. **Audience POV**: listener is inside the crowd. People close around
   them, the track comes from club speakers in front.

## 3. Non-goals (v1)

- Other venues (arena, festival).
- Windows build.
- Apple notarisation / paid signing.
- Exact-sample-accurate drop prediction (we react *after* the drop, like a real crowd).

## 4. Anti-goals (fail even if it "works")

- **Audible loops / repetition** — the same scream twice in a row = fake.
- **Crowd firing at random moments** (false drops every few bars).
- **Crowd drowns the track** by default.
- **CPU hog** — must run fine on the Master of a full project (< 5% one core on M1).
- Clicks, pops, or level jumps when switching modes or presets.

## 5. Constraints

- Built in a Linux cloud box; the Mac binary is built by **GitHub Actions**
  (macOS runner). User downloads a zip.
- Unsigned (ad-hoc signed). User runs one `xattr` command once.
- Sample sources must allow redistribution inside a binary:
  **CC0, Public Domain, or CC-BY** (credited). No CC-BY-SA / NC.
- Network: Freesound is blocked; Wikimedia Commons is allowed (was
  rate-limiting). Fallback below.

## 6. Approaches considered

| Option | Trade-off | Picked? |
|---|---|---|
| **JUCE (C++) + GitHub Actions Mac build** | Industry standard, VST3+AU, universal binary, great UI tools. Unsigned. | **Yes — user chose this** |
| iPlug2 (C++) | Similar output, smaller community. | No |
| Rust / nih-plug | Modern, but weaker AU support and UI for FL on Mac. | No |

## 7. What the user sees

```
┌──────────────────────────────────────────────────────────┐
│  DROPCROWD                          [ AUTO | MANUAL ]     │
│                                                          │
│   ● IDLE   ● BUILDING   ● DROP!     energy ▓▓▓▓▓▓░░░░    │
│                                                          │
│   (CROWD)   (HYPE)   (SENSITIVITY)   (IN THE ROOM)        │
│   200–1500                                               │
│                                                          │
│   (CROWD VOL)   (TRACK VOL)    [ CLAPS ON BEAT ]          │
│                                                          │
│        [  HOLD: BUILD  ]        [   DROP!   ]             │
└──────────────────────────────────────────────────────────┘
```

Dark theme, big knobs, big readable labels.

### Controls (all automatable in FL)

| Control | Range | What it does |
|---|---|---|
| **Mode** | Auto / Manual | Auto listens to the track. Manual = buttons only. In Auto, the buttons still work as an override. |
| **Crowd size** | 200–1,500 | More people = more voices, denser layers, wider, more distant roar. |
| **Hype** | 0–100% | How wild they get. Low = cheers + claps. High = screams, whistles, chaos. |
| **Sensitivity** | 0–100% | How easily Auto mode calls a build/drop. |
| **In the room** | 0–100% | How much the track sounds like it's from club speakers (room reverb, distance, sub weight). 0 = dry track. |
| **Crowd volume** | −inf to +6 dB | Crowd level. Default sits under the track. |
| **Track volume** | −inf to +6 dB | Your song's level. |
| **Claps on beat** | on/off | During the build, crowd claps in time (uses FL's tempo). |
| **BUILD (hold)** | button | Manual: crowd rises while held. |
| **DROP!** | button | Manual: fire the drop reaction now. |

## 8. How it behaves

### Crowd states

1. **Idle** — low chatter, a few "woo"s. Level depends on crowd size.
2. **Building** — energy rises with the song: chatter → cheering swell →
   claps on beat → rising screams. Energy 0 → 1.
3. **Drop!** — instant roar: big cheer swell + burst of close screams,
   whistles, "let's go"-type shouts (non-verbal where possible). ~2–4 s peak.
4. **Riding** — stays loud and alive while the drop plays, slowly settles
   to a "dancing crowd" level with random whoops.
5. **Breakdown** — when the track gets quiet/thin again, crowd calms back
   to Idle over a few seconds.

### Auto-detect (builder's detail)

Runs on the incoming audio, real time, no extra latency.

- **Features** (every ~10 ms block):
  - Low band (< 120 Hz) energy — kick + sub.
  - High band (> 4 kHz) energy — risers, hats, noise sweeps.
  - Short-term loudness (~400 ms) vs long-term (~8 s).
- **Building** = high band and/or loudness rising steadily over 2+ bars
  while low band is reduced vs. its long-term level. Energy follows the slope.
- **Drop** = sudden low-band jump (big ratio vs. last ~1–2 s) after a
  build or after a bass-less stretch of ≥ ~2 bars.
- **Cooldown** — no new drop for ~8 bars after one (uses host tempo;
  falls back to 128 BPM).
- **Sensitivity** scales the thresholds.
- Expect the crowd to react ~50–200 ms after the drop. That's realistic.

### Audience POV (spatial)

- Crowd split into 3 distance layers:
  - **Close** (a few people next to you): dry, wide stereo, loud one-shots.
  - **Mid**: light room, panned spread.
  - **Far** (back of club): low-passed, heavy room reverb, diffuse.
- Bigger crowd size = more far/mid weight and density.
- Track path ("In the room"): short club reverb, slight top-end roll-off,
  small early reflections, slight sub lift — sounds like PA speakers in front.

### Anti-repetition

- Many one-shots per category. Random choice with **no repeats** of the
  last few picks.
- Random pitch (±1.5 semitones), level, pan, and start offset per voice.
- Crowd bed: long recordings, crossfaded at random points (no fixed loop).

## 9. Sound sources

- Sourced by us from **Wikimedia Commons** (CC0 / PD / CC-BY only).
- Categories needed: crowd bed/chatter, cheer swells, applause/claps,
  screams/whoops, whistles.
- Trimmed, normalised, mono or stereo, compressed (FLAC/OGG) and embedded
  in the plugin.
- `CREDITS.md` lists every file, author, licence, link.
- **Fallback** if we can't get enough good material:
  1. ask the user to allow `freesound.org` in the environment network
     settings, and/or
  2. a **"Load my own samples"** folder option (one subfolder per category).
- A small set of **synthesised** layers (claps, noise-based roar) may fill
  gaps, mixed low — never the main sound.

## 10. Build, install, test

- CMake + JUCE (fetched at build time).
- GitHub Actions on `macos-14`: universal (arm64 + x86_64), outputs
  `DropCrowd.vst3` + `DropCrowd.component`, ad-hoc signed, zipped as a
  downloadable artifact.
- **Install** (in README, step by step):
  1. Copy `.vst3` → `~/Library/Audio/Plug-Ins/VST3/`,
     `.component` → `~/Library/Audio/Plug-Ins/Components/`.
  2. Run once in Terminal: `xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/DropCrowd.vst3`
     (and the same for the `.component`).
  3. FL Studio → Options → Manage plugins → Find plugins.
  4. Add **DropCrowd** to the **Master** mixer track.
- **Tests:**
  - Unit tests (run on Linux + Mac CI) for the detector, using generated
    test songs: build (rising noise, no sub) → drop (kick + sub). Must
    detect build, detect drop once, no false drops in a steady section.
  - **pluginval** on Mac CI (strict level) — loads, no crashes, no
    allocations on the audio thread.
  - Render a demo WAV in CI (generated test song through the plugin) so the
    user can hear it without installing.

## 11. Calls made by the builder (user can change)

- Name **DropCrowd**.
- Effect plugin on the **Master**; stereo in/out.
- Crowd **is included when you export** the song (it's an effect). Bypass
  the plugin before final export.
- Default crowd volume sits ~10 dB under the track.
- Default mode: **Auto**.
- macOS 11+.

## 12. Left to the builder

- Exact detector thresholds (tuned with test songs).
- Exact reverb design and layer mix.
- Sample count per category (aim 8+ one-shots each).
- UI fine detail within the sketch above.
