@echo off
rem MISST: builds the cable update file build\misst.ufw in one step, with build.bat.
rem It expects this layout (or set TOOLCHAIN / MSYS_BIN first):
rem   <folder>\Open-UV5R-Mini\        this repository
rem   <folder>\toolchain\pi32v2-llvm\pi32v2-llvm-23.1.6-2-windows-x64\bin   the compiler
rem   C:\msys64\usr\bin               MSYS2's make
rem The stock file goes in firmware\ first (README, "Which radio"). For FM and Bluetooth, JieLi's libraries go in
rem build\sdk\ once:  sh tools/sdk/fm_libs.sh <fw-AC63_BT_SDK clone>
rem Extra arguments go to make, e.g.  build-misst.bat ENABLE_CHIRP=0
setlocal
if not defined TOOLCHAIN (
	set "T=%~dp0..\toolchain\pi32v2-llvm\pi32v2-llvm-23.1.6-2-windows-x64\bin"
	call set "TOOLCHAIN=%%T:\=/%%"
)
if not exist "%~dp0firmware\stock-nrf-v0.27.ufw" (
	echo Missing firmware\stock-nrf-v0.27.ufw: download the stock file for your radio ^(README, "Which radio"^).
	echo Also needed: firmware\uv5rmini-fw-to-stock-nrf-v0.27-hw1.7-1.1.0.patch.json ^(docs\BUILDING.md, step 2^).
	exit /b 1
)
if not exist "%~dp0build\sdk\cpu.a" echo Note: no JieLi libraries in build\sdk\, so this build has no FM radio or Bluetooth.
rem make must get the real Python: from inside make, "python" can reach Windows' install-manager stub, which waits
for /f "delims=" %%i in ('python -c "import sys; print(sys.executable)"') do set "PY=%%i"
if not defined PY (
	echo Python not found. Install Python 3.10+ ^(python.org^).
	exit /b 1
)
call "%~dp0build.bat" PYTHON=%PY:\=/% %*
if errorlevel 1 exit /b 1
copy /y "%~dp0build\open-uv5r-mini.ufw" "%~dp0build\misst.ufw" >nul
echo Done: build\misst.ufw ^(the same file as build\open-uv5r-mini.ufw^)
echo No build is known to be safe to flash: read docs\TESTING.md and back up the radio first.
