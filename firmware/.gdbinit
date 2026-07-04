# =========================================================
# ov-watch GDB 初始化脚本
# 硬件：STM32F407ZGT6 (Cortex-M4) | 调试器：ST-Link SWD
# =========================================================

# --- 连接 OpenOCD (localhost:3333) ---
target remote :3333

# --- 复位并停在入口 ---
monitor reset halt

# --- 烧录固件 ---
load

# --- 断点：停在 main 函数 ---
break main

# --- 常用断点（按需取消注释）---
# break HardFault_Handler
# break lv_timer_handler

# --- GDB 行为配置 ---
set confirm off
set print pretty on
set pagination off

# --- 启动提示 ---
echo === ov-watch GDB ready ===\n
echo .gdbinit loaded: STM32F407 + ST-Link SWD @ :3333\n
echo Firmware flashed, breakpoint at main().\n
echo Type 'continue' or 'c' to start running.\n
echo ==========================\n
