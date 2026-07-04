@echo off
setlocal
echo ========================================
echo  GDB Debug with OpenOCD - ov-watch
echo ========================================
echo.

:: OpenOCD path (uncomment if needed)
:: set OPENOCD_HOME=C:\OpenOCD\xpack-openocd-0.12.0-7
:: set PATH=%OPENOCD_HOME%\bin;%PATH%

echo [1/3] Starting OpenOCD (port 3333)...
start "OpenOCD" openocd.exe -f openocd.cfg

echo [2/3] Waiting for OpenOCD to start...
timeout /t 3 /nobreak >nul

echo [3/3] Starting GDB...
arm-none-eabi-gdb build/ov-watch.elf -ex "target remote :3333" -ex "monitor reset halt" -ex "load" -ex "break main" -ex "echo === GDB ready. Type 'continue' to run. ===\n"

echo.
echo === Debug session ended ===
pause
