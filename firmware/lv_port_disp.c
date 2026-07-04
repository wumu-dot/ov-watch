/**
 * lv_port_disp.c — LVGL v9.x 显示适配（ST7735S 128×160 RGB565 单缓冲）
 *
 * flush_cb 委托给 st7735_flush_direct() — 直通 SPI，不经过 g_fb。
 * 数据路径: LVGL px_map(LE) → st7735_flush_direct → SPI(BE) → TFT
 */

#include "lv_port_disp.h"
#include "st7735.h"
#include "pin_config.h"
#include "app_config.h"

#define BUF_ROWS    20
#define BUF_SIZE    (LCD_WIDTH * BUF_ROWS * sizeof(color_t))

static void flush_cb(lv_display_t *disp, const lv_area_t *area,
                     uint8_t *px_map)
{
    uint16_t w = (uint16_t)(area->x2 - area->x1 + 1);
    uint16_t h = (uint16_t)(area->y2 - area->y1 + 1);

    if (!px_map || w == 0 || h == 0) {
        lv_display_flush_ready(disp);
        return;
    }

    /* 直通刷新 — CS/DC/字节序 全由驱动内部处理 */
    st7735_flush_direct(area->x1, area->y1, w, h, px_map);
    lv_display_flush_ready(disp);
}

void lv_port_disp_init(void)
{
    lv_display_t *disp = lv_display_create(LCD_WIDTH, LCD_HEIGHT);
    lv_display_set_flush_cb(disp, flush_cb);

    void *buf1 = lv_malloc(BUF_SIZE);
    LV_ASSERT_MALLOC(buf1);

    lv_display_set_buffers(disp, buf1, NULL, BUF_SIZE,
                           LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_rotation(disp, LV_DISPLAY_ROTATION_0);

    LOG("lv_port_disp: init done, %dx%d partial=%u",
        LCD_WIDTH, LCD_HEIGHT, BUF_SIZE);
}
