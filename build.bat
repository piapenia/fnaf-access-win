@echo off
setlocal
mkdir build 2>nul

g++ -std=c++20 -O2 -s -Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8 -static ^
  src\main.cpp src\speech.cpp src\audio.cpp src\input.cpp src\prefs.cpp src\locale.cpp src\i18n.cpp src\game_bridge.cpp src\menu.cpp ^
  src\death_log.cpp src\night_state.cpp src\clickteam_bridge.cpp src\practice_sim.cpp src\call_subtitles.cpp ^
  -o build\fnaf_access_win.exe ^
  -lwinmm -lole32 -loleaut32 -lsapi -lgdi32 -luser32 -lkernel32 -luuid -lshell32 -ladvapi32 -lcomdlg32

if errorlevel 1 (
  echo Build FAILED.
  exit /b 1
)
echo Build OK: build\fnaf_access_win.exe
