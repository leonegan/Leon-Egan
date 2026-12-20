# KeyDrop

**Drop a sample in. See its key. Slide to a new key. Drag it back into FL Studio.**

Works with kicks, 808s, bass, vocals, chords and loops.
VST3 + AU for **Mac** (Apple Silicon and Intel, macOS 11+).

---

## 1. Download

1. Open the repo on GitHub → **Actions** tab.
2. Click the latest green **Build KeyDrop** run.
3. Scroll down to **Artifacts** → download **KeyDrop-macOS**.
4. Double-click the zip until you see `KeyDrop.vst3`.

## 2. Install

1. In Finder, press **Cmd + Shift + G**.
2. Paste: `~/Library/Audio/Plug-Ins/VST3/` → press **Enter**.
3. Drag **KeyDrop.vst3** into that folder.
4. Open **Terminal** and paste this line, then press **Enter**:

   ```
   xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/KeyDrop.vst3
   ```

   This removes the "unidentified developer" block. You only do it once.

## 3. Open in FL Studio

1. **Options → Manage plugins → Find installed plugins**.
2. Tick the ★ next to **KeyDrop**.
3. Add it to the **Channel Rack** (it's an instrument).

## 4. Use it

1. **Drag a sample** from FL's browser (or Finder) onto the KeyDrop window.
2. Read the result: note / chord / key, plus **% sure**.
   - Wrong type? Click **Kick / Bass / Note / Chord / Loop** to re-check.
3. **Slide the Key fader.** The label shows e.g. **F → C (+7)**.
   - **"or −5"** = same key, one octave the other way.
4. Optional:
   - **Fix tuning** — snaps an out-of-tune sample exactly onto the note.
   - **Keep vocal tone** — stops the "chipmunk" sound on vocals.
5. Press **▶ Preview** to listen (or play any MIDI key).
6. **Drag sample out** onto a channel or the playlist.
   - Or press **Save + show file**. Files go to `~/Music/KeyDrop/`.

## How accurate is it?

| Sample | Accuracy |
|---|---|
| Bass / 808 notes | Very high |
| Vocal one-shots | Very high |
| Simple chords (major, minor, 7ths) | High |
| Melodies / vocal phrases | Good. May show 2 keys, e.g. "C major / A minor" |
| Kicks | Good when the kick has a tone. Noisy kicks show low % |
| Full loops with drums | Lower |

Low **% sure** = don't fully trust it. Check by ear.

## Limits (version 1)

- One sample at a time. Max **60 seconds**.
- Not a sampler (no MIDI playing of the new key, except preview).
- Mac only.
- Not notarised by Apple (needs a €99/year Apple Developer account). That's why step 2.4 is needed.

---

## For developers

- `core/` — detection + pitch shift (plain C++17, no JUCE).
- `plugin/` — JUCE 8 plugin.
- `tests/` — unit tests (`cmake -S . -B build && cmake --build build && ctest --test-dir build`).
- `tools/e2e.cpp` — headless end-to-end check through the real plugin (`-DKEYDROP_BUILD_PLUGIN=ON -DKEYDROP_BUILD_E2E=ON`).
- Pitch shifting: [Signalsmith Stretch](https://github.com/Signalsmith-Audio/signalsmith-stretch) (MIT).
- JUCE 8 licence: free under JUCE's Starter licence revenue limit, or AGPLv3.
