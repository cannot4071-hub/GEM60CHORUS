# GEM 60 Chorus

Gem 60 Chorus plugin! An original, from-scratch emulation of the classic 1980s Roland Juno-6/60/106 style
BBD chorus, built with JUCE. Written from published circuit documentation only.
Not affiliated with Roland.

## What it models
- Mono input -> two 256-stage BBD delay lines (one per output channel)
- Triangle LFO, left/right delays modulated in opposite directions
- Mode I (~0.51 Hz), Mode II (~0.86 Hz), I+II (~9.75 Hz, shallow, fast)
- Anti-alias / reconstruction filters that track the BBD clock (fclk = N / 2T)
- Input saturation, companding-style hiss, equal-level dry + wet (Mix = 50%)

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

## VST2
Steinberg discontinued the VST2 SDK and it can't be redistributed, so it isn't
bundled. If you hold a legitimate copy:

    cmake -B build -DBBD60_BUILD_VST2=ON -DBBD60_VST2_SDK_PATH=/path/to/vstsdk2.4

FL Studio loads VST3 natively, so you likely don't need VST2.

## Tuning knobs (ChorusDSP.h)
- `kModeI / kModeII / kModeBoth`: LFO rate and delay range
- filter cutoff in `updateFilters()` (`0.4f * fclk`, clamp 3-13 kHz)
- hiss range in `setParams()`
