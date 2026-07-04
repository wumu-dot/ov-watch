# 🔍 ov-watch 调试环境使用说明

## 前置条件

| 工具 | 用途 | 安装 |
|------|------|------|
| **OpenOCD** (xPack 0.12+) | SWD 调试服务 | `xpack-openocd` |
| **ARM GCC toolchain** | 编译 + GDB | `arm-none-eabi-gcc` / STM32CubeCLT |
| **ST-Link** | 硬件调试器 | USB 直连板子 |

## 一键启动

### Windows
双击 `gdb_debug.bat` → 自动 OpenOCD + GDB 连接 + 烧录 → 停在 main

### macOS / Linux
```bash
cd firmware
bash ../.skills/debug.sh
```

## 分步手动调试

### 终端 1：OpenOCD 服务
```bash
cd firmware
openocd -f openocd.cfg
# 监听 localhost:3333 (GDB) + localhost:4444 (telnet)
```

### 终端 2：GDB 客户端
```bash
cd firmware
arm-none-eabi-gdb build/ov-watch.elf

# GDB 内执行：
target remote :3333
monitor reset halt
load
break main
continue
```

## 常用 GDB 命令

| 命令 | 缩写 | 作用 |
|------|:--:|------|
| `continue` | `c` | 继续运行 |
| `next` | `n` | 单步跳过 |
| `step` | `s` | 单步进入 |
| `finish` | `fin` | 跳出当前函数 |
| `print <var>` | `p` | 打印变量值 |
| `print/x <var>` | — | 十六进制打印 |
| `backtrace` | `bt` | 查看调用栈 |
| `info registers` | `i r` | 查看寄存器 |
| `break <file>:<line>` | `b` | 设置断点 |
| `info breakpoints` | `i b` | 列出所有断点 |
| `delete <N>` | `d` | 删除第 N 个断点 |
| `watch <var>` | — | 变量写时中断 |
| `x/10x <addr>` | — | 内存16进制dump |

## LVGL 调试技巧

```gdb
# 查看 LVGL 内存状态
p lv_mem_monitor_t

# 查看当前活跃屏幕
p lv_scr_act()

# 打印对象的坐标
p ((lv_obj_t*)0x20001234)->coords

# 断点在 LVGL timer handler
b lv_timer_handler
```

## HardFault 排查

```gdb
# 发生 HardFault 后：
bt                          # 调用栈
info registers              # 寄存器快照
p/x *(uint32_t*)0xE000ED2C # CFSR (Configurable Fault Status Register)
p/x *(uint32_t*)0xE000ED28 # HFSR (HardFault Status Register)
frame 0                     # 故障帧
```

## 文件说明

| 文件 | 作用 |
|------|------|
| `.gdbinit` | GDB 启动自动执行（连接 + 烧录 + break main）|
| `openocd.cfg` | OpenOCD 配置（ST-Link SWD + STM32F4x）|
| `gdb_debug.bat` | Windows 一键启动脚本 |
| `build_and_flash.bat` | Windows 一键编译+烧录 |
| `../.skills/debug.sh` | Linux/macOS GDB 调试脚本 |
| `../.skills/flash.sh` | Linux/macOS 编译+烧录脚本 |

## 芯片切换

如果换用其他 STM32 芯片，修改 `openocd.cfg` 中的 target：
```
# 默认：stm32f4x → 改为 stm32f1x / stm32h7x 等
source [find target/stm32f4x.cfg]
```
