
## 当前：SUB-FEAT-002-秒表

```markdown
# SUB-FEAT-002-秒表

> **父 FEAT**：FEAT-20260702-002-UI架构与按键重构

## 0. 元数据
- **优先级**：P1(紧急)
- **预估耗时**：2 人时
- **当前状态**：🔴未开始
- **依赖**：FEAT-20260702-002 完成、TIM2 1ms 中断

## 1. 目标
> 实现秒表功能，正计时（分:秒.十分之一秒），支持开始/暂停/清零，退出自动归零。

## 2. 按键功能

| 按键 | 功能 | 说明 |
|------|------|------|
| **PB6（上）** | 开始 / 继续 | 停止/暂停态 → 运行态 |
| **PB7（下）** | 暂停 | 运行态 → 暂停态 |
| **PB8（左）** | 返回菜单 | 退出 + 自动归零 |
| **PB9（右）** | 清零 | 运行中 → 暂停+归零；停止/暂停 → 归零 |

## 3. UI 显示

```
┌─────────────────────┐
│  ⏱️ 秒表            │  ← 标题（左上）
│                     │
│                     │
│     00:00.0         │  ← 大号时间（32pt）
│                     │
│   ● 已就绪          │  ← 状态：已就绪/运行中/已暂停
│                     │
│  PB6开始 PB7暂停    │  ← 底部提示
│  PB9清零 PB8返回    │
└─────────────────────┘
```

## 4. 状态定义

```c
typedef enum {
    STOPWATCH_STOPPED,   // 已就绪 (00:00.0)
    STOPWATCH_RUNNING,   // 运行中
    STOPWATCH_PAUSED     // 已暂停
} sw_state_t;

static uint32_t s_elapsed_ms = 0;        // 累计毫秒
static sw_state_t s_state = STOPWATCH_STOPPED;
static lv_obj_t *s_time_label;
static lv_obj_t *s_status_label;
```

## 5. 核心函数

```c
void ui_stopwatch_enter(void);               // 进入页面
void ui_stopwatch_exit(void);                // 退出页面（归零）
void ui_stopwatch_tick(void);                // 1ms 定时器回调
void ui_stopwatch_key_handler(uint8_t key);  // 按键处理
```

## 6. 核心逻辑

### 6.1 计时更新 (TIM2 中断中调用, 1ms)

```c
void ui_stopwatch_tick(void) {
    if (s_state == STOPWATCH_RUNNING) {
        s_elapsed_ms++;
        // 每 100ms 更新一次显示（避免频繁刷新）
        if (s_elapsed_ms % 100 == 0) {
            ui_stopwatch_update_display();
        }
    }
}
```

### 6.2 格式化显示

```c
void ui_stopwatch_format_time(char *buf, uint32_t ms) {
    uint8_t minutes = ms / 60000;
    uint8_t seconds = (ms % 60000) / 1000;
    uint8_t tenths = (ms % 1000) / 100;
    sprintf(buf, "%02d:%02d.%01d", minutes, seconds, tenths);
}
```

### 6.3 按键处理

```c
void ui_stopwatch_key_handler(uint8_t key) {
    switch(key) {
        case KEY_UP:   // PB6: 开始/继续
            if (s_state == STOPWATCH_STOPPED || s_state == STOPWATCH_PAUSED) {
                s_state = STOPWATCH_RUNNING;
                ui_stopwatch_update_display();
            }
            break;
        case KEY_DOWN: // PB7: 暂停
            if (s_state == STOPWATCH_RUNNING) {
                s_state = STOPWATCH_PAUSED;
                ui_stopwatch_update_display();
            }
            break;
        case KEY_RIGHT: // PB9: 清零
            s_elapsed_ms = 0;
            s_state = STOPWATCH_STOPPED;
            ui_stopwatch_update_display();
            break;
        case KEY_LEFT: // PB8: 返回菜单（自动归零）
            s_elapsed_ms = 0;
            s_state = STOPWATCH_STOPPED;
            ui_switch_to(PAGE_MENU);
            break;
    }
}
```

## 7. 显示更新

```c
void ui_stopwatch_update_display(void) {
    char buf[16];
    ui_stopwatch_format_time(buf, s_elapsed_ms);
    lv_label_set_text(s_time_label, buf);
    
    const char *status = "";
    switch(s_state) {
        case STOPWATCH_STOPPED: status = "● 已就绪"; break;
        case STOPWATCH_RUNNING: status = "● 运行中"; break;
        case STOPWATCH_PAUSED:  status = "● 已暂停"; break;
    }
    lv_label_set_text(s_status_label, status);
}
```

## 8. 验收标准

- [ ] 进入秒表显示 00:00.0，"● 已就绪"
- [ ] PB6 开始计时，数字递增，状态变为 "● 运行中"
- [ ] PB7 暂停计时，数字停止，状态变为 "● 已暂停"
- [ ] PB6 继续计时
- [ ] PB9 清零归零，状态变为 "● 已就绪"
- [ ] PB8 退出返回菜单，自动归零
- [ ] 计时精度：±10ms（100ms 更新一次）
- [ ] 最大计时：99分59.9秒后归零继续
```

---

下一个（手电筒）。🚀