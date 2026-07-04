# SUB-FEAT-004-电机控制

> **父 FEAT**：FEAT-20260702-002-UI架构与按键重构

## 0. 元数据
- **优先级**：P1(紧急)
- **预估耗时**：2 人时
- **当前状态**：🔴未开始
- **依赖**：FEAT-20260702-002 完成、`a4988.h` 电机驱动

## 1. 目标
> 实现电机控制功能，手动正转/反转/归零，实时显示当前角度（0°~359°），支持长按连续转动。

## 2. 按键功能

| 按键 | 操作 | 功能 | 说明 |
|------|------|------|------|
| **PB6（上）** | 短按 | 正转 1° | 顺时针转动 1° |
| | 长按 (>500ms) | 持续正转 | 按住不放持续正转（每100ms转1°） |
| **PB7（下）** | 短按 | 反转 1° | 逆时针转动 1° |
| | 长按 (>500ms) | 持续反转 | 按住不放持续反转（每100ms转1°） |
| **PB8（左）** | — | 返回菜单 | 退出电机控制 |
| **PB9（右）** | — | 归零 | 回到 0° 位置 |

## 3. UI 显示

```
┌─────────────────────┐
│  ⚙️ 电机控制        │  ← 标题（左上）
│                     │
│                     │
│      45°            │  ← 大号角度（32pt）
│                     │
│  ▲ 正转  ▼ 反转    │  ← 操作提示
│  ● 归零             │
│                     │
│  PB6正转 PB7反转    │  ← 底部提示
│  PB9归零 PB8返回    │
└─────────────────────┘
```

## 4. 状态定义

```c
static int32_t s_current_angle = 0;    // 当前角度 (0~359)
static uint8_t s_long_press_timer = 0; // 长按计时器
static uint8_t s_long_press_step = 0;  // 长按持续转动步数
static uint8_t s_long_press_dir = 0;   // 长按方向: 1=正转, 2=反转
static lv_obj_t *s_angle_label;
```

## 5. 核心函数

```c
void ui_motor_enter(void);                // 进入页面
void ui_motor_exit(void);                 // 退出页面
void ui_motor_tick(void);                 // 1ms 定时器回调（长按检测）
void ui_motor_key_handler(uint8_t key);   // 按键处理
```

## 6. 核心逻辑

### 6.1 角度控制

```c
void motor_set_angle(int32_t angle) {
    // 角度取模 0~359
    s_current_angle = angle % 360;
    if (s_current_angle < 0) s_current_angle += 360;
    
    // 驱动电机转动到目标角度
    a4988_move_to(s_current_angle);
    
    motor_update_display();
}

void motor_rotate(int32_t delta) {
    motor_set_angle(s_current_angle + delta);
}
```

### 6.2 按键处理（含长按）

```c
void ui_motor_key_handler(uint8_t key) {
    switch(key) {
        case KEY_UP:   // PB6: 正转
            s_long_press_dir = 1;
            s_long_press_timer = 0;
            s_long_press_step = 0;
            motor_rotate(1);  // 立即转1°
            break;
        case KEY_DOWN: // PB7: 反转
            s_long_press_dir = 2;
            s_long_press_timer = 0;
            s_long_press_step = 0;
            motor_rotate(-1); // 立即转1°
            break;
        case KEY_RIGHT: // PB9: 归零
            s_long_press_dir = 0;
            s_long_press_timer = 0;
            motor_set_angle(0);
            break;
        case KEY_LEFT: // PB8: 返回菜单
            s_long_press_dir = 0;
            s_long_press_timer = 0;
            ui_switch_to(PAGE_MENU);
            break;
    }
}
```

### 6.3 长按检测 (TIM2 中断中调用, 1ms)

```c
void ui_motor_tick(void) {
    if (s_long_press_dir != 0) {
        s_long_press_timer++;
        if (s_long_press_timer >= 500) {  // 500ms 后开始连续转动
            s_long_press_step++;
            if (s_long_press_step >= 100) { // 每100ms转1°
                s_long_press_step = 0;
                if (s_long_press_dir == 1) {
                    motor_rotate(1);
                } else if (s_long_press_dir == 2) {
                    motor_rotate(-1);
                }
            }
        }
    }
}
```

> **注意**：按键释放时需要在 `lv_port_indev.c` 或按键驱动中通知 `ui_motor_key_release()`，清空 `s_long_press_dir = 0`。

### 6.4 按键释放处理

```c
// 在 lv_port_indev.c 或 ui_motor.c 中
void ui_motor_key_release(uint8_t key) {
    if (key == KEY_UP || key == KEY_DOWN) {
        s_long_press_dir = 0;
        s_long_press_timer = 0;
        s_long_press_step = 0;
    }
}
```

## 7. 显示更新

```c
void motor_update_display(void) {
    char buf[16];
    sprintf(buf, "%d°", s_current_angle);
    lv_label_set_text(s_angle_label, buf);
}
```

## 8. 验收标准

- [ ] 进入电机控制显示当前角度（初始 0°）
- [ ] PB6 短按正转 1°，角度 +1
- [ ] PB7 短按反转 1°，角度 -1
- [ ] PB6 长按 (>500ms) 持续正转，每100ms转1°
- [ ] PB7 长按 (>500ms) 持续反转，每100ms转1°
- [ ] PB9 归零，角度回到 0°
- [ ] 角度范围 0°~359°，超出自动取模
- [ ] PB8 退出返回菜单

---

最后一个（相册）。🚀