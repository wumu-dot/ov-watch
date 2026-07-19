# 🎯 ov-watch 实战学习计划

> 以 STM32F407ZGT6 手表固件为教材，学习 STM32 HAL 库 + FreeRTOS + LVGL v9.x
>
> 你的起点：会一点 C 语言和单片机概念，没用过 HAL 库 / FreeRTOS / LVGL
>
> 学习方式：每完成一个能力点，你就能看懂项目里对应的那块代码，并能做小改动

---

## 一、项目总览（先看地图再上路）

### 硬件架构

```
STM32F407ZGT6 (168MHz, 192KB SRAM, 1MB Flash)
 ├─ ST7735S TFT  — 128×160 RGB565 彩屏 (SPI1)
 ├─ A4988 步进电机驱动 (TIM2 CH1 PWM)
 ├─ 四按键导航 (PB6-9, GPIO 输入)
 ├─ SHT30 温湿度传感器 (I2C2)
 ├─ DS3231 RTC 时钟 (I2C2)
 ├─ W25Q64 Flash 存储 (SPI2)
 └─ ESP32 天气协处理器 (USART2 DMA)
```

### 软件架构 (三层)

```
┌─────────────────────────────────────┐
│          应用层 (App/)               │
│  ui_home / ui_menu / ui_pomodoro    │
│  ui_stopwatch / ui_motor / ui_album │
│  weather_bridge / fs_mgr            │
├─────────────────────────────────────┤
│       中间件层 (Middleware/)         │
│  gui.c (LVGL 调度器)                │
│  pointer_engine (指针引擎)           │
│  fs_mgr (文件系统管理器)             │
├─────────────────────────────────────┤
│     硬件抽象层 (Drivers + HAL)       │
│  STM32F4xx_HAL_Driver — 外设库      │
│  BSP/lcd/button/motor/rtc/sensor    │
│  FreeRTOS — 实时内核                │
│  LVGL v9.6 — 图形框架               │
└─────────────────────────────────────┘
```

### 任务架构 (4 个 FreeRTOS 任务)

| 任务名 | 优先级 | 栈大小 | 功能 |
|--------|--------|--------|------|
| **TaskButton** | High | 2KB | 10ms 扫描按键 → 发消息到 QueueBtnEvents |
| **TaskBG** | Normal | 8KB | 后台轮询天气、文件系统管理等 |
| **TaskDisplay** | Normal | 8KB | LVGL 主循环 (gui_task) |
| **TaskMotor** | Normal | 4KB | 电机控制，通过 QueueMotorTargets 接收指令 |

### 核心数据流

```
物理按键 → TaskButton(10ms扫描)
              ↓ osMessageQueuePut
         QueueBtnEvents (8槽, 8字节/条)
              ↓ osMessageQueueGet
         lv_port_indev (read_cb)  →  LVGL 按键事件
              ↓
         LVGL 控件树 → lv_scr_load(新页面)
              ↓
         页面 update() → 每秒/100ms 刷新显示
              ↓
         lv_port_disp (flush_cb) → ST7735 SPI 刷屏

电机控制 (UI → 电机)：
    UI 页 → osMessageQueuePut → QueueMotorTargets (4槽)
         ↓
    TaskMotor 阻塞等待 → TIM2 PWM 发脉冲 → A4988 驱动步进电机
         ↓
    完成后 osEventFlagsSet(EvtMotorHandle) 通知 UI
```

---

## 二、学习路线（三支柱，6 周）

```
第 1-2 周 → STM32 HAL 库基础
第 3-4 周 → FreeRTOS 任务与通信
第 5-6 周 → LVGL 图形框架
```

---

## 支柱 1：STM32 HAL 库（第 1-2 周）

### 能力点 1.1：理解 CubeMX 生成的初始化代码结构

**目标**：看懂 `main.c` 中的 `MX_XXX_Init()` 调用链

**项目代码对照**：

