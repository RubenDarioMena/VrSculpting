#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
bash tools/deps.sh
python3 tools/atlas.py
"${CXX:-c++}" -std=c++17 -Wall -Wextra -O2 -Ibuild/glm-1.0.1 -Ibuild -Isrc \
    tests/core.cpp tests/usability.cpp src/sculpt.cpp src/studio.cpp -o build/core-tests
build/core-tests
