param([Parameter(Mandatory=$true)][string]$QtAndDependenciesPrefix)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
cmake -S $root -B "$root/build-win" -DCMAKE_BUILD_TYPE=Release "-DCMAKE_PREFIX_PATH=$QtAndDependenciesPrefix"
if ($LASTEXITCODE) { throw 'CMake configure failed' }
cmake --build "$root/build-win" --config Release
if ($LASTEXITCODE) { throw 'Build failed' }
ctest --test-dir "$root/build-win" -C Release --output-on-failure
if ($LASTEXITCODE) { throw 'Tests failed' }
cmake --install "$root/build-win" --config Release --prefix "$root/dist-win"
if ($LASTEXITCODE) { throw 'Portable staging failed' }
Write-Output 'Run dist-win/bin/DSP.exe from a normal terminal. Verify on Windows before distributing.'
