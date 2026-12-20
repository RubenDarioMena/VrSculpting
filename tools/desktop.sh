#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
bash tools/deps.sh
python3 tools/atlas.py
clang++ -std=c++17 -Wall -O3 -Ibuild/glm-1.0.1 -Ibuild -Isrc $(sdl2-config --cflags) \
  src/{desktop,renderer,studio,sculpt}.cpp $(sdl2-config --libs) -lz -framework OpenGL -o build/VrSculpting
mkdir -p build/projects
exec build/VrSculpting "$@"
