/**
 * ui_album.h — 相册（SUB-FEAT-005）
 */
#ifndef UI_ALBUM_H
#define UI_ALBUM_H
#include "lvgl.h"
lv_obj_t *album_create(void);
void      album_update(lv_obj_t *scr);
#endif
