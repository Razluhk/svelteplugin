@echo off
rem Builds SvelteLexer.dll for x64 and x86 (Release) and runs the tests.
rem Needs Visual Studio 2022 with "Desktop development with C++".
rem Output: build\x64\Release\SvelteLexer.dll and build\Win32\Release\SvelteLexer.dll
setlocal
cd /d "%~dp0"

where cmake >nul 2>nul && goto build
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto nocmake
for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -property installationPath`) do set "VSDIR=%%i"
set "PATH=%VSDIR%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin;%PATH%"
where cmake >nul 2>nul || goto nocmake

:build
for %%A in (x64 Win32) do (
    cmake -S . -B build\%%A -G "Visual Studio 17 2022" -A %%A || exit /b 1
    cmake --build build\%%A --config Release || exit /b 1
    ctest --test-dir build\%%A -C Release --output-on-failure || exit /b 1
)
echo.
echo Done.
exit /b 0

:nocmake
echo CMake not found. Install Visual Studio 2022 with "Desktop development with C++".
exit /b 1
