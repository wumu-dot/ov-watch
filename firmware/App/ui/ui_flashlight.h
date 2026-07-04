/**
 * ui_flashlight.h — 手电筒（SUB-FEAT-003）
 */
#ifndef UI_FLASHLIGHT_H
#define UI_FLASHLIGHT_H
#include "lvgl.h"
lv_obj_t *flashlight_create(void);
void      flashlight_enter(lv_obj_t *scr);
#endif
