/**
 * ui_flashlight.c — 手电筒（SUB-FEAT-003）
 *
 * 绕过 LVGL：直接 st7735 全白 + TIM3 背光 100%。
 * LVGL screen 仅透明壳，用于按键事件。
 * 退出时恢复默认背光。
 */
#include "ui_flashlight.h"
#include "ui_state_machine.h"
#include "st7735.h"
#include "main.h"
#include "pin_config.h"
#include "app_config.h"

#define BL_MAX    LCD_BL_PERIOD                /* 999 = 100% */
#define BL_DEF    (LCD_BRIGHTNESS_DEFAULT * LCD_BL_PERIOD / 100)  /* ~80% */

#define WHITE 0xFFFF

extern TIM_HandleTypeDef htim3;

static void bl_raw(uint16_t duty)
{
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_3, duty);
}

static void on_delete(lv_event_t *e)
{
    (void)e;
    bl_raw(BL_DEF);
}

static void on_key(lv_event_t *e)
{
    (void)e;
    bl_raw(BL_DEF);
    ui_switch_to(PAGE_MENU);
}

lv_obj_t *flashlight_create(void)
{
    lv_obj_t *scr = lv_obj_create(NULL);
    /* 全白不透明 — 与 ST7735 直填匹配，LVGL 后续渲染无缝 */
    lv_obj_set_style_bg_color(scr, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_scrollbar_mode(scr, LV_SCROLLBAR_MODE_OFF);
    lv_obj_add_event_cb(scr, on_key, LV_EVENT_KEY, NULL);
    lv_obj_add_event_cb(scr, on_delete, LV_EVENT_DELETE, NULL);

    LOG("flashlight: create done");
    return scr;
}

void flashlight_enter(lv_obj_t *scr)
{
    (void)scr;
    /* 直接填白 ST7735 GRAM — 不经过 LVGL flush */;
    st7735_fill_screen(WHITE);
    st7735_flush();

    /* 背光拉到 100% */
    bl_raw(BL_MAX);
    LOG("flashlight: on");
}
