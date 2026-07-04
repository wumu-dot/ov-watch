/**
 * ui_stopwatch.c — 秒表（SUB-FEAT-002）
 *
 * 布局（128×160）：
 *   - MM:SS 32pt 居中
 *   - 状态小字 14pt 下方
 *   - 无标题、无图标、无按键提示
 *
 * 配色：冷青调，与番茄钟暖琥珀区分
 * 按键: UP=开始/继续  DOWN=暂停  RIGHT=重置  LEFT=回菜单
 */
#include "ui_stopwatch.h"
#include "ui_state_machine.h"
#include "ui_styles.h"
#include "app_config.h"

typedef enum { S_RESET, S_RUNNING, S_PAUSED } state_t;

static state_t   s_state;
static uint32_t  s_elapsed;     /* 累计毫秒 */
static uint32_t  s_last_tick;   /* 上次 HAL_GetTick() */
static lv_obj_t *s_label_time;
static lv_obj_t *s_label_status;

/* ── 颜色 ── */
#define CLR_TIME       lv_color_hex(0xFFFFFF)
#define CLR_STATUS     lv_color_hex(0x5C7068)  /* 暗青灰 */
#define CLR_STATUS_ON  lv_color_hex(0x2DD4BF)  /* 冷青（RUNNING） */

static uint32_t total_ms(void)
{
    if (s_state == S_RUNNING)
        return s_elapsed + (HAL_GetTick() - s_last_tick);
    return s_elapsed;
}

static void update_display(void)
{
    uint32_t t = total_ms();
    uint32_t sec = (t / 1000) % 60;
    uint32_t min = t / 60000;
    if (min > 99) { min = 99; sec = 59; }  /* 上限 99:59 */
    lv_label_set_text_fmt(s_label_time, "%02lu:%02lu", min, sec);

    const char *st;
    lv_color_t st_c;
    switch (s_state) {
    case S_RESET:   st = "ready";  st_c = CLR_STATUS;    break;
    case S_RUNNING: st = "running"; st_c = CLR_STATUS_ON; break;
    case S_PAUSED:  st = "paused";  st_c = CLR_STATUS;    break;
    default:        st = "";        st_c = CLR_STATUS;    break;
    }
    lv_label_set_text(s_label_status, st);
    lv_obj_set_style_text_color(s_label_status, st_c, 0);
}

/* ── 按键 ── */
static void on_key(lv_event_t *e)
{
    uint32_t k = lv_indev_get_key(lv_indev_active());
    (void)e;

    switch (k) {
    case LV_KEY_UP:
        if (s_state == S_RESET) {
            s_state = S_RUNNING;
            s_elapsed = 0;
            s_last_tick = HAL_GetTick();
            update_display();
        } else if (s_state == S_PAUSED) {
            s_state = S_RUNNING;
            s_last_tick = HAL_GetTick();
            update_display();
        }
        break;
    case LV_KEY_DOWN:
        if (s_state == S_RUNNING) {
            s_elapsed += HAL_GetTick() - s_last_tick;
            s_state = S_PAUSED;
            update_display();
        }
        break;
    case LV_KEY_RIGHT:
        s_elapsed = 0;
        s_state = S_RESET;
        update_display();
        break;
    case LV_KEY_LEFT:
        s_elapsed = 0;
        s_state = S_RESET;
        ui_switch_to(PAGE_MENU);
        break;
    }
}

/* ── 创建 ── */
lv_obj_t *stopwatch_create(void)
{
    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_add_style(scr, ui_style_bg(), 0);
    lv_obj_set_scrollbar_mode(scr, LV_SCROLLBAR_MODE_OFF);
    lv_obj_add_event_cb(scr, on_key, LV_EVENT_KEY, NULL);

    s_label_time = lv_label_create(scr);
    lv_obj_set_style_text_color(s_label_time, CLR_TIME, 0);
    lv_obj_set_style_text_font(s_label_time, &lv_font_montserrat_32, 0);
    lv_label_set_text(s_label_time, "00:00");
    lv_obj_align(s_label_time, LV_ALIGN_CENTER, 0, -8);

    s_label_status = lv_label_create(scr);
    lv_obj_set_style_text_color(s_label_status, CLR_STATUS, 0);
    lv_obj_set_style_text_font(s_label_status, &lv_font_montserrat_14, 0);
    lv_label_set_text(s_label_status, "ready");
    lv_obj_align(s_label_status, LV_ALIGN_CENTER, 0, 20);

    LOG("stopwatch: create done");
    return scr;
}

void stopwatch_enter(lv_obj_t *scr)
{
    (void)scr;
    s_elapsed = 0;
    s_state   = S_RESET;
    update_display();
}

void stopwatch_update(lv_obj_t *scr)
{
    (void)scr;
    if (s_state == S_RUNNING) update_display();
}
