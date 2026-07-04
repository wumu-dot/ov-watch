# STM32 GDB 调试完整教程（pointer-desk-lvgl 实战版）

> 基于 OpenOCD + GDB 环境，适用于 pointer-desk-lvgl 及任何 STM32F407 项目。

## 一、为什么需要这套调试工具？

| 调试方式 | 优点 | 缺点 |
|----------|------|------|
| `printf` 串口打印 | 简单 | 需要改代码、重新烧录、看不见运行中状态 |
| 逻辑分析仪 | 精准 | 贵、复杂、不适合调试代码逻辑 |
| **GDB + OpenOCD** | 不修改代码、可设断点、查看变量、单步执行 | 需要学习几个命令 |

**一句话：GDB 让你"看到"芯片内部正在发生什么。**

## 二、原理（一句话版）

```
GDB (调试命令) → TCP/IP (端口3333) → OpenOCD (翻译官) → ST-Link (硬件) → STM32芯片
```

- **终端1**：OpenOCD（翻译官）持续运行，监听端口 3333
- **终端2**：GDB（指挥官）连接端口 3333，发送调试命令

## 三、前置条件（一次性准备）

| 工具 | 路径 | 验证命令 |
|------|------|----------|
| OpenOCD | `C:\OpenOCD\xpack-openocd-0.12.0-7\bin\` | `openocd --version` |
| arm-none-eabi-gdb | `C:\ST\STM32CubeCLT_1.21.0\GNU-tools-for-STM32\bin\` | `arm-none-eabi-gdb --version` |

项目已有配置文件（在 `firmware/` 目录下）：
- `openocd.cfg` — OpenOCD 配置（ST-Link SWD + STM32F4）
- `.gdbinit` — GDB 自动初始化脚本
- `gdb_debug.bat` — 一键调试启动脚本

## 四、标准调试流程

### 第 1 步：编译固件（带调试信息）

在 `firmware/` 目录下执行：
```bash
mingw32-make -j6
```
确保 Makefile 中编译选项包含 `-g`。

### 第 2 步：启动 OpenOCD（终端 1）

```bash
cd C:\Projects\pointer-desk-lvgl\firmware
openocd -f openocd.cfg
```

**预期输出**：
```
Info : ST-LINK V2J37S7 (firmware version)
Info : SWD frequency 4000 kHz
Info : stm32f4x.cpu: hardware has 6 breakpoints, 4 watchpoints
Info : Listening on port 3333 for gdb connections
```

**看到 `Listening on port 3333 for gdb connections` 表示成功。** ⚠️ 保持这个终端窗口开着。

### 第 3 步：启动 GDB（终端 2）

```bash
cd C:\Projects\pointer-desk-lvgl\firmware
arm-none-eabi-gdb build/ov-watch.elf
```

### 第 4 步：连接并烧录（在 GDB 提示符下依次输入）

```gdb
target remote :3333
```
连接成功会显示：
```
Remote debugging using :3333
0x08006d10 in prvIdleTask (...)
```

```gdb
monitor reset halt
```
复位芯片并暂停，输出：
```
[stm32f4x.cpu] halted due to debug-request
```

```gdb
load
```
烧录固件，输出示例：
```
Loading section .isr_vector, size 0x188 lma 0x8000000
Loading section .text, size 0x13728 lma 0x8000190
Start address 0x0800db00, load size 87612
```

### 第 5 步：设置断点并运行

```gdb
break main
continue
```
程序会运行到 `main` 函数入口并暂停：
```
Breakpoint 1, main () at Core/Src/main.c:169
169     {
```

## 五、调试中的常用命令

### 运行与控制

| 命令 | 简写 | 作用 |
|------|------|------|
| `continue` | `c` | 继续运行到下一个断点 |
| `next` | `n` | 单步执行（不进入函数） |
| `step` | `s` | 单步执行（进入函数） |
| `finish` | `fin` | 执行完当前函数并返回 |

### 查看状态

| 命令 | 简写 | 作用 |
|------|------|------|
| `print 变量名` | `p 变量名` | 打印变量值 |
| `print 变量名=新值` | `p 变量名=新值` | 修改变量值 |
| `backtrace` | `bt` | 查看函数调用栈 |
| `info locals` | `i lo` | 查看当前函数所有局部变量 |
| `info registers` | `i r` | 查看所有寄存器状态 |

### 断点管理

| 命令 | 简写 | 作用 |
|------|------|------|
| `break 函数名` | `b 函数名` | 在函数入口设断点 |
| `break 文件名:行号` | `b 文件:行号` | 在指定行设断点 |
| `break 行号 if 条件` | `b 行号 if 条件` | 条件断点 |
| `info breakpoints` | `i b` | 查看所有断点 |
| `delete 编号` | `d 编号` | 删除指定编号的断点 |

### 其他实用命令

| 命令 | 作用 |
|------|------|
| `watch 变量名` | 监视变量，被修改时自动暂停 |
| `list` | 显示当前执行的源码 |
| `whatis 变量名` | 显示变量类型 |

## 六、实战示例：调试 LVGL 显示问题

```gdb
# 1. 在 flush_cb 设断点
b lv_port_disp.c:flush_cb

# 2. 继续运行
c

# 3. 当断点触发时，查看脏矩形
p area->x1
p area->y1
p area->x2
p area->y2

# 4. 查看像素数据
p *px_map@100

# 5. 继续运行
c
```

## 七、一键调试脚本

双击 `firmware/gdb_debug.bat` 启动调试。等价于：
1. 启动 OpenOCD
2. 等待 3 秒
3. 启动 GDB 并自动连接、烧录

## 八、如何退出调试

| 步骤 | 操作 |
|------|------|
| 1 | 在 GDB 窗口输入 `q` |
| 2 | 切换到 OpenOCD 窗口，按 `Ctrl+C` |
| 3 | 关闭两个终端窗口 |

如果 GDB 卡住，按 `Ctrl+C` 强制中断，再输入 `q`。

## 九、常见问题排查

| 问题 | 可能原因 | 解决方案 |
|------|----------|----------|
| `openocd: command not found` | OpenOCD 未加入 PATH | 使用完整路径或加入环境变量 |
| `Error: open failed` | ST-Link 未连接或驱动问题 | 检查 USB，设备管理器查看 ST-Link |
| `Error: target not detected` | 板子未供电或 SWD 接线松动 | 检查 VCC/GND/SWDIO/SWCLK |
| GDB 连接超时 | OpenOCD 未运行或端口被占用 | 确认 OpenOCD 窗口显示 `Listening on port 3333` |
| 断点不生效 | 编译优化级别太高（如 `-Os`） | 使用 `-Og` 编译（Makefile 已用 `-Og`） |
