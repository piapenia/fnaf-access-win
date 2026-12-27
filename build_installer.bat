@echo off
setlocal

call "%~dp0build.bat"
if errorlevel 1 (
  echo Main build FAILED. Aborting installer build.
  exit /b 1
)

if not exist dist mkdir dist

windres.exe installer\payload.rc -O coff -o build\payload_res.o
if errorlevel 1 (
  echo Resource compilation FAILED.
  exit /b 1
)

g++ -std=c++20 -O2 -s -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8 -static ^
  installer\installer_main.cpp build\payload_res.o ^
  -o dist\FNAF_Access_Windows_Instalador.exe ^
  -lole32 -luuid -lshell32 -lcomdlg32 -ladvapi32 -luser32 -lkernel32
if errorlevel 1 (
  echo Installer build FAILED.
  exit /b 1
)

echo Installer Build OK: dist\FNAF_Access_Windows_Instalador.exe
