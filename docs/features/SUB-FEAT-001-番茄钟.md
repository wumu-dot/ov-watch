好的！按顺序发，你说了“继续”我再发下一个。相册放在最后。

---

## 第一个：SUB-FEAT-001-番茄钟（先发）

# SUB-FEAT-001-番茄钟

> **父 FEAT**：FEAT-20260702-002-UI架构与按键重构

## 0. 元数据
- **优先级**：P1(紧急)
- **预估耗时**：3 人时
- **当前状态**：🔴未开始
- **依赖**：FEAT-20260702-002 完成、TIM2 1ms 中断

## 1. 目标
> 实现番茄钟功能，25分钟倒计时，支持开始/暂停/重置，归零时屏幕闪烁 + 电机振动提醒。

## 2. 按键功能

| 按键 | 功能 | 说明 |
|------|------|------|
| **PB6（上）** | 开始 / 继续 | 停止/暂停态 → 运行态 |
| **PB7（下）** | 暂停 | 运行态 → 暂停态 |
| **PB8（左）** | 返回菜单 | 重置到25:00 + 退出 |
| **PB9（右）** | 重置 | 回到25:00，停止态 |

## 3. UI 显示

```
┌─────────────────────┐
│  🍅 番茄钟          │  ← 标题（左上）
│                     │
│                     │
│     24:30           │  ← 大号倒计时（32pt）
│                     │
│   ● 专注中          │  ← 状态：已就绪/专注中/已暂停/已完成
│                     │
│  PB6开始 PB7暂停    │  ← 底部提示
│  PB9重置 PB8返回    │
└─────────────────────┘
```

## 4. 状态定义

```c
typedef enum {
    POMO_STOPPED,      // 已就绪 (25:00)
    POMO_RUNNING,      // 专注中 (倒计时)
    POMO_PAUSED,       // 已暂停
    POMO_COMPLETED     // 已完成 (00:00)
} pomo_state_t;

static uint16_t s_remaining_sec = 25 * 60;  // 剩余秒数
static pomo_state_t s_state = POMO_STOPPED;
static uint8_t s_alert_step = 0;            // 闪烁步数 (0~3)
static uint8_t s_alert_timer = 0;           // 闪烁计时器
static uint8_t s_alert_active = 0;          // 提醒模式标志
```

## 5. 核心函数

```c
void ui_pomodoro_enter(void);               // 进入页面
void ui_pomodoro_exit(void);                // 退出页面（重置）
void ui_pomodoro_tick(void);                // 1ms 定时器回调
void ui_pomodoro_key_handler(uint8_t key);  // 按键处理
```

## 6. 核心逻辑

### 6.1 倒计时更新 (TIM2 中断中调用, 1ms)

```c
void ui_pomodoro_tick(void) {
    // 提醒模式：处理闪烁
    if (s_alert_active) {
        s_alert_timer++;
        if (s_alert_timer >= 300) {  // 300ms 切换一次
            s_alert_timer = 0;
            s_alert_step++;
            if (s_alert_step <= 3) {
                // 闪烁：交替黑白
                if (s_alert_step % 2 == 1) {
                    lv_obj_set_style_bg_color(lv_scr_act(), lv_color_white(), 0);
                } else {
                    lv_obj_set_style_bg_color(lv_scr_act(), lv_color_black(), 0);
                }
                // 振动
                motor_vibrate_once();
            } else {
                // 闪烁结束，停留在 00:00
                s_alert_active = 0;
                s_state = POMO_COMPLETED;
                ui_pomodoro_update_display();
            }
        }
        return;
    }

    // 正常运行：每秒减1
    if (s_state == POMO_RUNNING) {
        static uint16_t tick_counter = 0;
        tick_counter++;
        if (tick_counter >= 1000) {
            tick_counter = 0;
            if (s_remaining_sec > 0) {
                s_remaining_sec--;
                ui_pomodoro_update_display();
                if (s_remaining_sec == 0) {
                    // 归零 → 触发提醒
                    s_state = POMO_STOPPED;
                    s_alert_active = 1;
                    s_alert_step = 0;
                    s_alert_timer = 0;
                    ui_pomodoro_show_alert();
                }
            }
        }
    }
}
```

