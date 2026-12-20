#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
sdk=${ANDROID_HOME:-${ANDROID_SDK_ROOT:-$HOME/Library/Android/sdk}}
ndk=${ANDROID_NDK_HOME:-$sdk/ndk/28.2.13676358}
bt="$sdk/build-tools/35.0.0"
if [ -z "${JAVA_HOME:-}" ] && [ -d '/Applications/Android Studio.app' ]; then
  export JAVA_HOME='/Applications/Android Studio.app/Contents/jbr/Contents/Home'
fi
if [ -n "${JAVA_HOME:-}" ]; then export PATH="$JAVA_HOME/bin:$PATH"; fi
case "$(uname -s)" in
  Darwin) host=darwin-x86_64 ;;
  Linux) host=linux-x86_64 ;;
  *) echo "Use macOS or Linux"; exit 1 ;;
esac
bin="$ndk/toolchains/llvm/prebuilt/$host/bin"
glue="$ndk/sources/android/native_app_glue"
lib=build/apk/lib/arm64-v8a
mkdir -p "$lib"
bash tools/deps.sh android
python3 tools/atlas.py
cp build/xr/jni/arm64-v8a/libopenxr_loader.so "$lib/"
"$bin/aarch64-linux-android29-clang" -O2 -fPIC -c "$glue/android_native_app_glue.c" -o build/glue.o
"$bin/aarch64-linux-android29-clang++" -std=c++17 -Wall -O3 -fPIC -shared -static-libstdc++ \
  -I"$glue" -Ibuild/glm-1.0.1 -Ibuild/xr/prefab/modules/headers/include -Ibuild -Isrc \
  src/quest.cpp src/sculpt.cpp src/studio.cpp src/renderer.cpp build/glue.o \
  -L"$lib" -lopenxr_loader -landroid -llog -lz -lEGL -lGLESv3 -Wl,-z,defs,-z,max-page-size=16384 \
  -Wl,-soname,libvrsculpting.so -o build/libvrsculpting.so
"$bin/llvm-strip" --strip-unneeded build/libvrsculpting.so -o "$lib/libvrsculpting.so"
"$bt/aapt2" compile --dir android/res -o build/res.zip
"$bt/aapt2" link -o build/base.apk --manifest android/AndroidManifest.xml -I "$sdk/platforms/android-35/android.jar" -A licenses build/res.zip
(cd build/apk && zip -q ../base.apk lib/arm64-v8a/*.so)
"$bt/zipalign" -f -P 16 4 build/base.apk build/aligned.apk
key=${VRS_KEYSTORE:-$HOME/.android/debug.keystore}
if [ ! -f "$key" ] && [ -z "${VRS_KEYSTORE:-}" ]; then
  key=build/debug.keystore
  if [ ! -f "$key" ]; then
    keytool -genkeypair -keystore "$key" -alias androiddebugkey -storepass android -keypass android \
      -dname "CN=Android Debug,O=Android,C=US" -keyalg RSA -keysize 2048 -validity 10000
  fi
fi
if [ -z "${VRS_KEYSTORE:-}" ]; then export VRS_PASS=android; fi
"$bt/apksigner" sign --ks "$key" --ks-pass env:VRS_PASS --ks-key-alias "${VRS_ALIAS:-androiddebugkey}" \
  --out build/VrSculpting.apk build/aligned.apk
"$bt/apksigner" verify --verbose build/VrSculpting.apk
"$bt/zipalign" -c -P 16 4 build/VrSculpting.apk
shasum -a 256 build/VrSculpting.apk
