@echo off
rem build.cmd [debug|release] [filtru teste | none]
setlocal
cd /d "%~dp0"
set P=%1
if "%P%"=="" set P=debug
for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -products * -latest -property installationPath`) do set VS=%%i
if not defined VS echo Lipsesc Build Tools & exit /b 1
if not defined VCINSTALLDIR call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
if not exist build\%P%\build.ninja cmake --preset %P% >build_cfg.log 2>&1 || (type build_cfg.log & exit /b 1)
cmake --build --preset %P% || exit /b 1
if "%2"=="none" exit /b 0
if not defined DL_LANG set DL_LANG=ro
build\%P%\tests.exe %2
