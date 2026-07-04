#!/bin/bash
set -euo pipefail
echo "🔨 ov-watch 一键编译 + 烧录"
cd "$(dirname "$0")/../firmware"

# 1. 编译
echo "  [1/2] 编译固件..."
mingw32-make -j6 clean
mingw32-make -j6 all
echo "  ✅ 编译完成"

# 2. 烧录
echo "  [2/2] 烧录到 STM32F407..."
openocd -f openocd.cfg -c "program build/ov-watch.elf verify reset exit"
echo "  ✅ 烧录完成，设备已复位运行"
