# KeyDrop — sample key detector + key fader (VST3, macOS, FL Studio)

Status: draft for approval · 2026-12-20

## 1. Intent

A producer working in **FL Studio on Mac** wants to drop any sample (kick,
808/bass, vocal, chord, loop) into a plugin and instantly see **what note or
key it is in**. Then they want to **slide a fader to move it into another key**
(e.g. F → C) and **drag the new sample straight back into FL Studio**.

Why: stop guessing keys by ear, stop clashing samples, and re-key samples in
seconds without leaving FL.

## 2. Goals

1. Drag a sample from FL's browser (or Finder) onto the plugin window.
2. Auto-detect the **sample type**: kick, bass/808, single note (vocal/lead),
   chord, melody/loop, or unpitched.
3. Show the result for that type:
   - kick / bass / single note → **note name + octave, Hz, cents off**
   - chord → **chord name** (e.g. "A min7") + key
   - melody / loop → **key** (e.g. "C major"), with the relative key when
     both fit ("C major / A minor")
4. Every result has a **confidence score** (0–100 %).
5. A **key fader**: −12 … +12 semitones. The label updates live: "F → C".
6. **Pitch only** changes. Length and speed stay the same.
7. **Preview** button plays the re-keyed sample through the plugin output.
8. **Drag out** handle: drag the re-keyed sample onto an FL channel or the
   playlist. File name includes the new key, e.g. `VocalChop_C.wav`.

## 3. Non-goals (v1)

- Playing the sample from MIDI keys (not a sampler).
- Batch processing many samples at once.
- Windows build.
- Real-time processing of audio already on a mixer track.
- Tempo / BPM detection.

## 4. Anti-goals (failure even if it "works")

- **Confidently wrong** answers. Low certainty must show as low confidence.
- Re-keyed sample changes length or has obvious artefacts on bass/vocals.
- Install needs more than copying one file (plus the one-time macOS
  "allow" step, see §9).
- Plugin crashes or freezes FL Studio (analysis must run off the audio thread).

## 5. Constraints

- **Host:** FL Studio for Mac (20.9+ / 21 / 2024+).
- **Format:** VST3. (AU built too, as it costs nothing extra with JUCE.)
- **Mac:** macOS 11+, **universal binary** (Apple Silicon + Intel).
- **Framework:** JUCE 8 (chosen by the user).
- **Build:** this cloud machine is Linux, so the Mac plugin is built by
  **GitHub Actions on a macOS runner**. The user downloads the `.vst3`.
- **Licences:** JUCE 8 Starter/AGPL (free under its revenue limit);
  Signalsmith Stretch (MIT). No GPL libraries in the shipped plugin.

## 6. Approaches considered

| Option | Trade-off | Decision |
|---|---|---|
| **JUCE (C++)** | Industry standard, strong drag-and-drop + audio file loading, stable in FL | ✅ **Picked by user** |
| iPlug2 (C++) | Similar features, smaller community, fewer examples | Rejected |
| Rust nih-plug | Modern, but weak file drag-and-drop (the core feature) | Rejected |

Getting the re-keyed sound into FL:

| Option | Decision |
|---|---|
| **Drag the new sample out** onto a channel/playlist | ✅ **Picked by user** |
| Play it as a MIDI instrument | Rejected for v1 |

Pitch shifting (my call): **Signalsmith Stretch** (MIT, good quality, keeps
length, has formant control). Rubber Band rejected (GPL or paid licence).

## 7. Design

### 7.1 What the user sees

```
┌──────────────────────────────────────────────┐
│  KeyDrop                                     │
│  ┌────────────────────────────────────────┐  │
│  │     Drop a sample here  (or click)     │  │
│  │   ~~~~~~~~~ waveform ~~~~~~~~~         │  │
│  └────────────────────────────────────────┘  │
│  Type:  [Kick] [Bass] [Note] [Chord] [Loop]  │ ← auto-picked, click to override
│                                              │
│        F  minor          94 % sure           │
│        (alt: Ab major)                       │
│                                              │
│  Key:  F ───────────●─────────── → C (+7)    │
│        −12                    +12            │
│  [ -5 / +7 ]  [ Fix tuning (+18¢) ]          │
│                                              │
│  [ ▶ Preview ]        [ ⠿ Drag sample out ]  │
└──────────────────────────────────────────────┘
```

