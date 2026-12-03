@echo off
rem MISST: builds the firmware for one kind of radio, and the cable update file when the stock file is there.
rem   build-misst.bat nrf     5RMINI NRF,  stock V0.27
rem   build-misst.bat nrfb    5RMINI NRFB, stock V0.04
rem Hold 8 while switching the radio on to see which kind it is. Never put one kind's file on the other.
rem It expects this layout (or set TOOLCHAIN / MSYS_BIN first):
rem   <folder>\Open-UV5R-Mini\        this repository
rem   <folder>\toolchain\pi32v2-llvm\pi32v2-llvm-23.1.6-2-windows-x64\bin   the compiler
rem   C:\msys64\usr\bin               MSYS2's make
rem The stock file goes in firmware\ (README, "Which radio"). For FM and Bluetooth, JieLi's libraries go in build\sdk\
rem once:  sh tools/sdk/fm_libs.sh <fw-AC63_BT_SDK clone>
rem Extra arguments go to make, e.g.  build-misst.bat nrfb ENABLE_CHIRP=0
setlocal
set "KIND="
set "REST="
for /f "tokens=1*" %%a in ("%*") do (
	set "KIND=%%a"
	set "REST=%%b"
)
if /i "%KIND%"=="nrf" goto nrf
if /i "%KIND%"=="nrfb" goto nrfb
echo Say which kind of radio:  build-misst.bat nrf   or   build-misst.bat nrfb
echo Hold 8 while switching the radio on: it shows 5RMINI NRF or 5RMINI NRFB.
exit /b 1

:nrf
set "IMAGE_TARGET=all"
set "UFW_TARGET=ufw"
set "IMAGE=firmware.bin"
set "UFW=open-uv5r-mini.ufw"
set "OUT=misst-nrf"
set "STOCK=stock-nrf-v0.27.ufw"
set "PATCH=uv5rmini-fw-to-stock-nrf-v0.27-hw1.7-1.1.0.patch.json"
goto build

:nrfb
set "IMAGE_TARGET=nrfb"
set "UFW_TARGET=ufw-nrfb"
set "IMAGE=firmware-nrfb.bin"
set "UFW=open-uv5r-mini-nrfb.ufw"
set "OUT=misst-nrfb"
set "STOCK=stock-nrfb-v0.04.ufw"
set "PATCH=uv5rmini-fw-to-stock-nrfb-v0.04-hw1.7-1.0.0.patch.json"

:build
cd /d "%~dp0"
if not defined MSYS_BIN set "MSYS_BIN=C:\msys64\usr\bin"
if not defined TOOLCHAIN set "TOOLCHAIN=%~dp0..\toolchain\pi32v2-llvm\pi32v2-llvm-23.1.6-2-windows-x64\bin"
set "TOOLCHAIN=%TOOLCHAIN:\=/%"
if not exist "%MSYS_BIN%\make.exe" (
	echo make not found in %MSYS_BIN%. Install MSYS2 make or set MSYS_BIN.
	exit /b 1
)
if not exist "%TOOLCHAIN%/clang.exe" (
	echo Compiler not found at %TOOLCHAIN%. Set TOOLCHAIN to pi32v2-llvm\bin.
	exit /b 1
)
rem make must get the real Python: from inside make, "python" can reach Windows' install-manager stub, which waits
set "PY="
for /f "delims=" %%i in ('python -c "import sys; print(sys.executable)"') do set "PY=%%i"
if not defined PY (
	echo Python not found. Install Python 3.10 or newer.
	exit /b 1
)
set "PY=%PY:\=/%"
rem MSYS2 goes at the end of PATH, so Windows Python and gcc are still found first.
set "PATH=%PATH%;%MSYS_BIN%"
if not exist build\sdk\cpu.a echo Note: no JieLi libraries in build\sdk\, so this build has no FM radio or Bluetooth.

"%MSYS_BIN%\make.exe" -j8 %IMAGE_TARGET% "TOOLCHAIN=%TOOLCHAIN%" "PYTHON=%PY%" %REST%
if errorlevel 1 goto failed
copy /y "build\fw\%IMAGE%" "build\%OUT%.bin" >nul
if errorlevel 1 goto failed
echo.
echo Built build\%OUT%.bin

if not exist "firmware\%STOCK%" (
	echo No update file yet: firmware\%STOCK% is missing ^(README, "Which radio"^).
	exit /b 2
)
if not exist "firmware\%PATCH%" copy "web\vendor\mm9pdy\%PATCH%" "firmware\%PATCH%" >nul
"%MSYS_BIN%\make.exe" %UFW_TARGET% "TOOLCHAIN=%TOOLCHAIN%" "PYTHON=%PY%" %REST%
if errorlevel 1 goto failed
copy /y "build\%UFW%" "build\%OUT%.ufw" >nul
if errorlevel 1 goto failed
echo Built build\%OUT%.ufw
echo No build is known to be safe to flash: read docs\TESTING.md and back up the radio first.
exit /b 0

:failed
echo Build failed.
exit /b 1
