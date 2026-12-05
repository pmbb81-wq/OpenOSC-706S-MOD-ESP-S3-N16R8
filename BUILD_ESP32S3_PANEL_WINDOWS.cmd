@echo off
setlocal
cd /d "%~dp0"
where py >nul 2>nul || (echo Install Python 3 first. & exit /b 1)
py -m platformio --version || (echo Install PlatformIO with: py -m pip install platformio & exit /b 1)
py scripts\build_firmware.py --esp32-only --esp-target esp32s3 --panel --existing-panel
if errorlevel 1 (echo Build failed. No new firmware is guaranteed. & exit /b 1)
echo Build OK. See build\esp32s3\panel
