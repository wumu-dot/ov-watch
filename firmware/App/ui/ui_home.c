/**
 * ui_home.c — 表盘主屏 (Firewatch 风格)
 *
 * 配色: 纯黑底 + 暖白时间 + 暖灰辅文 + 单点暖琥珀 (星期)
 * 布局: 三段式 — 顶部日期栏 / 中部时间 / 底部天气温湿度
 * 按键: 任意键（PB6/PB7/PB8/PB9）→ 进入菜单
 *
 * 128×160 竖屏像素预算（14px 字体行高 ~17px, 32px ~38px）：
 *   ┌──────────────────────┐ y=0
 *   │ Mon           7/13   │ y=8   （星期 14px 琥珀 + 日期 14px 暖灰）
 *   │ ──────────────────── │ y=28   分隔线 104×1px
 *   │                      │        空白区 ~33px
 *   │        10:42         │ y≈62  时间 32px 暖白 居中 (垂直中心)
 *   │                      │        空白区 ~36px
 *   │ ──────────────────── │ y=98   分隔线
 *   │ Sunny          24°   │ y=108  天气描述(14px左) + 室外温度(14px右)
 *   │ 24.5°C         52%   │ y=138  室内温度(14px左) + 湿度(14px右)
 *   └──────────────────────┘ y=160  底边距 6px
 */
#include "ui_home.h"
#include "ui_state_machine.h"
#include "rtc_drv.h"
#include "temp_sensor.h"
#include "app_config.h"

extern weather_data_t g_weather;

/* ── Firewatch 调色板 ── */
#define HW_BG        0x000000  /* 纯黑底，融入边框 */
#define HW_TIME      0xF0ECE4  /* 暖白 时间大字 */
#define HW_ACCENT    0xD4893A  /* 暖琥珀 仅星期用，≤5%面积 */
#define HW_SECONDARY 0x9C9488  /* 暖灰 辅文 */
#define HW_DIVIDER   0x2A2A2A  /* 分隔线 */

static lv_obj_t *label_wday;
static lv_obj_t *label_date;
static lv_obj_t *label_time;
static lv_obj_t *label_wdesc;
static lv_obj_t *label_wtemp;
static lv_obj_t *label_itemp;
static lv_obj_t *label_ihumi;

static const char *weekday_en(uint8_t wd)
{
    static const char *tbl[] = {"","Mon","Tue","Wed","Thu","Fri","Sat","Sun"};
    return (wd >= 1 && wd <= 7) ? tbl[wd] : "";
}

static void on_key(lv_event_t *e)
{
    (void)e;
    ui_switch_to(PAGE_MENU);
}