```c
// main.c: 初始化顺序 = 系统时钟 → GPIO → 各外设
HAL_Init();                    // 1. HAL 库自身初始化
SystemClock_Config();          // 2. PLL 锁相环配置: 8MHz HSE → 168MHz
MX_GPIO_Init();                // 3. GPIO 引脚模式 (推挽输出/上拉输入)
MX_SPI1_Init();                // 4. SPI1 — 接 TFT 屏
MX_SPI2_Init();                // 5. SPI2 — 接 Flash 存储
MX_TIM2_Init();                // 6. TIM2 — 电机 PWM
MX_TIM3_Init();                // 7. TIM3 — 背光 PWM
MX_I2C2_Init();                // 8. I2C2 — 温湿度 + RTC
MX_RTC_Init();                 // 9. RTC 实时时钟
MX_USART1_UART_Init();         // 10. UART1 — 调试串口
MX_USART2_UART_Init();         // 11. UART2 — ESP32 天气接收
```

**要理解的概念**：
- `HAL_HandleTypeDef`（句柄结构体）— 每个外设一个实例
- `MX_XXX_Init()` 填充结构体 → `HAL_XXX_Init(&handle)` → 写入寄存器
- 时钟树：HSE(8MHz) → PLL(×42 /8) → SYSCLK(168MHz) → APB1(42MHz) / APB2(84MHz)

**产出任务**：画一张 ov-watch 的时钟树图，标出每个外设挂在哪条总线上

---

### 能力点 1.2：GPIO 输入输出 — 按键与背光

**目标**：看懂 `MX_GPIO_Init()` 中的 GPIO 配置

**项目代码对照**：

```c
// 按键输入 (PB6-9, 上拉输入)
GPIO_InitStruct.Pin = GPIO_PIN_6|GPIO_PIN_7|GPIO_PIN_8|GPIO_PIN_9;
GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
GPIO_InitStruct.Pull = GPIO_PULLUP;        // 外部无上拉电阻，内部上拉
HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

// 背光控制 (PA1, 推挽输出)
GPIO_InitStruct.Pin = GPIO_PIN_1;
GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
GPIO_InitStruct.Pull = GPIO_NOPULL;
HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
```

**要理解的概念**：
- GPIO mode: `OUTPUT_PP`(推挽) vs `INPUT` vs `AF_PP`(复用)
- `Pull`: `NOPULL` / `PULLUP` / `PULLDOWN`
- `HAL_GPIO_WritePin()` / `HAL_GPIO_ReadPin()`

**产出任务**：写一个 switch 语句，把 PB6-9 的读值映射到 `button_id_t` 枚举

---

### 能力点 1.3：定时器 TIM — PWM 背光 + 电机脉冲

**目标**：看懂 TIM2（电机 STEP 脉冲）和 TIM3（背光 PWM）的配置

**项目代码对照**：

```c
// TIM3: 背光 PWM (频率 1MHz / (83+1) / (65535+1) ≈ 0.19Hz 不对... 看应用)
// 实际 PSC=83, 84MHz/84=1MHz, 通过 CCR 调节占空比
htim3.Instance = TIM3;
htim3.Init.Prescaler = 83;       // 84MHz / (83+1) = 1MHz
htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
htim3.Init.Period = 65535;       // 自动重装载值
// PWM 通道配置
sConfigOC.OCMode = TIM_OCMODE_PWM1;    // PWM 模式1
sConfigOC.Pulse = 0;                   // 初始占空比 0%
// 启动: HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_3);

// TIM4: 电机任务定时 (PSC=41999, 84MHz/42000=2KHz, Period=65535)
htim4.Init.Prescaler = 41999;    // 2KHz 基准
htim4.Init.Period = 65535;
```

**要理解的概念**：
- `Prescaler`(预分频) + `Period`(自动重装载) = 定时周期
- PWM 频率 = 定时器时钟 / (PSC+1) / (ARR+1)
- 占空比 = CCR / (ARR+1)
- TIM2 在电机任务中被直接寄存器操作（而非 HAL 函数）— 可作为"裸写寄存器 vs HAL"的对比

**产出任务**：计算背光 PWM 的实际频率，修改 `Prescaler` 让频率变为 1KHz

---

### 能力点 1.4：SPI 通信 — 刷屏 + Flash

**目标**：看懂 SPI1 初始化，理解 ST7735 驱动如何刷屏

**项目代码对照**：

