# ov-watch 外设引脚速查

> STM32F407ZGT6 | HSE 8MHz | SYSCLK 168MHz | 最后更新 2026-07-14

## 总览

| 外设 | 总线 | 速度 | 关键参数 |
|------|------|------|---------|
| TFT LCD (ST7735S) | SPI1 | 10.5MHz | GREENTAB 128×160, col+2 row+1 |
| Flash (W25Q64) | SPI2 | 10.5MHz | 8MB, 4KB sector |
| 背光 PWM | TIM3 CH3 | 1kHz | PB0 AF2, PSC=83 ARR=999 |
| 电机 (A4988) | TIM2 CH1 | 动态 | PA0 AF1, PSC=83 ARR=999 |
| 按键轮询 | TIM4 | 2kHz | PSC=41999 ARR=65535, IRQn=5 |
| LVGL Tick | TIM5 | 10kHz | PSC=8399 ARR=99, IRQn=5 |
| 温湿度 (SHT30) | I2C2 | 标准 | 地址 0x44, PF0/PF1 AF4 |
| 调试串口 | USART1 | 115200 | PA9/PA10 AF7 |
| ESP32 天气 | USART2 | 115200 | PD6 RX AF7, DMA1 Stream5 Ch4 环形 |
| RTC | LSI | 32kHz | 内部低速晶振 |

---

## 1. TFT LCD — ST7735S (SPI1)

| 信号 | 引脚 | AF | 说明 |
|------|------|----|------|
| SCK | PA5 | AF5 | 时钟 |
| MISO | PA6 | AF5 | (未用) |
| MOSI | PA7 | AF5 | 数据输出 |
| CS | PA4 | — | 软件片选 (GPIO) |
| DC | PC4 | — | 命令/数据选择 (GPIO) |
| RST | PC5 | — | 硬件复位 (GPIO) |
| BL | PB0 | AF2 | 背光 PWM, TIM3 CH3 |

| 参数 | 值 |
|------|-----|
| 分辨率 | 128×160 |
| 颜色格式 | RGB565 (BE on wire) |
| SPI 速率 | 84MHz÷8 = 10.5MHz |
| 面板型号 | **GREENTAB** 128×160 |
| GRAM 偏移 | **CASET+2, RASET+1** (不设会出现白边) |
| 旋转 | MADCTL=0xC8 |
| 帧缓冲 | 128×160×2 = 40KB 静态分配 |

### 背光 PWM (TIM3)

```
TIM3 挂 APB1 (84MHz)
PSC=83  → 计数 = 84MHz÷84 = 1MHz
ARR=999 → PWM = 1MHz÷1000 = 1kHz
CCR 0~999 → 0%~100% duty
```

| 亮度 | CCR |
|------|-----|
| 默认 80% | 799 |
| 手电筒 100% | 999 |

---

## 2. Flash — W25Q64 (SPI2)

| 信号 | 引脚 | AF |
|------|------|----|
| SCK | PB10 | AF5 |
| MISO | PC2 | AF5 |
| MOSI | PC3 | AF5 |
| CS | PB12 | GPIO |

| 容量 | 8MB |
|------|------|
| 扇区 | 4KB |
| 页 | 256B |
| SPI 速率 | 10.5MHz |

### LittleFS 分区

| 分区 | 地址 | 大小 |
|------|------|------|
| 配置 | 0x000000 | 1MB |
| 字体 | 0x100000 | 3MB |
| 图片 | 0x400000 | 4MB |

---

## 3. 步进电机 — A4988 (TIM2 CH1)

| 信号 | 引脚 | 方向 |
|------|------|------|
| STEP | PA0 AF1 | TIM2 CH1 脉冲 |
| DIR | PA1 GPIO | HIGH=CW, LOW=CCW |
| EN | PA2 GPIO | HIGH=禁用, LOW=使能 |
| MS1~3 | PA3 GPIO | 全高=16细分 |

| 参数 | 值 |
|------|-----|
| 基准频率 | PSC=83 ARR=999 → 1MHz |
| 全步 | 200步/圈, 500Hz → 900°/s |
| 控制 | UI队列 → StartTaskMotor 独占 |

⚠️ **PA2(EN) 只用 HAL_GPIO_WritePin，永不用 BSRR 裸操作**

---

## 4. 按键 — GPIO 输入

| 按键 | 引脚 |
|------|------|
| UP | PB6 |
| DOWN | PB7 |
| LEFT | PB8 |
| RIGHT | PB9 |

| 参数 | 值 |
|------|-----|
| 去抖 | 20ms |
| 长按 | 500ms |
| 轮询 | TIM4 2kHz 中断 |

---

## 5. 温湿度 — SHT30 (I2C2)

| 信号 | 引脚 | AF |
|------|------|----|
| SDA | PF0 | AF4 |
| SCL | PF1 | AF4 |

| 地址 | 0x44 |
|------|------|

---

## 6. ESP32 天气 — USART2 (RX DMA)

| 信号 | 引脚 | AF |
|------|------|----|
| RX | PD6 | AF7 |
| TX | PD5 | ANALOG (未用) |

| 波特率 | 115200 |
|------|------|
| DMA | DMA1 Stream5 Ch4 环形 BYTE |
| 中断优先级 | 7 |

---

## 7. 调试串口 — USART1

| 信号 | 引脚 | AF |
|------|------|----|
| TX | PA9 | AF7 |
| RX | PA10 | AF7 |

| 波特率 | 115200 |
|------|------|

---

## 8. 定时器

| 定时器 | PSC | ARR | 频率 | 用途 |
|--------|-----|-----|------|------|
| TIM2 | 83 | 动态 | 1MHz | 电机脉冲 PA0 CH1 |
| TIM3 | 83 | 999 | 1kHz | 背光 PWM PB0 CH3 |
| TIM4 | 41999 | 65535 | 2kHz | 按键轮询 IRQ5 |
| TIM5 | 8399 | 99 | 10kHz | LVGL Tick IRQ5 |

---

## 9. 中断优先级

| 中断 | 优先级 | 用途 |
|------|--------|------|
| PendSV | 15,0 | FreeRTOS 上下文切换 |
| TIM4 | 5,0 | 按键轮询 |
| TIM5 | 5,0 | LVGL Tick |
| USART1 | 5,0 | 调试串口 |
| DMA1 Stream5 | 7,0 | ESP32 UART RX |

---

## 10. 系统时钟

```
HSE 8MHz → PLL → 168MHz SYSCLK
  ├── AHB  = 168MHz
  ├── APB1 = 42MHz  (定时器×2→84MHz)
  └── APB2 = 84MHz  (定时器×2→168MHz)
LSI 32kHz → RTC
```
