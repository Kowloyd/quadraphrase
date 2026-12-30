#!/usr/bin/env bash
# Universal (Apple Silicon + Intel) VST3 and AU. Needs Xcode and CMake. Pass --install to copy the plugins.
set -euo pipefail
cd "$(dirname "$0")/.."
cmake -S . -B build -G Xcode "-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64"
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
rm -rf dist && mkdir dist
find build -path "*Release*" -name "Quadraphase.vst3" -maxdepth 6 -exec cp -R {} dist/ \;
find build -path "*Release*" -name "Quadraphase.component" -maxdepth 6 -exec cp -R {} dist/ \;
codesign --force --deep --sign "${CODESIGN_IDENTITY:--}" dist/Quadraphase.vst3 dist/Quadraphase.component
if [[ "${1:-}" == "--install" ]]; then
  mkdir -p ~/Library/Audio/Plug-Ins/{VST3,Components}
  cp -R dist/Quadraphase.vst3 ~/Library/Audio/Plug-Ins/VST3/
  cp -R dist/Quadraphase.component ~/Library/Audio/Plug-Ins/Components/
fi