```c
hspi1.Instance = SPI1;
hspi1.Init.Mode = SPI_MODE_MASTER;       // STM32 做主
hspi1.Init.Direction = SPI_DIRECTION_2LINES;  // 全双工
hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;    // CPOL=0
hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;        // CPHA=0
hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_8;  // 84MHz/8=10.5MHz
```

刷屏路径：`LVGL DMA → flush_cb() → st7735_flush_direct() → HAL_SPI_Transmit()`

**要理解的概念**：
- SPI 四线: SCK(时钟) / MOSI(主出从入) / MISO(主入从出) / CS(片选)
- CPOL/CPHA 决定了时钟极性和相位，主从必须匹配
- `st7735_flush_direct()` 中通过 GPIO 控制 DC(数据/命令) 和 CS 引脚

**产出任务**：阅读 `st7735_flush_direct()` 函数，分析 SPI 数据发送过程

---

### 能力点 1.5：I2C + RTC — 温湿度与时钟

**目标**：看懂 I2C2 初始化和 RTC 备份域检查

**项目代码对照**：

```c
hi2c2.Instance = I2C2;
hi2c2.Init.ClockSpeed = 100000;               // 100KHz 标准模式

// RTC: 首次上电检测 (备份寄存器存魔术值)
if (HAL_RTCEx_BKUPRead(&hrtc, RTC_BKP_DR1) != OV_RTC_BKP_MAGIC) {
    need_set_time = true;                      // 首次上电，需设置初始时间
    HAL_RTCEx_BKUPWrite(&hrtc, RTC_BKP_DR1, OV_RTC_BKP_MAGIC);
}
```

**要理解的概念**：
- I2C 两线: SCL(时钟) + SDA(数据)，开漏输出 + 上拉电阻
- RTC 备份域：VBAT 供电，系统断电时 RTC 和备份寄存器不丢失
- 备份寄存器做"首次上电"检测是嵌入式常用手法

**产出任务**：画一条 I2C 读写时序图，标出 START / 地址 / 数据 / STOP

---

## 支柱 2：FreeRTOS + CMSIS-RTOS v2（第 3-4 周）

### 能力点 2.1：任务的创建与生命周期

**目标**：看懂 4 个任务的创建过程，理解任务栈和优先级

**项目代码对照**：

```c
// main.c — 任务属性定义
osThreadAttr_t TaskButton_attributes = {
    .name = "TaskButton",
    .stack_size = 512 * 4,        // 2KB (512 字 × 4 字节/字)
    .priority = (osPriority_t) osPriorityHigh,
};

// 创建任务 — osKernelInitialize() 之后
TaskButtonHandle = osThreadNew(StartTaskButton, NULL, &TaskButton_attributes);

// 任务函数 — 无限循环
void StartTaskButton(void *argument) {
    for (;;) {
        button_scan();
        // ...处理按键事件...
        osDelay(pdMS_TO_TICKS(BTN_SCAN_MS));  // osDelay = 任务切出
    }
}
```

**要理解的概念**：
- 任务的本质：一个永不返回的 C 函数 + 独立的栈空间 + 优先级
- `osThreadNew()` 在 `osKernelInitialize()` 之后、`osKernelStart()` 之前创建
- `osDelay()` 让出 CPU — 任务调度器切到另一个就绪任务
- `stack_size` 不是字节，是"字"（CMSIS-RTOS v2 中按字节，但 CubeMX 生成代码中 `512 * 4`）

**产出任务**：用手绘或思维导图画出一个时序图，展示 4 个任务在 50ms 内的调度情况

---

### 能力点 2.2：消息队列 — 任务间通信

**目标**：看懂 3 条消息队列的创建、发送和接收

**项目代码对照**：

