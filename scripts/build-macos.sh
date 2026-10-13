#!/bin/sh
# Build a universal (Apple Silicon + Intel) GEM 60 CHORUS on a Mac and install it for the current user.
# Needs: Xcode command-line tools (xcode-select --install) and CMake (brew install cmake).
set -e
cd "$(dirname "$0")/.."
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
A="build/GEM60Chorus_artefacts/Release"

# Ad-hoc sign (no developer account needed). Apple Silicon will not load unsigned code.
for b in "$A/VST3/GEM 60 CHORUS.vst3" "$A/AU/GEM 60 CHORUS.component" "$A/Standalone/GEM 60 CHORUS.app"; do
  codesign --force --deep --sign - "$b"
done

mkdir -p "$HOME/Library/Audio/Plug-Ins/VST3" "$HOME/Library/Audio/Plug-Ins/Components"
rm -rf "$HOME/Library/Audio/Plug-Ins/VST3/GEM 60 CHORUS.vst3" "$HOME/Library/Audio/Plug-Ins/Components/GEM 60 CHORUS.component"
cp -R "$A/VST3/GEM 60 CHORUS.vst3"        "$HOME/Library/Audio/Plug-Ins/VST3/"
cp -R "$A/AU/GEM 60 CHORUS.component"     "$HOME/Library/Audio/Plug-Ins/Components/"
# Files that came from a download/zip carry a quarantine flag; locally built ones don't, but this is harmless.
xattr -dr com.apple.quarantine "$HOME/Library/Audio/Plug-Ins/VST3/GEM 60 CHORUS.vst3" \
                               "$HOME/Library/Audio/Plug-Ins/Components/GEM 60 CHORUS.component" 2>/dev/null || true
echo "Installed. Rescan plug-ins in your DAW. Standalone app: $A/Standalone/GEM 60 CHORUS.app"
