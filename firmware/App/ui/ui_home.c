/**
 * ui_home.c — 表盘主屏
 *
 * 按键：任意键（PB6/PB7/PB8/PB9）→ 进入菜单
 */
#include "ui_home.h"
#include "ui_state_machine.h"
#include "ui_styles.h"
#include "rtc_drv.h"
#include "temp_sensor.h"
#include "app_config.h"

extern weather_data_t g_weather;

static lv_obj_t *label_time;
static lv_obj_t *label_date;
static lv_obj_t *label_info;
static lv_obj_t *label_sensor;
static int      skip_init = 20;   /* 仅首次上电跳过，懒加载不重置 */

static const char *weekday_en(uint8_t wd)
{
    static const char *tbl[] = {"","Mon","Tue","Wed","Thu","Fri","Sat","Sun"};
    return (wd >= 1 && wd <= 7) ? tbl[wd] : "";
}

static void on_key(lv_event_t *e)
{
    uint32_t k = lv_indev_get_key(lv_indev_active());
    (void)k;
    ui_switch_to(PAGE_MENU);
    (void)e;
}

lv_obj_t *home_create(void)
{
    lv_obj_t *scr = lv_obj_create(NULL);
    if (!scr) return NULL;

    lv_obj_add_style(scr, ui_style_bg(), 0);
    lv_obj_set_scrollbar_mode(scr, LV_SCROLLBAR_MODE_OFF);
    lv_obj_add_event_cb(scr, on_key, LV_EVENT_KEY, NULL);

    label_time = lv_label_create(scr);
    lv_obj_set_style_text_color(label_time, lv_color_hex(0x00F0FF), 0);
    lv_obj_set_style_text_font(label_time, &lv_font_montserrat_32, 0);
    lv_label_set_text(label_time, "--:--");
    lv_obj_align(label_time, LV_ALIGN_CENTER, 0, -35);

    label_date = lv_label_create(scr);
    lv_obj_set_style_text_color(label_date, lv_color_hex(0xA3B1C6), 0);
    lv_obj_set_style_text_font(label_date, &lv_font_montserrat_14, 0);
    lv_label_set_text(label_date, "----/--/--");
    lv_obj_align(label_date, LV_ALIGN_CENTER, 0, 4);

    label_info = lv_label_create(scr);
    lv_obj_set_style_text_color(label_info, lv_color_hex(0xA3B1C6), 0);
    lv_obj_set_style_text_font(label_info, &lv_font_montserrat_14, 0);
    lv_label_set_text(label_info, "---  ...");
    lv_obj_align(label_info, LV_ALIGN_CENTER, 0, 24);

    label_sensor = lv_label_create(scr);
    lv_obj_set_style_text_color(label_sensor, lv_color_hex(0x00F0FF), 0);
    lv_obj_set_style_text_font(label_sensor, &lv_font_montserrat_18, 0);
    lv_label_set_text(label_sensor, "--.-C  --%");
    lv_obj_align(label_sensor, LV_ALIGN_BOTTOM_MID, 0, -16);

    LOG("home_create: done");
    return scr;
}

void home_enter(lv_obj_t *screen) { (void)screen; home_update(screen); }

void home_update(lv_obj_t *screen)
{
    (void)screen;

    if (rtc_drv_is_valid()) {
        rtc_datetime_t dt = rtc_drv_get_datetime();
        lv_label_set_text_fmt(label_time, "%02d:%02d",
                              dt.time.hours, dt.time.minutes);
        lv_label_set_text_fmt(label_date, "%04d/%02d/%02d",
                              dt.date.year, dt.date.month, dt.date.day);
        lv_label_set_text_fmt(label_info, "%s  %s",
                              weekday_en(dt.date.weekday),
                              g_weather.valid ? g_weather.description : "...");
    }

    if (skip_init > 0) { skip_init--; return; }

    static uint8_t sensor_tick;
    if (++sensor_tick >= 10) {
        sensor_tick = 0;
        temp_data_t td = temp_sensor_read();
        if (td.source == TEMP_SRC_SHT30) {
            int ti = (int)td.temperature;
            int td10 = (int)((td.temperature - ti) * 10);
            if (td10 < 0) td10 = -td10;
            lv_label_set_text_fmt(label_sensor, "%d.%dC  %d%%", ti, td10, (int)td.humidity);
        } else if (td.source == TEMP_SRC_INTERNAL_ADC) {
            int ti = (int)td.temperature;
            int td10 = (int)((td.temperature - ti) * 10);
            if (td10 < 0) td10 = -td10;
            lv_label_set_text_fmt(label_sensor, "%d.%dC  --%%", ti, td10);
        }
    }
}
