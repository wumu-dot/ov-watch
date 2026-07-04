/**
 * ui_album.c — 相册（SUB-FEAT-005）
 *
 * 3 张全屏 128×160 16灰(4bpp) 取模图片, 每张 10240 字节。
 * UP/DOWN 翻页, LEFT 返回。
 */
#include "ui_album.h"
#include "ui_state_machine.h"
#include "ui_styles.h"
#include "st7735.h"
#include "app_config.h"

static const unsigned char img_guga[] = {
#include "album_img_guga_c.inc"
};
static const unsigned char img_hua[] = {
#include "album_img_hua_c.inc"
};
static const unsigned char img_yue[] = {
#include "album_img_yue_c.inc"
};

static const unsigned char *s_slides[3] = {
    img_guga, img_hua, img_yue,
};
#define SLIDE_COUNT 3

static int       s_index;
static lv_obj_t *s_label_idx;

static inline uint16_t gray565(uint8_t v)
{
    uint8_t g = v >> 2;
    uint8_t rb = v >> 3;
    return ((uint16_t)rb << 11) | ((uint16_t)g << 5) | rb;
}

static void draw_slide(const unsigned char *data)
{
    uint16_t *fb = st7735_fb_ptr();

    /* 16灰 4bpp: 每字节=2像素, 高半字节=左像素, 128×160=10240B */
    for (int y = 0; y < 160; y++) {
        uint16_t *dst = &fb[(uint32_t)y * 128];
        const unsigned char *row = &data[(uint32_t)y * 64];
        for (int x = 0; x < 128; x++) {
            uint8_t nib = row[x >> 1];
            uint8_t v = (x & 1) ? (nib & 0x0F) : (nib >> 4);
            dst[x] = gray565(v << 4 | v);
        }
    }
    st7735_flush();
}

static void show_slide(void)
{
    st7735_fill_screen(COLOR_BLACK);
    draw_slide(s_slides[s_index]);
    lv_label_set_text_fmt(s_label_idx, "%d/%d", s_index + 1, SLIDE_COUNT);
}

static void on_key(lv_event_t *e)
{
    uint32_t k = lv_indev_get_key(lv_indev_active());
    (void)e;
    switch (k) {
    case LV_KEY_UP:
        s_index = (s_index > 0) ? s_index - 1 : SLIDE_COUNT - 1;
        show_slide();
        break;
    case LV_KEY_DOWN:
        s_index = (s_index < SLIDE_COUNT - 1) ? s_index + 1 : 0;
        show_slide();
        break;
    case LV_KEY_LEFT:
        ui_switch_to(PAGE_MENU);
        break;
    }
}

lv_obj_t *album_create(void)
{
    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_set_style_bg_opa(scr, LV_OPA_TRANSP, 0);
    lv_obj_set_scrollbar_mode(scr, LV_SCROLLBAR_MODE_OFF);
    lv_obj_add_event_cb(scr, on_key, LV_EVENT_KEY, NULL);

    s_label_idx = lv_label_create(scr);
    lv_obj_set_style_text_color(s_label_idx, lv_color_hex(0x6A6050), 0);
    lv_obj_set_style_text_font(s_label_idx, &lv_font_montserrat_14, 0);
    lv_obj_align(s_label_idx, LV_ALIGN_BOTTOM_MID, 0, -6);

    s_index = 0;
    show_slide();
    LOG("album: 3 slides 128x160 4bpp grayscale");
    return scr;
}

void album_update(lv_obj_t *scr)
{
    (void)scr;
    st7735_flush();
}