### 7.2 Flow

1. Drop file → load (WAV, AIFF, MP3, FLAC; up to 60 s, mono-mixed for analysis).
2. Analysis runs on a **background thread**; spinner shown; UI never blocks.
3. Classifier picks the type; detector for that type runs; result shown.
4. User can **override the type** with the buttons; detection re-runs.
5. Fader moves → label updates instantly; the shifted audio renders in the
   background (offline, whole sample) when the fader stops.
6. Preview plays the latest render. Drag-out writes a 24-bit WAV at the
   original sample rate to `~/Music/KeyDrop/` and starts an external file drag.

### 7.3 Detection (per type)

- **Classifier** (heuristic, my call): duration, attack/decay envelope,
  spectral centroid, low-frequency energy ratio, number of strong chroma
  peaks, voiced-frame ratio from pYIN.
- **Bass / single note / vocal note:** pYIN pitch tracking → median f0 over
  stable voiced frames → note + cents. Octave-error guard for 808s.
- **Kick:** skip the transient (~first 30–50 ms), estimate pitch of the tail
  (pYIN + low-frequency spectral peak). If no stable pitch, say
  "No clear pitch" with low confidence.
- **Chord:** harmonic-weighted chroma (CQT based) → match against templates
  (major, minor, 7, maj7, min7, dim, aug, sus2, sus4, add9) → chord name +
  bass note.
- **Melody / loop:** chroma over time → key profile matching
  (Krumhansl / Temperley) → top key + relative/second key if close.
- **Confidence:** from detector agreement and margin between best and
  second-best match.

### 7.4 Key fader

- Integer semitones −12 … +12. Label: "F → C (+7)".
- Shortcut buttons show both ways to reach a key (e.g. "−5 / +7").
- **Fix tuning** button: optional cents correction so an off-tune sample lands
  exactly on pitch.
- **Formant preserve**: on by default for vocals, off for bass/kick.

## 8. Accuracy targets and testing

Targets, measured on the test set:

| Type | Target |
|---|---|
| Single notes (bass, 808, sustained vocal) | ≥ 95 % correct note, ±10 cents |
| Simple chords (triads, 7ths) | ≥ 85 % correct chord |
| Melody / loop key | ≥ 80 % correct key (relative key counted as "close") |
| Tonal kicks | ≥ 80 % correct note; non-tonal must show low confidence |

Testing:

1. **Synthetic test set** generated in code with known answers (sines, saws,
   808s with pitch drop, chord stacks, simple melodies, noisy kicks).
2. **User's own samples** (5–10) with the answer the user expects.
3. DSP core is plain C++ with unit tests that run on Linux and in CI.
4. Pitch-shift tests: output length equals input length; detected note after
   shift equals expected note.

## 9. Delivery

- GitHub Actions (macOS runner) builds a universal VST3 + AU on every push,
  uploads a zip as a build artifact.
- User copies `KeyDrop.vst3` to `~/Library/Audio/Plug-Ins/VST3/`, rescans in FL.
- The plugin is **not notarised** (needs a paid Apple Developer account,
  €99/year). First load needs a one-time "allow" step (Terminal command or
  System Settings). Step-by-step instructions ship in the README.

## 10. Left to the builder

- Exact classifier thresholds (tuned against the test set).
- Window sizes, hop sizes, chroma resolution.
- Visual styling (dark theme matching FL is the default).
- Plugin category: **instrument/generator** so it sits in FL's Channel Rack
  and can output preview audio without an input (my call).

## 11. Risks

- **Drag-out into FL:** FL accepts file drags from plugin windows (other
  plugins do this), but it must be checked on the user's FL version. Fallback:
  "Save" button + "Show in Finder".
- **Kicks** with no pitch: handled by low confidence, not a guess.
- **Unsigned plugin** warning on macOS: documented.