```c
// 1. 创建队列 (在 osKernelInitialize 之后, osThreadNew 之前)
QueueBtnEventsHandle = osMessageQueueNew(8, 8, &QueueBtnEvents_attributes);
//                          槽数=8  消息大小=8字节
QueueRenderCmdsHandle = osMessageQueueNew(16, 16, &QueueRenderCmds_attributes);
QueueMotorTargetsHandle = osMessageQueueNew(4, 12, &QueueMotorTargets_attributes);

// 2. 发送 (TaskButton → QueueBtnEvents)
btn_msg_t msg = { evt.id, evt.event, evt.timestamp_ms };
osMessageQueuePut(QueueBtnEventsHandle, &msg, 0, 0);  // 0超时=不等待

// 3. 接收 (lv_port_indev.c read_cb — 非阻塞)
if (osMessageQueueGet(QueueBtnEventsHandle, &msg, NULL, 0) == osOK) {
    // 处理按键 → 转 LV_KEY_*
}

// 4. 接收 (TaskMotor — 阻塞等待)
osMessageQueueGet(QueueMotorTargetsHandle, &msg, NULL, osWaitForever);
// 永不超时，队列空时任务阻塞，有消息时自动唤醒
```

**要理解的概念**：
- 消息队列 = 生产-消费者模型：一个任务生产，另一个任务消费
- 阻塞 vs 非阻塞：`osWaitForever` 让任务睡眠等待，`0` 立即返回
- `btn_msg_t` 大小 8 字节 = 队列槽大小；队列长度 8 = 最多存 8 条
- 电机队列的"排空"技巧：`while (osMessageQueueGet(...) == osOK) msg = drain;` — 只处理最新消息

**产出任务**：在 `btn_msg_t` 里加一个 `uint8_t repeat_count` 字段，修改队列创建参数使新结构能适配

---

### 能力点 2.3：事件标志组 — 电机完成通知

**目标**：看懂 `EvtMotorHandle` 如何在电机任务和 UI 之间同步

**项目代码对照**：

```c
// 创建事件标志组
EvtMotorHandle = osEventFlagsNew(&EvtMotor_attributes);

// TaskMotor 完成后: 置位
osEventFlagsClear(EvtMotorHandle, 1);  // 先清
osEventFlagsSet(EvtMotorHandle, 1);    // 再置 — 通知 UI

// motor_update() 中: 检查
uint32_t f = osEventFlagsGet(EvtMotorHandle);
if (f & 0x01) {
    osEventFlagsClear(EvtMotorHandle, 0x01);
    s_running = false;  // 更新 UI 状态 "idle"
}
```

**要理解的概念**：
- 事件标志 = 位掩码，`uint32_t` 最多 32 个独立标志
- 与消息队列的区别：事件是"有无"信号，队列是"数据"传输
- 这里用轮询（`update()` 中 `osEventFlagsGet`）而非等待，因为 UI 任务不允许阻塞

**产出任务**：把电机完成通知改为 `osMessageQueuePut` 方式，对比两种方案的优劣

---

### 能力点 2.4：临界区与线程安全

**目标**：看项目如何处理共享资源访问

**项目代码对照**：

```c
// lv_conf.h — LVGL 启用 FreeRTOS 互斥
#define LV_USE_OS  LV_OS_FREERTOS

// 共享资源举例: g_weather 天气数据结构
extern weather_data_t g_weather;  // 在 TaskBG 中写入, 在 ui_home 中读取
```

**要理解的概念**：
- 多个任务同时读写同一变量 → 数据竞争
- 解决方案：互斥锁(mutex) / 关中断 / 只在一个任务中访问
- 项目中 `g_weather` 目前无保护 — 一个潜在的改进点

**产出任务**：给 `g_weather` 加一个 `osMutexNew()` 保护，修改读写位置

---

## 支柱 3：LVGL v9.x 图形框架（第 5-6 周）

### 能力点 3.1：LVGL 移植 — 显示适配

**目标**：看懂 `lv_port_disp.c` 如何把 LVGL 画布映射到实际屏幕

**项目代码对照**：

```c
void lv_port_disp_init(void) {
    // 1. 创建 display 对象
    lv_display_t *disp = lv_display_create(LCD_WIDTH, LCD_HEIGHT);  // 128×160
    lv_display_set_flush_cb(disp, flush_cb);   // 注册刷新回调

    // 2. 分配帧缓冲 (单缓冲 20 行)
    void *buf1 = lv_malloc(LCD_WIDTH * 20 * sizeof(color_t));  // 128*20*2=5KB
    lv_display_set_buffers(disp, buf1, NULL, BUF_SIZE,
                           LV_DISPLAY_RENDER_MODE_PARTIAL);
    // buf2 = NULL → 单缓冲模式
}

// 刷新回调
static void flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map) {
    st7735_flush_direct(area->x1, area->y1, w, h, px_map);
    lv_display_flush_ready(disp);  // 通知 LVGL 可以发下一帧
}
```

