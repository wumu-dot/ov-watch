/**
 * ui_notif.h — 通知中心占位页（PAGE_LEFT）
 */

#ifndef UI_NOTIF_H
#define UI_NOTIF_H

#include "lvgl.h"

lv_obj_t *notif_init(void);
void      notif_enter(lv_obj_t *screen);
void      notif_update(lv_obj_t *screen);

#endif /* UI_NOTIF_H */
