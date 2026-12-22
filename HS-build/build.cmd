@echo off
setlocal
if /i "%~1"=="A2" goto valid
if /i "%~1"=="A3" goto valid
exit /b 2
:valid
cd /d "%~dp0.."
if not defined BL_SDK_BASE exit /b 2
set "BL_SDK_BASE=%BL_SDK_BASE:\=/%"
if not defined TOOLCHAIN_PATH exit /b 2
set "USB_SPEED=hs"
set "BOARD_TYPE=lctech616"
set "PYTHONUTF8=1"
set "COMPILE_COMMANDS=y"
echo SDK=%BL_SDK_BASE%
echo Board=%BOARD_TYPE% USB=%USB_SPEED%
cd HS-build\%~1 || exit /b 2
call build_windows.bat build
exit /b %errorlevel%
