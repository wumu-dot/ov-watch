/**
 * gui.c — LVGL GUI 核心调度器 + 7 页状态向量表
 *
 * 懒加载：ui_switch_to() 创建新 screen 并删除旧 screen。
 * gui_task() 每 100ms 调当前页 update()。
 */

#include "gui.h"
#include "FreeRTOS.h"
#include "task.h"
#include "lv_port_disp.h"
#include "lv_port_indev.h"
#include "ui_home.h"
#include "ui_menu.h"
#include "ui_pomodoro.h"
#include "ui_stopwatch.h"
#include "ui_flashlight.h"
#include "ui_motor.h"
#include "ui_album.h"
#include "ui_styles.h"
#include "app_config.h"
#include "main.h"
#include "st7735.h"

/* ════════════════════════════════════════
   状态向量表 — 只存函数指针，无 screen 实例
   ════════════════════════════════════════ */
const page_t g_page_table[PAGE_COUNT] = {
    [PAGE_HOME]       = { PAGE_HOME,       "Home",       home_create,      home_enter,      home_update },
    [PAGE_MENU]       = { PAGE_MENU,       "Menu",       menu_create,      menu_enter,      menu_update },
    [PAGE_ALBUM]      = { PAGE_ALBUM,      "Album",      album_create,     NULL,            album_update },
    [PAGE_STOPWATCH]  = { PAGE_STOPWATCH,  "Stopwatch",  stopwatch_create,  stopwatch_enter,  stopwatch_update },
    [PAGE_FLASHLIGHT] = { PAGE_FLASHLIGHT, "Flashlight", flashlight_create, flashlight_enter, NULL },
    [PAGE_MOTOR]      = { PAGE_MOTOR,      "Motor",      motor_create,     motor_enter,     motor_update },
    [PAGE_POMODORO]   = { PAGE_POMODORO,   "Pomodoro",   pomodoro_create,  pomodoro_enter,  pomodoro_update },
};

/* ════════════════════════════════════════
   gui_init()
   ════════════════════════════════════════ */
void gui_init(void)
{
    LOG("GUI: init start");
    lv_init();
    lv_tick_set_cb(HAL_GetTick);
    lv_port_disp_init();
    lv_port_indev_init();
    ui_styles_init();

    /* 清屏 — 覆盖上电残留 */
    st7735_fill_screen(COLOR_BLACK);
    st7735_flush();

    /* 加载首页（表盘） */
    lv_obj_t *home = home_create();
    if (home) {
        lv_group_t *g = lv_group_get_default();
        if (!g) { g = lv_group_create(); lv_group_set_default(g); }
        lv_group_add_obj(g, home);
        lv_group_focus_obj(home);
        lv_scr_load(home);
        home_enter(home);

        /* indev 绑 group */
        lv_indev_t *indev = lv_indev_get_next(NULL);
        while (indev) {
            if (lv_indev_get_type(indev) == LV_INDEV_TYPE_KEYPAD)
                lv_indev_set_group(indev, g);
            indev = lv_indev_get_next(indev);
        }
    }

    lv_mem_monitor_t mon;
    lv_mem_monitor(&mon);
    LOG("GUI: init done, heap free=%lu/%lu",
        (unsigned long)mon.free_size, (unsigned long)mon.total_size);
}

/* ════════════════════════════════════════
   gui_task()
   ════════════════════════════════════════ */
void gui_task(void *pvParameters)
{
    (void)pvParameters;
    TickType_t last = xTaskGetTickCount();

    for (;;) {
        uint32_t delay_ms = lv_timer_handler();

        /* 每 100ms 调当前页 update */
        TickType_t now = xTaskGetTickCount();
        if ((now - last) >= pdMS_TO_TICKS(100)) {
            last = now;
            page_id_t cur = ui_current_page();
            if (g_page_table[cur].update)
                g_page_table[cur].update(lv_scr_act());
        }

        if (delay_ms == LV_NO_TIMER_READY) delay_ms = 10;
        if (delay_ms > 10) delay_ms = 10;
        vTaskDelay(pdMS_TO_TICKS(delay_ms));
    }
}
