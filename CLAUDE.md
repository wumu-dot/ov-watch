<!-- DOC-STATE: CHIP=STM32F407ZGT6, RTOS=FreeRTOS/CMSIS-RTOS_v2, BUILD=Makefile+arm-none-eabi-gcc, TASKS=4, HSE=8000000, MIN_STACK=128 -->
# ov-watch

STM32F407ZGT6 | HSE 8MHz | FreeRTOS CMSIS-RTOS v2 | LVGL v9.x | STM32 HAL | arm-none-eabi-gcc

## 场景导航
| 你要做什么 | 先读 |
|-----------|------|
| 改引脚/外设 | `firmware/Core/Src/stm32f4xx_hal_msp.c` + `firmware/Core/Inc/pin_config.h` |
| 查外设引脚 | `docs/hardware-connections.md` (全部外设/定时器/中断表) |
| 改 UI | `firmware/lv_conf.h` + `firmware/lv_port_disp.c` |
| 加/改任务 | `firmware/Core/Src/freertos.c` + `firmware/App/tasks/tasks.h` |
| ESP32 桥接 | `firmware/App/tasks/weather_bridge.c` |
| 电机控制 | `firmware/Core/Src/freertos.c` (StartTaskMotor) |
| 调试/死机 | `docs/tools/gdb_debug.md` |
| 编译/烧录 | `docs/tools/skills.md` + `scripts/ci_local.sh` |
| 功能开发流程 | `docs/features/.template.md` |
| 全部文档索引 | `docs/INDEX.md` |

## 目录结构
| 目录 | 职责 |
|------|------|
| `firmware/Core/` | STM32 HAL 层 | `firmware/Drivers/BSP/` | 板级驱动 |
| `firmware/Middlewares/` | FreeRTOS 源码 | `firmware/lvgl/` | LVGL v9.x |
| `firmware/App/` | 应用层（UI + 任务）|

## 硬性边界
1. 禁止修改 `firmware/Core/` `firmware/Drivers/` `firmware/lvgl/` `firmware/Middlewares/`
2. 改引脚前必看 hal_msp.c，pin_config.h 宏值须一致
3. LVGL 配置只改 `lv_conf.h`，不碰 lvgl 内部
4. LVGL flush 回调 128×160 RGB565

## 规则
- 编码前读 `docs/INDEX.md` 场景地图
- 本地 `scripts/ci_local.sh` 通过才能 push
- CI 红灯立刻修
- **🔴 写任何 `lv_label_set_text_fmt` 前检查：绝对不用 `%f`！LVGL builtin sprintf 不支持浮点格式化，用 `(int)` 强转 + `%d`**
