@echo off
rem Builds and runs the pure C++ tests (Tests/Core) with CTest. Run from the git root.
rem cmake / ninja are not on PATH on this machine: load the Visual Studio environment first.
setlocal
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
set "CMAKE_BIN=C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin"
set "BUILD_DIR=.claude\temp\core-build"
"%CMAKE_BIN%\cmake.exe" -S Tests/Core -B "%BUILD_DIR%" -G Ninja >nul || exit /b 1
"%CMAKE_BIN%\cmake.exe" --build "%BUILD_DIR%" || exit /b 1
"%CMAKE_BIN%\ctest.exe" --test-dir "%BUILD_DIR%" --output-on-failure
