# 项目全局上下文（会话自动继承）

## 硬件平台
主控：STM32F407ZGT6（鹿小班 LXB407ZG-P1）| HSE 8MHz | 调试 ST-Link SWD
显示：1.8" TFT ST7735S（SPI1 84MHz÷8=10.5MHz）| 存储：W25Q64 Flash（SPI2 42MHz÷16=2.625MHz）
传感器：SHT30 温湿度（I2C2，PF0/PF1）| 电机：A4988（EN→PA2，低有效使能，空闲HIGH断电）
按键：PB6(上)/PB7(下)/PB8(左)/PB9(右) 四键，GPIO内置上拉
无线：ESP32 天气桥接（UART DMA接收）

## 软件环境
RTOS：FreeRTOS（CMSIS-RTOS v2）| 驱动库：STM32 HAL
UI框架：**LVGL v9.x** — 取代自绘 GUI，控件式开发
构建：GCC（mingw32-make -j6）| 烧录：build_and_flash.bat（ST-Link SWD）
调试：openocd_debug.bat（OpenOCD+GDB端口3333）| 代码地图：CodeGraph

## 与 pointer-desk 的关系
pointer-desk-lvgl 是 pointer-desk 的 GUI 升级分支，共享硬件平台和外设驱动。核心变化：
- GUI 从自绘（st7735.c + gui.c）迁移到 LVGL
- App 层重写，用 LVGL 控件替代手动画点画线
- 保留电机控制、传感器、天气桥接等底层驱动
- 优先复用 pointer-desk 的 `Drivers/BSP/` 和 `Core/` 代码

## 目录结构
| 目录 | 职责 |
|------|------|
| `firmware/Core/` | STM32 HAL 层（来自 pointer-desk）|
| `firmware/Drivers/BSP/` | 板级驱动（来自 pointer-desk）|
| `firmware/Middlewares/` | FreeRTOS 源码 |
| `firmware/lvgl/` | LVGL v9.x 源码 |
| `firmware/App/` | 应用层（新建 — LVGL 界面 + 模式）|
| `firmware/lv_conf.h` | LVGL 配置文件 |
| `firmware/lv_port_disp.c` | LVGL 显示适配（对接 ST7735）|
| `firmware/lv_port_indev.c` | LVGL 输入适配（对接按键）|

## 关键文件速查
| 文件 | 职责 |
|------|------|
| `firmware/Core/Inc/pin_config.h` | 所有引脚宏定义 |
| `firmware/Core/Src/stm32f4xx_hal_msp.c` | CubeMX引脚配置（改引脚前必读）|
| `firmware/Drivers/BSP/lcd/st7735.c` | ST7735S 底层驱动（给 LVGL 提供 flush 回调）|
| `firmware/lv_conf.h` | LVGL 裁剪配置（分辨率128×160、内存、颜色）|
| `firmware/lv_port_disp.c/h` | LVGL 显示适配层 |
| `firmware/lv_port_indev.c/h` | LVGL 按键适配层 |
| `firmware/App/main.c` | 固件入口（新建）|
| `firmware/App/ui/` | LVGL 界面代码（各模式画面）|

## 开发硬性边界
1. 禁止修改 `firmware/Core/`、`firmware/Drivers/`、`firmware/lvgl/` 底层库
2. 修改任何引脚前必看 hal_msp.c，pin_config.h 宏值必须与之一致
3. 修改 LVGL 配置用 `lv_conf.h`，不用改 lvgl 内部代码
4. LVGL flush 回调需匹配 ST7735 的 128×160 分辨率 + RGB565
5. 内存池：LVGL 需要 ≥32KB 动态内存（128KB SRAM 够用）
6. ARMCC V5 不支持 0b 二进制字面量

## Git & CI 工作流
- 本地编译先过，再 push：`mingw32-make -j6` 0 Error
- 每个阶段 push 一次，不频繁推
- CI 红了立刻修

## 调试：CodeGraph → OpenOCD → GDB
1. CodeGraph 地图定位函数名、调用链
2. OpenOCD 连接板子：`openocd_debug.bat`
3. GDB 下断点、看寄存器、单步走

## 调试参考
- **GDB 调试完整教程**：`Read("docs/tools/gdb_debug.md")`
- **一键调试脚本**：`firmware/gdb_debug.bat`
- **技能速查**：`Read("docs/tools/skills.md")`（/flash /debug /check /style）

## AI 规则
- 所有会话/子Agent自动加载 `.claude/rules.md`（R0-R20 硬规则）
- 编码前必读 `docs/INDEX.md` 场景地图
- 修改完成后必须运行 `./scripts/ci_local.sh` 通过才标记完成

## 外部依赖
- 母项目：`C:\Projects\pointer-desk\` — 驱动代码来源
- ESP32 天气源：`C:\Projects\weather_clock\`
- 数据手册：`C:\Users\wumu2\OneDrive\桌面\stm32F407ZGT6\`
