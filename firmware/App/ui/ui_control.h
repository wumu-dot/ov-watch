/**
 * ui_control.h — 控制中心占位页（PAGE_CONTROL）
 */

#ifndef UI_CONTROL_H
#define UI_CONTROL_H

#include "lvgl.h"

lv_obj_t *ctrl_init(void);
void      ctrl_enter(lv_obj_t *screen);
void      ctrl_update(lv_obj_t *screen);

#endif /* UI_CONTROL_H */
