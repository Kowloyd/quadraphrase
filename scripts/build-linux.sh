#!/usr/bin/env bash
# VST3 for Linux x64. --deps installs the packages (Debian/Ubuntu), --install copies the plugin to ~/.vst3
set -euo pipefail
cd "$(dirname "$0")/.."
for a in "$@"; do if [[ $a == --deps ]]; then
  sudo apt-get update
  sudo apt-get install -y build-essential cmake ninja-build git pkg-config xvfb libasound2-dev libfreetype-dev libfontconfig1-dev \
    libx11-dev libxext-dev libxrandr-dev libxinerama-dev libxcursor-dev libxcomposite-dev libxrender-dev libxi-dev
fi; done
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
if command -v xvfb-run >/dev/null; then xvfb-run -a ctest --test-dir build --output-on-failure; else ctest --test-dir build --output-on-failure; fi
rm -rf dist && mkdir dist
cp -R build/QuadraphaseVST3_artefacts/Release/VST3/Quadraphase.vst3 dist/
for a in "$@"; do if [[ $a == --install ]]; then mkdir -p ~/.vst3 && cp -R dist/Quadraphase.vst3 ~/.vst3/; fi; done
