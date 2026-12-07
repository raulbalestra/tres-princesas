#!/usr/bin/env bash
# Builds the Android debug APK and, if an emulator/phone is connected, installs and opens it.
# Needs Android Studio (SDK + NDK 27.1 + CMake 3.22.1) and JDK 17. Usage: scripts/build-android.sh [noinstall]
set -euo pipefail
source "$(dirname "$0")/common.sh"
cd "$ROOT"
"$PY" tools/build_levels.py >/dev/null
export JAVA_HOME="${JAVA_HOME:-/opt/homebrew/opt/openjdk@17}"
export ANDROID_HOME="${ANDROID_HOME:-$HOME/Library/Android/sdk}"
(cd platform/android && ./gradlew assembleDebug --console=plain -q)
APK="$ROOT/platform/android/app/build/outputs/apk/debug/app-debug.apk"
ls -la "$APK" | awk '{print "[android] " $NF ": " $5 " bytes"}'
ADB="$ANDROID_HOME/platform-tools/adb"
if [[ "${1:-}" != noinstall ]] && "$ADB" get-state >/dev/null 2>&1; then
  "$ADB" install -r "$APK"
  "$ADB" shell am start -n br.tresprincesas.jogo/org.libsdl.app.SDLActivity
fi
