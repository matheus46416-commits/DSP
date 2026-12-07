@echo off
setlocal
cd /d "%~dp0"
call :build > resultado-compilacao.txt 2>&1
set "RC=%ERRORLEVEL%"
type resultado-compilacao.txt
echo Exit code: %RC%
pause
exit /b %RC%
:build
set "SDK=%CD%\sdk"
set "PATH=%SDK%\mingw64\bin;%SDK%\qt\bin;%SDK%\cmake\bin;%SDK%\ninja;%SDK%\assimp\bin;%SDK%\python;%PATH%"
for %%F in ("mingw64\bin\g++.exe" "qt\bin\windeployqt.exe" "cmake\bin\cmake.exe" "ninja\ninja.exe") do (
 if not exist "%SDK%\%%~F" (
  echo Missing SDK component: %%~F
  exit /b 1
 )
)
set "QT_PLUGIN_PATH=%SDK%\qt\plugins"
cmake -S . -B build-win -G Ninja "-DCMAKE_MAKE_PROGRAM=%SDK%/ninja/ninja.exe" "-DCMAKE_CXX_COMPILER=%SDK%/mingw64/bin/g++.exe" "-DCMAKE_PREFIX_PATH=%SDK%/qt;%SDK%/assimp;%SDK%/glm" -DCMAKE_BUILD_TYPE=Release -DDSP_MANUAL_WINDOWS_DEPLOY=ON || exit /b 1
cmake --build build-win --parallel 2 || exit /b 1
ctest --test-dir build-win --output-on-failure || exit /b 1
cmake --install build-win --prefix "%CD%/staging/DSP-Windows-x64" || exit /b 1
windeployqt --release --compiler-runtime "staging\DSP-Windows-x64\bin\DSP.exe" || exit /b 1
if exist "%SDK%\assimp\bin\*.dll" copy /y "%SDK%\assimp\bin\*.dll" "staging\DSP-Windows-x64\bin\" || exit /b 1
cmake -E tar cf DSP-Windows-x64.zip --format=zip staging/DSP-Windows-x64 || exit /b 1
exit /b 0
