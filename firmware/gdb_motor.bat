@echo off
setlocal
cd /d "%~dp0"

echo ========================================
echo  Motor GDB Debug - ov-watch
echo ========================================

if not exist "build\ov-watch.elf" (
    echo [FAIL] build\ov-watch.elf not found
    pause & exit /b 1
)

echo [1/3] Starting OpenOCD (port 3333)...
start "OpenOCD" openocd.exe -f openocd.cfg

echo [2/3] Waiting for OpenOCD to start...
timeout /t 3 /nobreak >nul

echo [3/3] Starting GDB with motor script...
arm-none-eabi-gdb -x debug_motor.gdb build/ov-watch.elf

echo.
echo === Debug session ended ===
taskkill /f /im openocd.exe >nul 2>&1
pause
