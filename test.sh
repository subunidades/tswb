#!/usr/bin/env bash
set -euo pipefail
cmake -S . -B build -DTSWB_SANITIZE=ON
cmake --build build -j
ctest --test-dir build --output-on-failure
