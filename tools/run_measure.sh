#!/bin/sh
# Measure the wet-path frequency response of every chorus mode (Linux/macOS, needs g++/clang++, python3 + numpy + scipy).
#   JUCE_DIR=/path/to/JUCE tools/run_measure.sh [tag]
# JUCE_DIR defaults to the copy CMake downloads: build/_deps/juce-src
set -e
cd "$(dirname "$0")"
JUCE_DIR="${JUCE_DIR:-../build/_deps/juce-src}"
TAG="${1:-current}"
CXX="${CXX:-c++}"
M="$JUCE_DIR/modules"
[ -d "$M/juce_core" ] || { echo "Set JUCE_DIR to a JUCE checkout (need $M/juce_core)"; exit 1; }
EXTRA=""; [ "$(uname -s)" = "Darwin" ] && EXTRA="-x objective-c++ -framework Foundation -framework CoreFoundation -framework IOKit -framework Accelerate"
# On macOS juce_core is an .mm unit; on Linux it is a .cpp unit.
if [ "$(uname -s)" = "Darwin" ]; then CORE="$M/juce_core/juce_core.mm"; AB="$M/juce_audio_basics/juce_audio_basics.mm"
else CORE="$M/juce_core/juce_core.cpp"; AB="$M/juce_audio_basics/juce_audio_basics.cpp"; fi
$CXX -std=c++17 -O2 -ffast-math -DNDEBUG -DJUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 -DJUCE_STANDALONE_APPLICATION=1 \
  -DJUCE_MODULE_AVAILABLE_juce_core=1 -DJUCE_MODULE_AVAILABLE_juce_audio_basics=1 -DJUCE_USE_CURL=0 -DJUCE_WEB_BROWSER=0 \
  -I"$M" -I../Source $EXTRA measure_wet.cpp "$CORE" "$AB" -lpthread -ldl -o measure_wet 2>/dev/null \
  || $CXX -std=c++17 -O2 -ffast-math -DNDEBUG -DJUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 -DJUCE_STANDALONE_APPLICATION=1 \
  -DJUCE_MODULE_AVAILABLE_juce_core=1 -DJUCE_MODULE_AVAILABLE_juce_audio_basics=1 -DJUCE_USE_CURL=0 -DJUCE_WEB_BROWSER=0 \
  -I"$M" -I../Source measure_wet.cpp "$CORE" "$AB" -lpthread -ldl -o measure_wet
for m in 0 1 2; do ./measure_wet $m "${TAG}_$m.raw"; done
python3 analyze.py "$TAG"
