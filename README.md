# GEM 60 CHORUS

An original, MIT licensed, from-scratch emulation of the classic 1980s Roland Juno-6/60/106 style
BBD chorus, built with JUCE. Written from published circuit documentation only.
Not affiliated with Roland.

## What it models
- Mono input -> two 256-stage BBD delay lines (one per output channel)
- Triangle LFO, left/right delays modulated in opposite directions
- Mode I (~0.51 Hz), Mode II (~0.86 Hz), I+II (~9.75 Hz, shallow, fast)
- Anti-alias / reconstruction filters that track the BBD clock (fclk = N / 2T)
- Input saturation, companding-style hiss, equal-level dry + wet (Mix = 50%)
- Mode II wet-path treble roll-off (12 dB/oct @ 8 kHz, wet only; see "Wet-path voicing")

Honest caveat: this is a documented-behaviour model, not a component-level
circuit simulation, so it will be *close in character* rather than identical.
Tune constants in `Source/ChorusDSP.h` by ear.

## Build

### Windows (VS 2022 + CMake)
    cmake -B build -G "Visual Studio 17 2022" -A x64
    cmake --build build --config Release
VST3 lands in `build/GEM60Chorus_artefacts/Release/VST3/`. Copy the
`.vst3` folder to `C:\Program Files\Common Files\VST3`.

### Linux
    sudo apt install build-essential cmake git libasound2-dev libjack-jackd2-dev \
      libfreetype6-dev libx11-dev libxcomposite-dev libxcursor-dev libxext-dev \
      libxinerama-dev libxrandr-dev libxrender-dev libgl1-mesa-dev libfontconfig1-dev
    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --parallel
Copy the `.vst3` bundle to `~/.vst3/`.

### macOS (Apple Silicon + Intel, universal)
Needs Xcode command-line tools (`xcode-select --install`) and CMake (`brew install cmake`).

    scripts/build-macos.sh

builds a universal VST3 / AU / Standalone, ad-hoc signs them and installs the VST3 to
`~/Library/Audio/Plug-Ins/VST3/` and the AU to `~/Library/Audio/Plug-Ins/Components/`.
Minimum macOS is 10.15. Manual build:

    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --parallel

Notes
- Builds are **ad-hoc signed, not notarised** (that needs a paid Apple Developer ID). A bundle you
  *download* (e.g. from CI) is quarantined by Gatekeeper; clear it with
  `xattr -dr com.apple.quarantine "GEM 60 CHORUS.vst3"` (same for `.component` / `.app`).
- Rescan plug-ins in your DAW after installing. AU validation: `auval -v aufx Bbdc Opdp`.
- If the CI macOS job fails, download the **GEM-60-CHORUS-macOS-build-logs** artifact: it contains the
  full compiler output.

## VST2
Steinberg discontinued the VST2 SDK and it can't be redistributed, so it isn't
bundled. If you hold a legitimate copy:

    cmake -B build -DBBD60_BUILD_VST2=ON -DBBD60_VST2_SDK_PATH=/path/to/vstsdk2.4

FL Studio loads VST3 natively, so you likely don't need VST2.

## Wet-path voicing (mode II treble)
The BBD engine on its own leaves the wet signal fairly bright: roughly -3 dB @ 6 kHz and -7 dB @ 10 kHz,
the same in every mode. Published analyses of the Juno-60 chorus describe a 12 dB/oct low-pass ahead of the
BBD and a BBD effectively clocked near 70 kHz, i.e. a darker wet signal. Mode II therefore gets an extra
12 dB/oct low-pass (8 kHz corner) on the **wet signal only** - the dry signal is never filtered - and it
crossfades smoothly when you change mode. Modes I and I+II are unchanged.

Measured wet response (white noise, Mix = 100 % wet, dB):

| Hz    | 1k   | 3k   | 5k   | 6k   | 8k   | 10k   | 12k   |
|-------|------|------|------|------|------|-------|-------|
| before| -0.2 | -0.7 | -1.9 | -2.7 | -4.6 | -6.9  | -9.5  |
| II now| -0.2 | -0.8 | -2.4 | -3.7 | -7.5 | -12.9 | -19.5 |

Tune with `kTrebleCutHz` and `kTrebleCutAmount` (per mode, 0..1) in `Source/ChorusDSP.h`.
To compare against a reference (real hardware or another plug-in) use `tools/`:

    JUCE_DIR=/path/to/JUCE tools/run_measure.sh      # prints this plug-in's per-mode curves
    # record white noise through the reference, save as <tag>_<mode>.raw, then:
    python3 tools/analyze.py current reference

## Tuning knobs (ChorusDSP.h)
- `kTrebleCutHz / kTrebleCutAmount`: wet-path treble roll-off per mode
- `kModeI / kModeII / kModeBoth`: LFO rate and delay range
- filter cutoff in `updateFilters()` (`0.4f * fclk`, clamp 3-13 kHz)
- hiss range in `setParams()`
