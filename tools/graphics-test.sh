#!/usr/bin/env bash
# Run with SDL2, OpenGL ES 3 and optionally Blender on Linux.
set -euo pipefail
cd "$(dirname "$0")/.."
bash tools/deps.sh
python3 tools/atlas.py
"${CXX:-c++}" -std=c++17 -pthread -Wall -Wextra -O2 -Ibuild/glm-1.0.1 -Ibuild -Isrc \
    $(sdl2-config --cflags) tests/render.cpp src/{renderer,studio,sculpt}.cpp \
    $(sdl2-config --libs) -lz -lGLESv2 -o build/render-tests
out=$(mktemp -d build/render-XXXXXX)
echo "Resultados en $out"
SDL_VIDEODRIVER=${SDL_VIDEODRIVER:-offscreen} build/render-tests "$out"
python3 - "$out" <<'PY'
from pathlib import Path
import sys
from PIL import Image

directory = Path(sys.argv[1])
raw = (directory / "confirm.rgba").read_bytes()
image = Image.frombytes("RGBA", (1600, 1000), raw).transpose(Image.Transpose.FLIP_TOP_BOTTOM)
image.convert("RGB").save(directory / "confirm.png")
PY
if command -v blender >/dev/null; then
    blender --factory-startup --background --python-exit-code 1 --python tests/blender.py \
        -- "$out/pieza-1.obj"
else
    echo "Blender no disponible. Se omite la importación del OBJ."
fi