### 6.2 按键处理

```c
void ui_pomodoro_key_handler(uint8_t key) {
    // 提醒模式下：任意键停止提醒，回到停止态
    if (s_alert_active) {
        s_alert_active = 0;
        s_state = POMO_STOPPED;
        s_remaining_sec = 25 * 60;
        ui_pomodoro_update_display();
        return;
    }

    switch(key) {
        case KEY_UP:   // PB6: 开始/继续
            if (s_state == POMO_STOPPED || s_state == POMO_PAUSED) {
                s_state = POMO_RUNNING;
                ui_pomodoro_update_display();
            }
            break;
        case KEY_DOWN: // PB7: 暂停
            if (s_state == POMO_RUNNING) {
                s_state = POMO_PAUSED;
                ui_pomodoro_update_display();
            }
            break;
        case KEY_RIGHT: // PB9: 重置
            s_remaining_sec = 25 * 60;
            s_state = POMO_STOPPED;
            ui_pomodoro_update_display();
            break;
        case KEY_LEFT: // PB8: 返回菜单
            s_remaining_sec = 25 * 60;
            s_state = POMO_STOPPED;
            s_alert_active = 0;
            ui_switch_to(PAGE_MENU);
            break;
    }
}
```

### 6.3 提醒显示

```c
void ui_pomodoro_show_alert(void) {
    // 清空屏幕，显示 "⏰ 时间到！"
    lv_obj_clean(lv_scr_act());
    lv_obj_t *label = lv_label_create(lv_scr_act());
    lv_label_set_text(label, "⏰\n时间到！");
    lv_obj_set_style_text_font(label, &lv_font_montserrat_32, 0);
    lv_obj_set_style_text_color(label, lv_color_white(), 0);
    lv_obj_center(label);
    
    // 底部提示
    lv_obj_t *hint = lv_label_create(lv_scr_act());
    lv_label_set_text(hint, "按任意键继续");
    lv_obj_set_style_text_font(hint, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(hint, lv_color_hex(0x888888), 0);
    lv_obj_align(hint, LV_ALIGN_BOTTOM_MID, 0, -20);
}
```

## 7. 显示更新

```c
void ui_pomodoro_update_display(void) {
    // 更新倒计时数字
    uint8_t minutes = s_remaining_sec / 60;
    uint8_t seconds = s_remaining_sec % 60;
    char buf[16];
    sprintf(buf, "%02d:%02d", minutes, seconds);
    lv_label_set_text(s_time_label, buf);
    
    // 更新状态文字
    const char *status = "";
    switch(s_state) {
        case POMO_STOPPED:   status = "● 已就绪"; break;
        case POMO_RUNNING:   status = "● 专注中"; break;
        case POMO_PAUSED:    status = "● 已暂停"; break;
        case POMO_COMPLETED: status = "✅ 完成！"; break;
    }
    lv_label_set_text(s_status_label, status);
}
```

## 8. 电机振动

```c
void motor_vibrate_once(void) {
    a4988_move_steps(3, DIR_CW);
    delay_ms(20);
    a4988_move_steps(3, DIR_CCW);
}
```

## 9. 验收标准

- [ ] 进入番茄钟显示 25:00，"● 已就绪"
- [ ] PB6 开始倒计时，状态变为 "● 专注中"
- [ ] PB7 暂停倒计时，状态变为 "● 已暂停"
- [ ] PB6 继续倒计时
- [ ] PB9 重置到 25:00，"● 已就绪"
- [ ] 归零时屏幕闪烁 3 次 + 电机振动 3 次
- [ ] 闪烁后显示 "⏰ 时间到！"
- [ ] 任意键停止提醒，回到 25:00
- [ ] PB8 退出返回菜单，自动重置

---

以上是**番茄钟**的完整实现方案。下一个秒表功能。