@echo off
setlocal
cd /d "%~dp0"
call "%ProgramFiles%\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" || exit /b 1
set "TOOLS=%ProgramFiles%\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake"
set "PATH=%TOOLS%\CMake\bin;%TOOLS%\Ninja;%ProgramFiles%\LLVM\bin;%PATH%"
set "VCPKG_EXE=%~dp0..\.tools\vcpkg2\vcpkg.exe"
if not exist "%VCPKG_EXE%" set "VCPKG_EXE=%VCPKG_ROOT%\vcpkg.exe"
if not exist "%VCPKG_EXE%" (
  echo Set VCPKG_ROOT to a bootstrapped vcpkg checkout. See Expansion\README.md.
  exit /b 1
)
"%VCPKG_EXE%" install --triplet=x64-windows-static-md "--x-install-root=%CD%\build\deps" "--x-buildtrees-root=%CD%\build\trees" "--x-packages-root=%CD%\build\packages" "--downloads-root=%CD%\build\downloads" --disable-metrics || exit /b 1
cmake -S . -B build\phase1 -DCMAKE_C_COMPILER=clang-cl -G Ninja -DCMAKE_CXX_COMPILER=clang-cl -DCMAKE_BUILD_TYPE=Release || exit /b 1
cmake --build build\phase1 --parallel 4
