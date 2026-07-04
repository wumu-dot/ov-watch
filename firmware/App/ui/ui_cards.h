/**
 * ui_cards.h — 快捷卡片占位页（PAGE_RIGHT）
 */

#ifndef UI_CARDS_H
#define UI_CARDS_H

#include "lvgl.h"

lv_obj_t *cards_init(void);
void      cards_enter(lv_obj_t *screen);
void      cards_update(lv_obj_t *screen);

#endif /* UI_CARDS_H */
