#!/bin/sh
# EXPERIMENTAL: JUCE has no official BSD support. Package names may differ per BSD.
set -e
case "$(uname -s)" in
  FreeBSD|GhostBSD|DragonFly)
    sudo pkg install -y cmake git pkgconf ninja alsa-lib freetype2 fontconfig \
      libX11 libXext libXrandr libXinerama libXcursor libXcomposite mesa-libs ;;
  OpenBSD)
    doas pkg_add cmake git ninja freetype fontconfig ;;   # X11 libs ship with base
  NetBSD)
    sudo pkgin -y install cmake git ninja pkgconf freetype2 fontconfig ;;
  *) echo "Unknown system: $(uname -s)"; exit 1 ;;
esac
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
echo "Look in build/GEM60Chorus_artefacts/Release/VST3/"
