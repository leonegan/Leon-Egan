# DropCrowd

![DropCrowd](assets/cover.png)

A Mac plugin (VST3 + AU) for **FL Studio**. Put it on your **Master** and your
track plays through a **club sound system** with a **real crowd** around you:

- **Auto mode** – listens to your song. The crowd **rises with your build-up**
  and **goes off on the drop**.
- **Manual mode** – hold **BUILD**, hit **DROP!** to test any moment.
- **Crowd size** 200–1,500 people. **Hype** from polite to chaos.
- **Club System** – sub weight, PA punch, wall slaps and room, heard from the dancefloor.
- **Live club screen** – stick-figure crowd (no faces) dancing to your beat under club lights, lasers and strobes. Claps in the build, jumps on the drop.
- Real crowd recordings (CC0). See [CREDITS.md](CREDITS.md).

![Plugin screen](assets/screen.png)

## Install
Download `DropCrowd-Mac.zip`, unzip, then follow `HOW-TO-INSTALL.txt`
(or right-click `Install-DropCrowd.command` → Open).

## Build it yourself
```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build build --target DropCrowd_VST3 DropCrowd_AU
```
GitHub Actions builds the Mac zip on every push (`.github/workflows/build-mac.yml`).

## Test
- `DetectorTests Tests/data/test_song.wav` – drop/build detection tests.
- `DropCrowdRender in.wav out.wav [--mode manual --build 30 45 --drop 45]` – render any WAV through the plugin.
- `tools/make_test_song.py` – makes the test song.
