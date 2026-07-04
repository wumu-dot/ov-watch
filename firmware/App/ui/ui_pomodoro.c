/**
 * ui_pomodoro.c — 番茄钟（专注学习版）
 *
 * 布局（128×160）：
 *   - 88px 圆形进度环居中偏上
 *   - MM:SS 32pt 居中于环内
 *   - 状态小字 14pt 环下方
 *   - 无标题、无图标、无按键提示
 *
 * 配色：暗底 + 温琥珀调，比菜单/表盘更安静
 */
#include "ui_pomodoro.h"
#include "ui_state_machine.h"
#include "ui_styles.h"
#include "a4988.h"
#include "app_config.h"

typedef enum { S_STOPPED, S_RUNNING, S_PAUSED, S_ALERT } state_t;
#define POMO_SECONDS (25 * 60)

static state_t   s_state;
static uint16_t  s_remaining;
static uint32_t  s_last_tick;
static uint8_t   s_alert_cnt;
static uint32_t  s_alert_tick;
static lv_obj_t *s_arc;
static lv_obj_t *s_label_time;
static lv_obj_t *s_label_status;

/* ── 颜色 ── */
#define CLR_ARC_ACTIVE   lv_color_hex(0xD4884C)  /* 温琥珀 */
#define CLR_ARC_DIM      lv_color_hex(0x4A3830)  /* 暗琥珀 */
#define CLR_ARC_TRACK    lv_color_hex(0x151820)  /* 轨道路 */
#define CLR_TIME         lv_color_hex(0xFFFFFF)  /* 纯白 */
#define CLR_TIME_ALERT   lv_color_hex(0xE05545)  /* 柔红（仅 ALERT） */
#define CLR_STATUS       lv_color_hex(0x6A5E50)  /* 暗暖灰 */
#define CLR_STATUS_ON    lv_color_hex(0xC89870)  /* 亮琥珀（RUNNING） */

static void update_display(void)
{
    uint8_t m = s_remaining / 60;
    uint8_t se = s_remaining % 60;
    lv_label_set_text_fmt(s_label_time, "%02d:%02d", m, se);
    lv_arc_set_value(s_arc, s_remaining);

    const char *st = "";
    lv_color_t arc_c, time_c, st_c;
    switch (s_state) {
    case S_STOPPED:
        st = "ready";    arc_c = CLR_ARC_ACTIVE; time_c = CLR_TIME;       st_c = CLR_STATUS;    break;
    case S_RUNNING:
        st = "focusing"; arc_c = CLR_ARC_ACTIVE; time_c = CLR_TIME;       st_c = CLR_STATUS_ON; break;
    case S_PAUSED:
        st = "paused";   arc_c = CLR_ARC_DIM;    time_c = CLR_STATUS;     st_c = CLR_STATUS;    break;
    case S_ALERT:
        st = "done";     arc_c = CLR_TIME_ALERT; time_c = CLR_TIME_ALERT; st_c = CLR_TIME_ALERT; break;
    default:             arc_c = CLR_ARC_ACTIVE; time_c = CLR_TIME;       st_c = CLR_STATUS;    break;
    }
    lv_obj_set_style_arc_color(s_arc, arc_c, LV_PART_INDICATOR);
    lv_obj_set_style_text_color(s_label_time, time_c, 0);
    lv_label_set_text(s_label_status, st);
    lv_obj_set_style_text_color(s_label_status, st_c, 0);
}

static void start_alert(void)
{
    s_state = S_ALERT;
    s_alert_cnt = 0;
    s_alert_tick = HAL_GetTick();
    update_display();
}

/* ── 按键 ── */
static void on_key(lv_event_t *e)
{
    uint32_t k = lv_indev_get_key(lv_indev_active());
    (void)e;

    if (s_state == S_ALERT) {
        s_remaining = POMO_SECONDS;
        s_state = S_STOPPED;
        update_display();
        return;
    }

    switch (k) {
    case LV_KEY_UP:
        if (s_state == S_STOPPED || s_state == S_PAUSED) {
            s_state = S_RUNNING;
            s_last_tick = HAL_GetTick();
            update_display();
        }
        break;
    case LV_KEY_DOWN:
        if (s_state == S_RUNNING) {
            s_state = S_PAUSED;
            update_display();
        }
        break;
    case LV_KEY_RIGHT:
        s_remaining = POMO_SECONDS;
        s_state = S_STOPPED;
        update_display();
        break;
    case LV_KEY_LEFT:
        s_remaining = POMO_SECONDS;
        s_state = S_STOPPED;
        ui_switch_to(PAGE_MENU);
        break;
    }
}