**要理解的概念**：
- LVGL 不直接操作硬件，通过 `flush_cb` 回调写入物理屏
- 单缓冲（20 行局部缓冲）vs 双缓冲（全帧缓冲）— 本项目省 RAM 用局部
- `LV_DISPLAY_RENDER_MODE_PARTIAL` — LVGL 只渲染脏矩形区域
- `lv_display_flush_ready()` 必须调用，否则 LVGL 认为还在刷屏

**产出任务**：把单缓冲改成双缓冲（`buf2 = lv_malloc(BUF_SIZE)`），分析对刷屏流畅度的影响

---

### 能力点 3.2：LVGL 移植 — 输入适配

**目标**：看懂 `lv_port_indev.c` 如何把 FreeRTOS 队列中的按键事件喂给 LVGL

**项目代码对照**：

```c
void lv_port_indev_init(void) {
    lv_indev_t *indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_KEYPAD);  // 按键输入设备
    lv_indev_set_read_cb(indev, read_cb);
}

static void read_cb(lv_indev_t *indev, lv_indev_data_t *data) {
    btn_msg_t msg;
    if (osMessageQueueGet(QueueBtnEventsHandle, &msg, NULL, 0) == osOK) {
        switch ((button_id_t)msg.btn_id) {
            case BTN_UP:    data->key = LV_KEY_UP;    break;
            case BTN_DOWN:  data->key = LV_KEY_DOWN;  break;
            // ...
        }
        data->state = (msg.event == BTN_EVENT_RELEASE)
                     ? LV_INDEV_STATE_RELEASED
                     : LV_INDEV_STATE_PRESSED;
    }
}
```

**要理解的概念**：
- `LV_INDEV_TYPE_KEYPAD` — 按键导航输入类型（还有 `POINTER` / `ENCODER` 等）
- `read_cb` 被 LVGL 每个 tick 调用，数据驱动模式
- 消息队列 → `data->key` + `data->state` → LVGL 内部事件系统 → `LV_EVENT_KEY`

**产出任务**：添加一个 `LV_KEY_ESC` 映射（长按某键返回首页）

---

### 能力点 3.3：控件树与样式系统

**目标**：看懂表盘页面如何用 LVGL 控件构建 UI

**项目代码对照**：

```c
// ui_home.c — 表盘创建
lv_obj_t *scr = lv_obj_create(NULL);          // 创建屏幕 (根节点)
lv_obj_add_style(scr, ui_style_bg(), 0);      // 应用全局背景样式
lv_obj_add_event_cb(scr, on_key, LV_EVENT_KEY, NULL);  // 注册按键回调

// 时间标签
label_time = lv_label_create(scr);            // 在屏幕上创建标签
lv_obj_set_style_text_color(label_time, lv_color_hex(0x00F0FF), 0);
lv_obj_set_style_text_font(label_time, &lv_font_montserrat_32, 0);
lv_label_set_text(label_time, "--:--");
lv_obj_align(label_time, LV_ALIGN_CENTER, 0, -35);  // 居中偏上

// ui_styles.c — 全局样式工厂
void ui_styles_init(void) {
    lv_style_init(&style_bg);
    lv_style_set_bg_color(&style_bg, lv_color_hex(0x0B0C10));
    lv_style_set_bg_opa(&style_bg, LV_OPA_COVER);
    lv_style_set_text_color(&style_bg, lv_color_hex(0xE6E8EC));
}
```

**要理解的概念**：
- 控件树 = 对象树，`lv_obj_create(parent)` — `NULL` 是根屏幕
- 样式 = CSS 风格的属性集合，通过 `lv_obj_add_style()` 应用到控件
- 布局：`lv_obj_align()` 绝对定位 + `LV_ALIGN_CENTER` / `LV_ALIGN_BOTTOM_MID` 等
- 事件：`LV_EVENT_KEY` — 按键事件，`on_key` 回调中做页面切换

