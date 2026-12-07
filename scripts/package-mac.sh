#!/usr/bin/env bash
# Builds a self-contained "Tres Princesas.app" (Apple Silicon + Intel, SDL2 static) and zips it to share.
# Output: dist/mac/Tres-Princesas-Mac.zip. Unsigned (ad-hoc): the first open needs right-click > Open.
set -euo pipefail
source "$(dirname "$0")/common.sh"
cd "$ROOT"
"$PY" tools/build_levels.py >/dev/null
"$PY" tools/make_android_icon.py >/dev/null
iconutil -c icns build/mac_icon.iconset -o build/TresPrincesas.icns
cmake -S platform/sdl -B build/sdl-mac-app -DCMAKE_BUILD_TYPE=Release -DTP_MAC_BUNDLE=ON \
      -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 >/dev/null
cmake --build build/sdl-mac-app -j4
APP="build/sdl-mac-app/Tres Princesas.app"
codesign --force --deep -s - "$APP"
mkdir -p dist/mac
rm -f dist/mac/Tres-Princesas-Mac.zip
ditto -c -k --keepParent "$APP" dist/mac/Tres-Princesas-Mac.zip
ls -la dist/mac/Tres-Princesas-Mac.zip | awk '{print "[mac] " $NF ": " $5 " bytes"}'
