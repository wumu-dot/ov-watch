/**
 * lv_port_disp.h — LVGL 显示适配层
 *
 * 对接 ST7735S 128×160 SPI 显示屏。
 * flush_cb 通过 st7735_draw_bitmap() 桥接到帧缓冲，
 * 再调用 st7735_flush_rect() 做 SPI 局部刷新。
 */

#ifndef LV_PORT_DISP_H
#define LV_PORT_DISP_H

#include "lvgl.h"

void lv_port_disp_init(void);

#endif /* LV_PORT_DISP_H */
