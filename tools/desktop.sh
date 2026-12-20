#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
bash tools/deps.sh
python3 tools/atlas.py
case "$(uname -s)" in
  Darwin) gl=(-framework OpenGL) ;;
  Linux) gl=(-lGLESv2) ;;
  *) echo "Se necesita macOS o Linux"; exit 1 ;;
esac
"${CXX:-c++}" -std=c++17 -pthread -Wall -O3 -Ibuild/glm-1.0.1 -Ibuild -Isrc $(sdl2-config --cflags) \
  src/{desktop,renderer,studio,sculpt}.cpp $(sdl2-config --libs) -lz "${gl[@]}" -o build/VrSculpting
mkdir -p build/projects
exec build/VrSculpting "$@"
