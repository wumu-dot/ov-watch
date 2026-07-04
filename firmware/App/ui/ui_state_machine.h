/**
 * ui_state_machine.h — 页面状态机
 *
 * 懒加载方案：7 页只存创建函数指针，切换时新建screen、销毁旧screen。
 * 同时只占 1 个 screen（~2KB），节省 LVGL heap。
 */
#ifndef UI_STATE_MACHINE_H
#define UI_STATE_MACHINE_H

#include "lvgl.h"

typedef enum {
    PAGE_HOME       = 0,
    PAGE_MENU       = 1,
    PAGE_ALBUM      = 2,
    PAGE_STOPWATCH  = 3,
    PAGE_FLASHLIGHT = 4,
    PAGE_MOTOR      = 5,
    PAGE_POMODORO   = 6,
    PAGE_COUNT
} page_id_t;

typedef struct {
    page_id_t   id;
    const char *name;
    lv_obj_t *(*create)(void);       /* 创建 screen + 控件，每次切换新建 */
    void (*enter)(lv_obj_t *scr);    /* create 后立即调用 */
    void (*update)(lv_obj_t *scr);   /* gui_task 每 100ms 调用 */
} page_t;

/* 核心接口 */
void      ui_switch_to(page_id_t target);
page_id_t ui_current_page(void);

/* 向量表 — gui.c 填充 */
extern const page_t g_page_table[PAGE_COUNT];

#endif
