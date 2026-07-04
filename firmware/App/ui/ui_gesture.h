/**
 * ui_gesture.h — 手势路由
 *
 * 为 screen 注册 LV_EVENT_GESTURE 回调，
 * 根据滑动方向调用 ui_switch_page()。
 */

#ifndef UI_GESTURE_H
#define UI_GESTURE_H

#include "lvgl.h"

void ui_gesture_register(lv_obj_t *screen);

#endif /* UI_GESTURE_H */
