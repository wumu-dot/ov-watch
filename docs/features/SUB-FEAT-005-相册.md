# SUB-FEAT-005-相册

> **父 FEAT**：FEAT-20260702-002-UI架构与按键重构

## 0. 元数据
- **优先级**：P1(紧急)
- **预估耗时**：3 人时
- **当前状态**：🔴未开始
- **依赖**：FEAT-20260702-002 完成、`w25q64.h` 驱动、图片烧录工具

## 1. 目标
> 实现相册功能，全屏浏览 W25Q64 中存储的 3 张照片，支持循环翻页，退出时自动清理。

## 2. 按键功能

| 按键 | 功能 | 说明 |
|------|------|------|
| **PB6（上）** | 上一张 | 切换到上一张照片（循环：1→3→2→1） |
| **PB7（下）** | 下一张 | 切换到下一张照片（循环：1→2→3→1） |
| **PB8（左）** | 返回菜单 | 退出相册，回到图标菜单 |
| **PB9（右）** | 下一张 | 同 PB7 |

## 3. UI 显示

```
┌─────────────────────┐
│                     │
│                     │
│                     │
│    [ 照片全屏 ]     │  ← 128×160 全屏显示
│                     │
│                     │
│                     │
│   ◄ 1/3 ►          │  ← 页码（底部居中）
│                     │
│  PB6上一张 PB7下一张│  ← 底部提示
└─────────────────────┘
```

## 4. 数据定义

### 4.1 图片表（W25Q64 固定地址）

| 图片 | 地址 | 大小 | 说明 |
|------|------|------|------|
| photo1 | 0x00400000 | 40960 | 128×160×2 (RGB565) |
| photo2 | 0x0040A000 | 40960 | 地址偏移 40KB |
| photo3 | 0x00414000 | 40960 | 地址偏移 80KB |

```c
// img_loader.h
typedef struct {
    const char *name;
    uint32_t addr;      // W25Q64 起始地址
    uint32_t size;      // 图片大小 (固定 40960)
} img_entry_t;

static const img_entry_t s_img_table[] = {
    {"photo1", 0x00400000, 40960},
    {"photo2", 0x0040A000, 40960},
    {"photo3", 0x00414000, 40960},
    {NULL, 0, 0}
};
#define IMG_COUNT 3
```

## 5. 状态定义

```c
static uint8_t s_current_index = 0;        // 当前显示的照片索引 (0~2)
static uint8_t *s_img_buffer = NULL;       // 图片数据缓冲区
static lv_obj_t *s_page_label;             // 页码标签
```

## 6. 核心函数

```c
void ui_album_enter(void);                // 进入相册
void ui_album_exit(void);                 // 退出相册（释放内存）
void ui_album_key_handler(uint8_t key);   // 按键处理
void ui_album_show(uint8_t index);        // 显示指定照片
```

## 7. 核心逻辑

### 7.1 图片加载方式

**关键决策：绕过 LVGL，直接写 g_fb**

理由：
- LVGL 内存池仅 24KB，一张照片 40KB 放不下
- 相册是纯图片显示，不需要 LVGL 控件
- 直接写 `g_fb` 最快、最省内存

```c
// img_loader.c
int img_load(const char *name, uint8_t **out_data, uint32_t *out_size) {
    // 在图片表中查找
    for (int i = 0; s_img_table[i].name != NULL; i++) {
        if (strcmp(s_img_table[i].name, name) == 0) {
            *out_size = s_img_table[i].size;
            *out_data = malloc(s_img_table[i].size);
            if (*out_data == NULL) return -1;  // 内存不足
            
            // 从 W25Q64 读取
            w25q64_read(s_img_table[i].addr, *out_data, s_img_table[i].size);
            return 0;
        }
    }
    return -1;  // 未找到
}

void img_close(uint8_t *data) {
    if (data) {
        free(data);
    }
}
```

### 7.2 显示照片

