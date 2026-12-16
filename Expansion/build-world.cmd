@echo off
setlocal
cd /d "%~dp0"
call "%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" || exit /b 1
set "TOOLS=%ProgramFiles%\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake"
set "PATH=%TOOLS%\CMake\bin;%TOOLS%\Ninja;%ProgramFiles%\LLVM\bin;%PATH%"
if /i "%~1"=="compile" goto compile
if /i "%~1"=="headless" goto compile
"..\.tools\vcpkg2\vcpkg.exe" install --x-manifest-root=.. --triplet=x64-windows-static-md "--x-install-root=%CD%\build\client-deps" "--x-buildtrees-root=%CD%\build\client-trees" "--x-packages-root=%CD%\build\client-packages" "--downloads-root=%CD%\build\downloads" --disable-metrics || exit /b 1
:compile
cmake -S . -B build\unified -G Ninja -DCMAKE_C_COMPILER=clang-cl -DCMAKE_CXX_COMPILER=clang-cl -DCMAKE_BUILD_TYPE=Release -DGENESIS_WORLD_CLIENT=ON "-DCMAKE_TOOLCHAIN_FILE=%CD%\..\.tools\vcpkg2\scripts\buildsystems\vcpkg.cmake" -DVCPKG_MANIFEST_MODE=OFF "-DVCPKG_INSTALLED_DIR=%CD%\build\client-deps" -DVCPKG_TARGET_TRIPLET=x64-windows-static-md || exit /b 1
cmake --build build\unified --parallel 4 || exit /b 1
if /i "%~1"=="headless" goto headless
cd build\unified\runtime
GenesisTests.exe || exit /b 1
WorldRulesTests.exe
exit /b %errorlevel%
:headless
cd build\unified || exit /b 1
rem Batch independent checks. CMake's seedgen resource lock serializes the two generator suites.
ctest --parallel 2 --output-on-failure --no-tests=error --output-junit headless\results.xml --output-log headless\results.log
exit /b %errorlevel%
