@echo off
setlocal
cd /d "%~dp0"
where py >nul 2>nul
if errorlevel 1 (
  echo Python launcher py not found. Install Python 3 first.
  exit /b 1
)
py scripts\build_firmware.py --esp32-only --esp-target esp32s3
if errorlevel 1 (
  echo Build failed. See errors above. No valid new firmware is guaranteed.
  exit /b 1
)
echo Build OK. See build\esp32s3
