# SUB-FEAT-003-手电筒

> **父 FEAT**：FEAT-20260702-002-UI架构与按键重构

## 0. 元数据
- **优先级**：P1(紧急)
- **预估耗时**：1 人时
- **当前状态**：🔴未开始
- **依赖**：FEAT-20260702-002 完成

## 1. 目标
> 实现手电筒功能，屏幕全亮/全暗切换，退出时自动关闭。

## 2. 按键功能

| 按键 | 功能 | 说明 |
|------|------|------|
| **PB6（上）** | 切换 ON/OFF | 全亮 ↔ 全暗 |
| **PB8（左）** | 返回菜单 | 退出 + 自动关闭 |
| **PB9（右）** | 切换 ON/OFF | 同 PB6 |

## 3. UI 显示

```
┌─────────────────────┐
│  🔦 手电筒          │  ← 标题（左上）
│                     │
│                     │
│      🔦 ON          │  ← 大号状态（32pt）
│                     │
│                     │
│                     │
│  PB6切换 PB8返回    │  ← 底部提示
└─────────────────────┘
```

## 4. 状态定义

```c
static bool s_flashlight_on = false;
static lv_obj_t *s_status_label;
```

## 5. 核心函数

```c
void ui_flashlight_enter(void);               // 进入页面
void ui_flashlight_exit(void);                // 退出页面（关闭）
void ui_flashlight_key_handler(uint8_t key);  // 按键处理
```

## 6. 核心逻辑

### 6.1 开关控制

```c
void flashlight_set(bool on) {
    s_flashlight_on = on;
    
    // 直接操作 g_fb，绕过 LVGL
    if (on) {
        memset(g_fb, 0xFF, 128 * 160 * 2);   // 全屏白色 (RGB565)
    } else {
        memset(g_fb, 0x00, 128 * 160 * 2);   // 全屏黑色
    }
    st7735_flush_direct(0, 0, 128, 160, g_fb);
    
    flashlight_update_display();
}
```

### 6.2 按键处理

```c
void ui_flashlight_key_handler(uint8_t key) {
    switch(key) {
        case KEY_UP:   // PB6: 切换
        case KEY_RIGHT: // PB9: 切换
            flashlight_set(!s_flashlight_on);
            break;
        case KEY_LEFT: // PB8: 返回菜单（自动关闭）
            flashlight_set(false);
            ui_switch_to(PAGE_MENU);
            break;
    }
}
```

## 7. 显示更新

```c
void flashlight_update_display(void) {
    char buf[32];
    sprintf(buf, "🔦 %s", s_flashlight_on ? "ON" : "OFF");
    lv_label_set_text(s_status_label, buf);
}
```

## 8. 验收标准

- [ ] 进入手电筒显示 "🔦 OFF"，屏幕正常显示（不白屏）
- [ ] PB6 切换 ON，屏幕全白，状态显示 "🔦 ON"
- [ ] PB6 再切换 OFF，屏幕恢复正常，状态显示 "🔦 OFF"
- [ ] PB9 同样切换 ON/OFF
- [ ] PB8 退出返回菜单，屏幕恢复正常（OFF状态）

## 9. 执行日志
| 时间 | 阶段 | 角色 | 摘要 | 遇阻 |
|------|------|------|------|------|
| | | | | |
---

## 下一个先完成电机控制功能。