**产出任务**：在表盘上添加一个电池电量图标，用 `lv_obj` + `lv_style` 实现简单矩形指示

---

### 能力点 3.4：页面状态机 — 懒加载架构

**目标**：看懂项目最精妙的设计 — 7 页懒加载

**项目代码对照**：

```c
// ui_state_machine.h — 页面枚举 + 函数指针表
typedef struct {
    page_id_t   id;
    const char *name;
    lv_obj_t *(*create)(void);       // 创建 screen
    void (*enter)(lv_obj_t *scr);    // 进入时调用
    void (*update)(lv_obj_t *scr);   // 每 100ms 回调
} page_t;

// gui.c — 状态向量表 (函数指针数组)
const page_t g_page_table[PAGE_COUNT] = {
    [PAGE_HOME]  = { .create = home_create,  .enter = home_enter,  .update = home_update },
    [PAGE_MENU]  = { .create = menu_create,  .enter = menu_enter,  .update = menu_update },
    // ... 共 7 页
};

// ui_state_machine.c — 切换逻辑
void ui_switch_to(page_id_t target) {
    lv_obj_t *scr = p->create();        // 建新 screen
    lv_obj_delete(g_cur_screen);        // 删旧 screen
    lv_group_focus_obj(scr);            // 焦点到新 screen
    lv_scr_load(scr);                   // 切入
}

// gui_task — 每 100ms 调用当前页的 update
void gui_task(void *pvParameters) {
    for (;;) {
        lv_timer_handler();             // LVGL 内部定时器处理
        if (滴答 >= 100ms) {
            g_page_table[cur].update(lv_scr_act());  // 当前页更新
        }
        vTaskDelay(delay_ms);
    }
}
```

**要理解的概念**：
- 函数指针表 = 面向对象的多态（C 语言实现方式）
- 懒加载：切换页面时 `create`+`delete`，同时只存在一个 screen（省 RAM！）
- `update()` 每 100ms 被调用，做"增量刷新"（秒表走字、番茄钟倒计时）
- `lv_group` 焦点管理 — 确保按键事件路由到正确页面

**产出任务**：新增一个第 8 页 `PAGE_SETTINGS`，注册到向量表中，实现从菜单进入

---

### 能力点 3.5：项目中的高级控件 — 进度环与图标工厂

**目标**：看懂番茄钟的 Arc（进度环）和菜单的图标工厂

**项目代码对照**：

```c
// ui_pomodoro.c — 弧进度环
s_arc = lv_arc_create(scr);
lv_arc_set_range(s_arc, 0, POMO_SECONDS);    // 0~1500 (25分钟)
lv_arc_set_angles(s_arc, 0, 360);            // 起始/结束角度
lv_arc_set_rotation(s_arc, 270);             // 旋转到顶部起始
lv_obj_remove_flag(s_arc, LV_OBJ_FLAG_CLICKABLE);  // 不可交互

// 指示器样式
lv_obj_set_style_arc_color(s_arc, CLR_ARC_ACTIVE, LV_PART_INDICATOR);
lv_obj_set_style_arc_width(s_arc, 5, LV_PART_INDICATOR);

// ui_menu.c — 图标工厂 (用 LVGL 基础控件手绘图标)
// 例: 番茄图标 = 红色圆 + 绿色叶子
lv_obj_t *tomato = lv_obj_create(c);  // 容器
lv_obj_t *body = lv_obj_create(tomato);  // 红色圆
lv_obj_set_style_bg_color(body, lv_color_hex(0xFF3B30), LV_PART_MAIN);
lv_obj_set_style_radius(body, LV_RADIUS_CIRCLE, LV_PART_MAIN);  // 圆形
lv_obj_t *leaf = lv_obj_create(tomato);  // 绿色叶子
lv_obj_set_style_bg_color(leaf, lv_color_hex(0x34C759), LV_PART_MAIN);
lv_obj_set_style_radius(leaf, 3, LV_PART_MAIN);  // 圆角矩形
```

