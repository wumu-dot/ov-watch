/**
 * ui_styles.c — 霓虹赛博朋克风格
 *
 * 背景: 深蓝紫 #0B0C10（模拟渐变起点）
 * 标题: 白色 @90%
 * 辅文: 灰蓝 #A3B1C6
 * 卡片: 磨砂半透明 + 半透明边框
 * 强调: 霓虹青 #00F0FF
 * 间距: 8 的倍数
 */
#include "ui_styles.h"

/* ── 调色板 ── */
#define CLR_BG        lv_color_hex(0x0B0C10)   /* 深蓝紫底色 */
#define CLR_CARD_BG   lv_color_hex(0x141820)   /* 卡片暗底 */
#define CLR_BORDER    lv_color_hex(0x2A3040)   /* 半透明边框 */
#define CLR_TITLE     lv_color_hex(0xE6E8EC)   /* 白90% */
#define CLR_SUBTLE    lv_color_hex(0xA3B1C6)   /* 灰蓝辅文 */
#define CLR_ACCENT    lv_color_hex(0x00F0FF)   /* 霓虹青点缀 */
#define CLR_ACCENT_DIM lv_color_hex(0x008896)   /* 霓虹青暗调 */

static lv_style_t style_bg;
static lv_style_t style_card;
static lv_style_t style_title;
static lv_style_t style_subtitle;
static lv_style_t style_accent;
static lv_style_t style_btn;

void ui_styles_init(void)
{
    /* ── 全局背景 ── */
    lv_style_init(&style_bg);
    lv_style_set_bg_color(&style_bg, CLR_BG);
    lv_style_set_bg_opa(&style_bg, LV_OPA_COVER);
    lv_style_set_text_color(&style_bg, CLR_TITLE);

    /* ── 卡片：磨砂感（半透底+细边框+12px圆角）── */
    lv_style_init(&style_card);
    lv_style_set_bg_color(&style_card, CLR_CARD_BG);
    lv_style_set_bg_opa(&style_card, LV_OPA_80);
    lv_style_set_border_color(&style_card, CLR_BORDER);
    lv_style_set_border_width(&style_card, 1);
    lv_style_set_border_opa(&style_card, LV_OPA_50);
    lv_style_set_radius(&style_card, 12);
    lv_style_set_pad_all(&style_card, 12);

    /* ── 标题：白90% 24pt ── */
    lv_style_init(&style_title);
    lv_style_set_text_color(&style_title, CLR_TITLE);
    lv_style_set_text_opa(&style_title, LV_OPA_90);
    lv_style_set_text_font(&style_title, &lv_font_montserrat_24);

    /* ── 辅文：灰蓝 14pt ── */
    lv_style_init(&style_subtitle);
    lv_style_set_text_color(&style_subtitle, CLR_SUBTLE);
    lv_style_set_text_font(&style_subtitle, &lv_font_montserrat_14);

    /* ── 强调：霓虹青 18pt ── */
    lv_style_init(&style_accent);
    lv_style_set_text_color(&style_accent, CLR_ACCENT);
    lv_style_set_text_font(&style_accent, &lv_font_montserrat_18);

    /* ── 按钮：霓虹青底 + 白字 + 24px 圆角 ── */
    lv_style_init(&style_btn);
    lv_style_set_bg_color(&style_btn, CLR_ACCENT);
    lv_style_set_bg_opa(&style_btn, LV_OPA_COVER);
    lv_style_set_text_color(&style_btn, lv_color_hex(0x0B0C10));
    lv_style_set_radius(&style_btn, 24);
    lv_style_set_pad_hor(&style_btn, 20);
    lv_style_set_pad_ver(&style_btn, 8);
}

lv_style_t *ui_style_bg(void)        { return &style_bg; }
lv_style_t *ui_style_card(void)      { return &style_card; }
lv_style_t *ui_style_title(void)     { return &style_title; }
lv_style_t *ui_style_subtitle(void)  { return &style_subtitle; }
lv_style_t *ui_style_accent(void)    { return &style_accent; }
lv_style_t *ui_style_btn(void)       { return &style_btn; }
