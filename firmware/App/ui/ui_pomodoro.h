/**
 * ui_pomodoro.h — 番茄钟（SUB-FEAT-001）
 */
#ifndef UI_POMODORO_H
#define UI_POMODORO_H
#include "lvgl.h"
lv_obj_t *pomodoro_create(void);
void      pomodoro_enter(lv_obj_t *scr);
void      pomodoro_update(lv_obj_t *scr);
#endif
