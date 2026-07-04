# ov-watch

手腕上的专注工具 — STM32F407 + LVGL v9.x 智能手表固件

| 硬件 | 详情 |
|------|------|
| **主控** | STM32F407ZGT6 (鹿小班 LXB407ZG-P1) |
| **显示** | 1.8" TFT ST7735S (128×160, SPI) |
| **传感器** | SHT30 温湿度 (I2C) |
| **电机** | A4988 步进电机驱动 |
| **无线** | ESP32 天气桥接 (UART) |
| **RTOS** | FreeRTOS (CMSIS-RTOS v2) |
| **GUI** | LVGL v9.x |

## 功能

- **表盘** — 时间/日期/星期/天气/温湿度
- **番茄钟** — 25:00 极简专注倒计时, 温琥珀进度环
- **秒表** — MM:SS 冷青纯白
- **手电筒** — 全屏白+背光最大
- **电机控制** — 全步脉冲, 实时 CW/CCW
- **相册** — 3 张 128×160 16灰取模

## 编译

```bash
cd firmware
mingw32-make -j6
```

## 烧录

```bash
cd firmware
build_and_flash.bat      # ST-Link SWD
```

## 调试

```bash
cd firmware
openocd_debug.bat         # OpenOCD + GDB 端口 3333
```

## 项目结构

| 目录 | 职责 |
|------|------|
| `firmware/Core/` | STM32 HAL 层 |
| `firmware/Drivers/BSP/` | 板级驱动 (LCD/SHT30/A4988) |
| `firmware/Middlewares/` | FreeRTOS 源码 |
| `firmware/lvgl/` | LVGL v9.x 源码 |
| `firmware/App/` | 应用层 (UI + 模式) |
| `docs/` | 功能文档/调试教程/Bug记录 |

更多详情见 [HANDOFF.md](HANDOFF.md) 和 [PRODUCT.md](PRODUCT.md)。
