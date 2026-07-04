/**
 * ui_home.h — 表盘主屏
 */
#ifndef UI_HOME_H
#define UI_HOME_H
#include "lvgl.h"
lv_obj_t *home_create(void);
void      home_enter(lv_obj_t *screen);
void      home_update(lv_obj_t *screen);
#endif