**要理解的概念**：
- `lv_arc` = 弧进度环，适合倒计时/进度指示
- `LV_PART_MAIN` vs `LV_PART_INDICATOR` vs `LV_PART_KNOB` — 部件样式分层
- LVGL 没有图片解码器（项目关闭了 PNG/JPEG），所以图标用基础控件手绘
- `lv_obj_remove_flag(s_arc, LV_OBJ_FLAG_CLICKABLE)` — 禁用交互，纯展示

**产出任务**：修改番茄钟的颜色方案，把温琥珀改成冷青色（参考秒表配色）

---

## 三、项目沙盘推演（可选挑战）

完成以上 12 个能力点后，你可以尝试以下实战任务，直接从项目源码入手：

### 初级（改配置）
- [ ] 修改 `app_config.h` 中的 `POMO_SECONDS`（25→15 分钟）
- [ ] 修改 `LCD_BRIGHTNESS_DEFAULT`（80→50）
- [ ] 修改 `BTN_LONG_MS`（500→300ms）

### 中级（加功能）
- [ ] 在表盘添加电池指示器（用 `lv_bar`）
- [ ] 给 `weather_bridge.c` 加互斥锁保护 `g_weather`
- [ ] 在秒表加圈数记录（lap time）

### 高级（改架构）
- [ ] 新增一个页面（如 `ui_compass.c`），注册到状态向量表
- [ ] 把单缓冲改成双缓冲，测量帧率变化
- [ ] 给 FreeRTOS 加 `xTaskGetTickCount()` 统计各任务 CPU 占用率

---

## 四、学习资源推荐

| 模块 | 文档 | 视频/书籍 |
|------|------|-----------|
| STM32 HAL | STM32F4xx HAL 文档 (STM 官网) | 正点原子/野火 HAL 库教程 |
| FreeRTOS | FreeRTOS.org 官方文档 | 《Mastering the FreeRTOS Real Time Kernel》 |
| LVGL v9 | docs.lvgl.io (v9.6) | LVGL 官方 examples |
| CMSIS-RTOS v2 | ARM CMSIS-RTOS v2 文档 | Keil CMSIS-RTOS2 Tutorial |
| ov-watch | docs/features/ 目录 | CLAUDE.md / HANDOFF.md |

---

## 五、文件清单（每一课对应读什么）

| 课 | 文件 | 重点读 |
|----|------|--------|
| HAL 1.1 | `Core/Src/main.c` 开头 → 外设初始化 | 初始化顺序 |
| HAL 1.2 | `Core/Src/main.c` MX_GPIO_Init | GPIO 配置 |
| HAL 1.3 | `Core/Src/main.c` MX_TIM2/MX_TIM3 | PSC, ARR, PWM |
| HAL 1.4 | `Core/Src/main.c` MX_SPI1 + Drivers/BSP/lcd/ | SPI 刷屏 |
| HAL 1.5 | `Core/Src/main.c` MX_I2C2/MX_RTC | I2C + RTC |
| FRT 2.1 | `Core/Src/main.c` 任务创建 + `freertos.c` 任务函数 | 任务生命周期 |
| FRT 2.2 | `freertos.c` + `App/tasks/tasks.h` | 队列操作 |
| FRT 2.3 | `freertos.c` TaskMotor + `App/ui/ui_motor.c` | 事件标志 |
| FRT 2.4 | `lv_conf.h` LV_USE_OS | 线程安全 |
| LVGL 3.1 | `lv_port_disp.c` | flush_cb |
| LVGL 3.2 | `lv_port_indev.c` | read_cb |
| LVGL 3.3 | `App/ui/ui_home.c` + `App/ui/ui_styles.c` | 控件+样式 |
| LVGL 3.4 | `Middleware/gui/gui.c` + `App/ui/ui_state_machine.c` | 状态机 |
| LVGL 3.5 | `App/ui/ui_pomodoro.c` + `App/ui/ui_menu.c` | Arс+图标工厂 |

---

> 📌 每完成一个能力点，回来看这个文件，在对应项前打 ✓
>
> 📌 遇到卡住的地方，把代码段贴出来问我，我会先诊断卡的类型（概念不清 / API 不熟 / 项目特有逻辑），再帮你拆解
