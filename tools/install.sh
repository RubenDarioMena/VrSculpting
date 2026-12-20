#!/usr/bin/env bash
# Run only when you have the intended Quest connected and USB debugging authorized.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
apk=${1:-$root/build/VrSculpting.apk}
if [ ! -f "$apk" ]; then echo "Falta el APK. Ejecuta bash tools/android.sh o pasa la ruta del APK."; exit 1; fi
adb_bin=$(command -v adb || true)
if [ -z "$adb_bin" ]; then adb_bin="${ANDROID_HOME:-$HOME/Library/Android/sdk}/platform-tools/adb"; fi
"$adb_bin" devices -l
device=$("$adb_bin" shell getprop ro.product.device | tr -d '\r')
model=$("$adb_bin" shell getprop ro.product.model | tr -d '\r')
case "$device $model" in
  "hollywood "*|*"Quest 2"*) ;;
  *) echo "Se esperaba Quest 2. Dispositivo detectado: $device $model"; exit 2 ;;
esac
"$adb_bin" install -r "$apk"
"$adb_bin" shell am start -n com.rubendariomena.vrsculpting/android.app.NativeActivity
