# Slab Screw

**Slab Screw** is a standalone DJ Screw / Chopped & Screwed performance processor from **Slab Audio**. It ships as an Audio Unit (AU), VST3, and Standalone app, built with JUCE 8.0.15 and CMake (C++20).

Drop it on a Logic Pro stereo track to slow, chop, screw, brake, and throw a record in real time — either from the live track or from files loaded onto two virtual decks.

## Features

- **Two interactive turntables** (Deck A left, Deck B right) with spinning vinyl, strobe rim, tonearm, and platter drag for scratch / backspin.
- **Live Track Mode** (default): the incoming Logic stereo signal feeds Deck A, while Deck B plays a tempo-synced stagger (`1/4`, `1/2`, `1`, or `2` beats behind) so you can chop with the crossfader immediately.
- **File Deck Mode**: drag-and-drop `WAV`, `AIFF`, `MP3`, or `FLAC`, or click **LOAD**. Transport includes Play/Pause, Cue, Stop (brake), Start (spin-up), and Reverse.
- **Screw pitch fader** from `-30%` to `+12%`, with a **SCREW** detent at the classic Houston `-18%`, plus a **WARMTH** knob for tape/vinyl saturation and low-end weight.
- **Auto BPM** and **Auto Key** (with Camelot codes). Displays update as pitch moves.
- **SYNC** matches the other deck; **HOST** locks to Logic’s session tempo, with a **HALF** option.
- **DJ Screw Mixer**: per-deck gain, 3-band EQ, bipolar DJ filter, volume faders, LED meters, sharp/smooth crossfader, and momentary **CHOP A / CHOP B**.
- **Stop & Start** brakes with adjustable brake time (`80 ms`–`2500 ms`), reverse/backspin, and tempo-synced chop pads (`1/8`, `1/4`, `1/2`, `1 BAR`).
- **FX Bay**: Houston hall reverb, tempo-synced throw delay, and a Remix-style XY pad (`FILTER + REVERB`, `FILTER + DELAY`, `REVERB + DELAY`, `SCREW + FILTER`) with Hold.
- Factory presets: *Init*, *June 27th Screw*, *Double Cup Chop*, *Slowed & Throwed*, *Tape Brake Throw*, *Houston Hall*.
- UI scale `60%` / `75%` / `85%` / `100%` (75% default), aspect-locked drag resize, and last-size persistence.

## Install in Logic Pro (macOS)

1. Build the AU (see below) or download the `Slab-Screw-AU` artifact from CI.
2. Copy `Slab Screw.component` to:
   - `~/Library/Audio/Plug-Ins/Components/` (user), or
   - `/Library/Audio/Plug-Ins/Components/` (all users).
3. Ad-hoc sign if macOS quarantines the build:
   ```bash
   codesign --force --deep --sign - "$HOME/Library/Audio/Plug-Ins/Components/Slab Screw.component"
   ```
4. Validate:
   ```bash
   auval -v aufx Slb2 SlbA
   ```
5. Restart Logic Pro. Insert **Slab Screw** as an audio effect on a stereo track (Audio FX → Slab Audio → Slab Screw).

AU codes: Type `aufx`, Subtype `Slb2`, Manufacturer `SlbA`.  
Bundle ID: `com.slabaudio.slabscrew`.

VST3 builds install as `Slab Screw.vst3` under `~/Library/Audio/Plug-Ins/VST3/`.

## Build

Requirements: CMake 3.22+, a C++20 compiler, and (on Linux) ALSA, FreeType, X11, and related JUCE dependencies.

JUCE 8.0.15 is fetched automatically. Inter 4.1 fonts live in `Resources/Fonts/`; if they are missing, CMake downloads Inter 4.1 and copies Regular, Medium, and SemiBold into place.

### Linux

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
./build/SlabScrewTests_artefacts/Release/SlabScrewTests
```

Linux produces VST3, Standalone, unit tests, and the headless UI renderer.

### macOS (universal)

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0
cmake --build build --parallel
./build/SlabScrewTests_artefacts/Release/SlabScrewTests
```

Configurable identity:

| CMake cache variable | Default |
| --- | --- |
| `SLAB_PRODUCT_NAME` | `Slab Screw` |
| `SLAB_COMPANY_NAME` | `Slab Audio` |
| `SLAB_BUNDLE_ID` | `com.slabaudio.slabscrew` |

### Render UI previews

```bash
./build/SlabScrewRenderUi_artefacts/Release/SlabScrewRenderUi
```

Writes `docs/slab-screw.png` plus 75% and 100% previews.

## Using it in a session

1. Leave **LIVE** on to screw the current Logic track. Deck B trails Deck A by the stagger menu so the crossfader can chop between the two.
2. Hit **SCREW** for the classic `-18%` Houston pitch, or ride the pitch fader.
3. Use **CHOP A / CHOP B** or the crossfader (**SHARP** for chops, **SMOOTH** for blends).
4. **STOP** brakes the platter; **START** spins it back up. Brake time sets how syrupy the power-down feels.
5. Switch a deck to **FILE**, drop a track, and use Cue / Play / waveform seek like a CDJ.
6. Open the XY pad for filter, reverb, delay, or screw throws. **HOLD** latches the last position.

## Project layout

```
CMakeLists.txt
Source/                 Processor, editor, parameters
Source/Dsp/             Decks, mixer, analyzer, FX
Source/Ui/              Look-and-feel and custom components
Tests/DspTests.cpp      DSP and analyzer unit tests
tools/RenderUi.cpp      Headless PNG renderer
Resources/Fonts/        Inter 4.1
.github/workflows/      macOS universal AU/VST3 CI
```

## License notes

Inter is bundled under the SIL Open Font License (`Resources/Fonts/Inter-LICENSE.txt`). JUCE is used under its respective license.
