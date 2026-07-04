/**
 * ui_stopwatch.h — 秒表（SUB-FEAT-002）
 */
#ifndef UI_STOPWATCH_H
#define UI_STOPWATCH_H
#include "lvgl.h"
lv_obj_t *stopwatch_create(void);
void      stopwatch_enter(lv_obj_t *scr);
void      stopwatch_update(lv_obj_t *scr);
#endif