/* 分隔线：104×1px，bg 方式渲染（不用边框避免撑大） */
static lv_obj_t *divider_create(lv_obj_t *parent, int y)
{
    lv_obj_t *d = lv_obj_create(parent);
    lv_obj_set_size(d, 104, 1);
    lv_obj_set_style_bg_color(d, lv_color_hex(HW_DIVIDER), 0);
    lv_obj_set_style_bg_opa(d, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(d, 0, 0);
    lv_obj_set_style_pad_all(d, 0, 0);
    lv_obj_set_scrollbar_mode(d, LV_SCROLLBAR_MODE_OFF);
    lv_obj_align(d, LV_ALIGN_TOP_MID, 0, y);
    return d;
}

/* 快速创建一个 label，消掉 LVGL 默认内边距 */
static lv_obj_t *label_create_clean(lv_obj_t *parent)
{
    lv_obj_t *lb = lv_label_create(parent);
    lv_obj_set_style_pad_all(lb, 0, 0);
    return lb;
}

lv_obj_t *home_create(void)
{
    lv_obj_t *scr = lv_obj_create(NULL);
    if (!scr) return NULL;

    /* 纯黑背景 */
    lv_obj_set_style_bg_color(scr, lv_color_hex(HW_BG), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_scrollbar_mode(scr, LV_SCROLLBAR_MODE_OFF);
    lv_obj_add_event_cb(scr, on_key, LV_EVENT_KEY, NULL);

    /* ── 顶部：星期 (左, 暖琥珀) + 日期 (右, 暖灰) ── */
    label_wday = label_create_clean(scr);
    lv_obj_set_style_text_color(label_wday, lv_color_hex(HW_ACCENT), 0);
    lv_obj_set_style_text_font(label_wday, &lv_font_montserrat_14, 0);
    lv_label_set_text(label_wday, "---");
    lv_obj_align(label_wday, LV_ALIGN_TOP_LEFT, 12, 8);

    label_date = label_create_clean(scr);
    lv_obj_set_style_text_color(label_date, lv_color_hex(HW_SECONDARY), 0);
    lv_obj_set_style_text_font(label_date, &lv_font_montserrat_14, 0);
    lv_label_set_text(label_date, "--/--");
    lv_obj_align(label_date, LV_ALIGN_TOP_RIGHT, -12, 8);

    /* ── 分隔线上 ── */
    divider_create(scr, 28);

    /* ── 中部：时间大字，垂直居中 ── */
    label_time = label_create_clean(scr);
    lv_obj_set_style_text_color(label_time, lv_color_hex(HW_TIME), 0);
    lv_obj_set_style_text_font(label_time, &lv_font_montserrat_32, 0);
    lv_label_set_text(label_time, "--:--");
    lv_obj_align(label_time, LV_ALIGN_CENTER, 0, 0);

    /* ── 分隔线下 ── */
    divider_create(scr, 98);

    /* ── 底部第 1 行：天气描述 (左) + 室外温度 (右) ── */
    label_wdesc = label_create_clean(scr);
    lv_obj_set_style_text_color(label_wdesc, lv_color_hex(HW_SECONDARY), 0);
    lv_obj_set_style_text_font(label_wdesc, &lv_font_montserrat_14, 0);
    lv_label_set_text(label_wdesc, "---");
    lv_obj_align(label_wdesc, LV_ALIGN_TOP_LEFT, 12, 108);

    label_wtemp = label_create_clean(scr);
    lv_obj_set_style_text_color(label_wtemp, lv_color_hex(HW_TIME), 0);
    lv_obj_set_style_text_font(label_wtemp, &lv_font_montserrat_14, 0);
    lv_label_set_text(label_wtemp, "--°");
    lv_obj_align(label_wtemp, LV_ALIGN_TOP_RIGHT, -12, 108);

    /* ── 底部第 2 行：室内温度 (左) + 湿度 (右) ── */
    label_itemp = label_create_clean(scr);
    lv_obj_set_style_text_color(label_itemp, lv_color_hex(HW_SECONDARY), 0);
    lv_obj_set_style_text_font(label_itemp, &lv_font_montserrat_14, 0);
    lv_label_set_text(label_itemp, "--.-°C");
    lv_obj_align(label_itemp, LV_ALIGN_TOP_LEFT, 12, 138);

    label_ihumi = label_create_clean(scr);
    lv_obj_set_style_text_color(label_ihumi, lv_color_hex(HW_SECONDARY), 0);
    lv_obj_set_style_text_font(label_ihumi, &lv_font_montserrat_14, 0);
    lv_label_set_text(label_ihumi, "--%");
    lv_obj_align(label_ihumi, LV_ALIGN_TOP_RIGHT, -12, 138);

    LOG("home_create: Firewatch ready");
    return scr;
}

void home_enter(lv_obj_t *screen) { (void)screen; home_update(screen); }

void home_update(lv_obj_t *screen)
{
    (void)screen;

    /* ── 时间/日期/星期 ── */
    if (rtc_drv_is_valid()) {
        rtc_datetime_t dt = rtc_drv_get_datetime();
        lv_label_set_text_fmt(label_time, "%02d:%02d",
                              dt.time.hours, dt.time.minutes);
        lv_label_set_text_fmt(label_date, "%d/%d",
                              dt.date.month, dt.date.day);
        lv_label_set_text(label_wday, weekday_en(dt.date.weekday));
    }

    /* ── 室外天气 ── */
    if (g_weather.valid) {
        lv_label_set_text(label_wdesc, g_weather.description);
        lv_label_set_text_fmt(label_wtemp, "%d°",
                              (int)g_weather.temperature);
    }

    /* ── 室内温湿度：每 500ms 更新 ── */
    static uint8_t sensor_tick;
    if (++sensor_tick >= 5) {
        sensor_tick = 0;
        temp_data_t td = temp_sensor_read();

        /* 温度：SHT30 或内部 ADC */
        if (td.source == TEMP_SRC_SHT30 || td.source == TEMP_SRC_INTERNAL_ADC) {
            int ti = (int)td.temperature;
            int td10 = (int)((td.temperature - ti) * 10 + 0.5f);
            if (td10 < 0) td10 = -td10;
            lv_label_set_text_fmt(label_itemp, "%d.%d°C", ti, td10);
        }

        /* 湿度：仅 SHT30 有，LVGL 内置 sprintf 不支持 %f，手动拼整数 */
        if (td.source == TEMP_SRC_SHT30) {
            lv_label_set_text_fmt(label_ihumi, "%d%%", (int)td.humidity);
        } else {
            lv_label_set_text(label_ihumi, "--%");
        }
    }
}
