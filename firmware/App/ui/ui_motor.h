/**
 * ui_motor.h — 电机控制（SUB-FEAT-004）
 */
#ifndef UI_MOTOR_H
#define UI_MOTOR_H
#include "lvgl.h"
lv_obj_t *motor_create(void);
void      motor_enter(lv_obj_t *scr);
void      motor_update(lv_obj_t *scr);
#endif
