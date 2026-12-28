@echo off
setlocal

call "%~dp0build.bat"
if errorlevel 1 (
  echo Main build FAILED. Aborting installer build.
  exit /b 1
)

if not exist dist mkdir dist

set "PYI=%~dp0.venv-installer\Scripts\pyinstaller.exe"
if not exist "%PYI%" (
  echo PyInstaller not found at "%PYI%".
  echo Create the installer environment and install requirements:
  echo   python -m venv .venv-installer
  echo   .venv-installer\Scripts\pip.exe install -r installer\requirements.txt
  exit /b 1
)

"%PYI%" --noconfirm --clean --onefile --windowed ^
  --name FNAF_Access_Windows_Instalador ^
  --distpath "%~dp0dist" ^
  --workpath "%~dp0build_pyinstaller" ^
  --specpath "%~dp0build_pyinstaller" ^
  --exclude-module tkinter ^
  --add-data "%~dp0build\fnaf_access_win.exe;payload" ^
  --add-data "%~dp0build\nvdaControllerClient64.dll;payload" ^
  --add-data "%~dp0build\tolk.dll;payload" ^
  --add-data "%~dp0dist\LEEME.txt;payload" ^
  --add-data "%~dp0dist\README_EN.txt;payload" ^
  --add-data "%~dp0locales;payload\locales" ^
  --add-data "%~dp0dist\guides;payload\guides" ^
  "%~dp0installer\installer_gui.py"
if errorlevel 1 (
  echo Installer build FAILED.
  exit /b 1
)

echo Installer Build OK: dist\FNAF_Access_Windows_Instalador.exe
