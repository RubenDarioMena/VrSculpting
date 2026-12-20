#!/usr/bin/env bash
# Called from the repository root. Cache downloaded source/binaries under build/.
set -euo pipefail
mkdir -p build
cd build
fetch(){
  if [ ! -f "$1" ]; then
    curl -fLsS --retry 3 "$2" -o "$1.part"
    mv "$1.part" "$1"
  fi
  printf '%s  %s\n' "$3" "$1" | shasum -a 256 -c -
}
fetch glm.tgz https://codeload.github.com/g-truc/glm/tar.gz/refs/tags/1.0.1 9f3174561fd26904b23f0db5e560971cbf9b3cbda0b280f04d5c379d03bf234c
if [ ! -d glm-1.0.1/glm ]; then tar -xzf glm.tgz glm-1.0.1/glm; fi
if [ "${1:-}" = android ]; then
  fetch xr.aar https://repo.maven.apache.org/maven2/org/khronos/openxr/openxr_loader_for_android/1.1.57/openxr_loader_for_android-1.1.57.aar 2ff2bc6f9b117a0230a66043a31fd03a37347e851ea2f778a3f60f8608f1db84
  unzip -oq xr.aar 'jni/arm64-v8a/*' 'prefab/modules/headers/include/*' -d xr
fi
