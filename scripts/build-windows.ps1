# VST3 for Windows x64. Needs Visual Studio 2022 or later (Desktop development with C++), CMake and Git.
# -Install copies the plugin to the shared VST3 folder (run as administrator).
param([switch]$Install)
$ErrorActionPreference = "Stop"
Set-Location (Join-Path $PSScriptRoot "..")
function Run { & $args[0] $args[1..($args.Length - 1)]; if ($LASTEXITCODE -ne 0) { throw "$($args[0]) failed" } }
Run cmake -S . -B build -A x64
Run cmake --build build --config Release --parallel
Run ctest --test-dir build -C Release --output-on-failure
if (Test-Path dist) { Remove-Item dist -Recurse -Force }
New-Item dist -ItemType Directory | Out-Null
Copy-Item build/QuadraphaseVST3_artefacts/Release/VST3/Quadraphase.vst3 dist -Recurse
if ($Install) { Copy-Item dist/Quadraphase.vst3 "$env:CommonProgramFiles/VST3" -Recurse -Force }
