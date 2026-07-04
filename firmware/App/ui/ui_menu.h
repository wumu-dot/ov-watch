/**
 * ui_menu.h — 图标菜单
 */
#ifndef UI_MENU_H
#define UI_MENU_H

#include "lvgl.h"

lv_obj_t *menu_create(void);
void      menu_enter(lv_obj_t *scr);
void      menu_update(lv_obj_t *scr);

#endif