/* ── 创建 ── */
lv_obj_t *pomodoro_create(void)
{
    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_add_style(scr, ui_style_bg(), 0);
    lv_obj_set_scrollbar_mode(scr, LV_SCROLLBAR_MODE_OFF);
    lv_obj_add_event_cb(scr, on_key, LV_EVENT_KEY, NULL);

    /* 进度环 110×110 */
    s_arc = lv_arc_create(scr);
    lv_obj_set_size(s_arc, 110, 110);
    lv_obj_align(s_arc, LV_ALIGN_CENTER, 0, -4);
    lv_arc_set_range(s_arc, 0, POMO_SECONDS);
    lv_arc_set_value(s_arc, POMO_SECONDS);
    lv_arc_set_mode(s_arc, LV_ARC_MODE_NORMAL);
    lv_arc_set_angles(s_arc, 0, 360);
    lv_arc_set_bg_angles(s_arc, 0, 360);
    lv_arc_set_rotation(s_arc, 270);
    lv_obj_remove_flag(s_arc, LV_OBJ_FLAG_CLICKABLE);

    lv_obj_set_style_arc_color(s_arc, CLR_ARC_ACTIVE, LV_PART_INDICATOR);
    lv_obj_set_style_arc_width(s_arc, 5, LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(s_arc, true, LV_PART_INDICATOR);

    lv_obj_set_style_arc_color(s_arc, CLR_ARC_TRACK, LV_PART_MAIN);
    lv_obj_set_style_arc_width(s_arc, 5, LV_PART_MAIN);
    lv_obj_set_style_arc_rounded(s_arc, true, LV_PART_MAIN);

    lv_obj_set_style_bg_opa(s_arc, LV_OPA_TRANSP, LV_PART_KNOB);
    lv_obj_set_style_pad_all(s_arc, 0, LV_PART_KNOB);

    /* 倒计时 */
    s_label_time = lv_label_create(scr);
    lv_obj_set_style_text_color(s_label_time, CLR_TIME, 0);
    lv_obj_set_style_text_font(s_label_time, &lv_font_montserrat_24, 0);
    lv_label_set_text(s_label_time, "25:00");
    lv_obj_align(s_label_time, LV_ALIGN_CENTER, 0, -4);

    /* 状态 */
    s_label_status = lv_label_create(scr);
    lv_obj_set_style_text_color(s_label_status, CLR_STATUS, 0);
    lv_obj_set_style_text_font(s_label_status, &lv_font_montserrat_14, 0);
    lv_label_set_text(s_label_status, "ready");
    lv_obj_align(s_label_status, LV_ALIGN_CENTER, 0, 24);

    LOG("pomodoro: create done");
    return scr;
}

void pomodoro_enter(lv_obj_t *scr)
{
    (void)scr;
    s_remaining = POMO_SECONDS;
    s_state     = S_STOPPED;
    s_last_tick = 0;
    update_display();
}

void pomodoro_update(lv_obj_t *scr)
{
    (void)scr;

    if (s_state == S_ALERT) {
        uint32_t now = HAL_GetTick();
        if (now - s_alert_tick >= 300) {
            s_alert_tick = now;
            s_alert_cnt++;
            if (s_alert_cnt <= 6) {
                lv_color_t c = (s_alert_cnt & 1) ? CLR_TIME_ALERT : CLR_ARC_ACTIVE;
                lv_obj_set_style_text_color(s_label_time, c, 0);
                lv_obj_set_style_arc_color(s_arc, c, LV_PART_INDICATOR);
                a4988_vibrate(1, 50);
            } else {
                s_state = S_STOPPED;
                s_remaining = POMO_SECONDS;
                update_display();
            }
        }
        return;
    }

    if (s_state == S_RUNNING) {
        uint32_t now = HAL_GetTick();
        if (now - s_last_tick >= 1000) {
            s_last_tick = now;
            if (s_remaining > 0) {
                s_remaining--;
                update_display();
                if (s_remaining == 0) start_alert();
            }
        }
    }
}