```c
void ui_album_show(uint8_t index) {
    if (index >= IMG_COUNT) return;
    
    s_current_index = index;
    
    // 1. 从 W25Q64 读取照片数据
    const img_entry_t *entry = &s_img_table[index];
    uint8_t *buf = malloc(entry->size);
    if (buf == NULL) {
        // 内存不足，显示错误提示
        return;
    }
    w25q64_read(entry->addr, buf, entry->size);
    
    // 2. 直接写入 g_fb (st7735 帧缓冲)
    memcpy(g_fb, buf, entry->size);
    
    // 3. 刷新屏幕
    st7735_flush_direct(0, 0, 128, 160, g_fb);
    
    // 4. 释放缓冲区
    free(buf);
    
    // 5. 更新页码
    album_update_page_label();
}
```

### 7.3 按键处理

```c
void ui_album_key_handler(uint8_t key) {
    switch(key) {
        case KEY_UP:   // PB6: 上一张（循环）
            if (s_current_index == 0) {
                ui_album_show(IMG_COUNT - 1);
            } else {
                ui_album_show(s_current_index - 1);
            }
            break;
        case KEY_DOWN: // PB7: 下一张（循环）
        case KEY_RIGHT: // PB9: 下一张（同PB7）
            if (s_current_index >= IMG_COUNT - 1) {
                ui_album_show(0);
            } else {
                ui_album_show(s_current_index + 1);
            }
            break;
        case KEY_LEFT: // PB8: 返回菜单
            ui_album_exit();
            ui_switch_to(PAGE_MENU);
            break;
    }
}
```

## 8. 页面生命周期

### 8.1 进入相册

```c
void ui_album_enter(void) {
    // 清空屏幕
    lv_obj_clean(lv_scr_act());
    
    // 创建页码标签（覆盖在图片上方）
    lv_obj_t *scr = lv_scr_act();
    s_page_label = lv_label_create(scr);
    lv_obj_set_style_text_color(s_page_label, lv_color_white(), 0);
    lv_obj_set_style_bg_color(s_page_label, lv_color_hex(0x00000080), 0);  // 半透明背景
    lv_obj_align(s_page_label, LV_ALIGN_BOTTOM_MID, 0, -5);
    
    // 显示第一张照片
    ui_album_show(0);
}
```

### 8.2 退出相册

```c
void ui_album_exit(void) {
    s_current_index = 0;
    s_page_label = NULL;
    // LVGL 对象会在页面切换时自动清理
}
```

## 9. 页码更新

```c
void album_update_page_label(void) {
    if (s_page_label) {
        char buf[16];
        sprintf(buf, "◄ %d/%d ►", s_current_index + 1, IMG_COUNT);
        lv_label_set_text(s_page_label, buf);
    }
}
```

## 10. 图片烧录指南

### 10.1 准备工作
1. 准备 3 张图片，尺寸 **128×160**，格式 PNG/JPG
2. 使用 **LVGL 官方在线转换器**：https://lvgl.io/tools/imageconverter
3. 设置参数：
   - **Color format**：`RGB565`
   - **Output format**：`Binary (BIN)`
4. 下载转换后的 `.bin` 文件

### 10.2 烧录命令（使用 OpenOCD）

```bash
# 烧录 photo1.bin 到地址 0x00400000
openocd -f interface/stlink.cfg -f target/stm32f4x.cfg \
    -c "flash write_bank 0 0x00400000 photo1.bin"

# 烧录 photo2.bin 到地址 0x0040A000
openocd -f interface/stlink.cfg -f target/stm32f4x.cfg \
    -c "flash write_bank 0 0x0040A000 photo2.bin"

# 烧录 photo3.bin 到地址 0x00414000
openocd -f interface/stlink.cfg -f target/stm32f4x.cfg \
    -c "flash write_bank 0 0x00414000 photo3.bin"
```

### 10.3 备用烧录方式（使用 STM32CubeProgrammer）

```
STM32CubeProgrammer → Memory & File Edit → 
选择地址 0x00400000 → 加载 photo1.bin → Program
```

## 11. 验收标准

- [ ] 进入相册显示第 1 张照片，页码显示 "◄ 1/3 ►"
- [ ] PB6 切换到上一张（循环：1→3→2→1）
- [ ] PB7 切换到下一张（循环：1→2→3→1）
- [ ] PB9 同 PB7，下一张
- [ ] PB8 退出返回菜单
- [ ] 照片全屏显示，无花屏/撕裂
- [ ] 图片加载时无内存泄漏
- [ ] 页码背景半透明，可看清照片

---