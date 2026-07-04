/**
 * ui_notif.c — 通知中心占位页（PAGE_LEFT，右滑进入）
 */

#include "ui_notif.h"
#include "ui_styles.h"

lv_obj_t *notif_init(void)
{
    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_add_style(scr, ui_style_bg(), 0);
    lv_obj_set_scrollbar_mode(scr, LV_SCROLLBAR_MODE_OFF);

    /* 标题 */
    lv_obj_t *title = lv_label_create(scr);
    lv_obj_add_style(title, ui_style_title(), 0);
    lv_label_set_text(title, "Notify");
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);

    /* 占位提示 */
    lv_obj_t *hint = lv_label_create(scr);
    lv_obj_add_style(hint, ui_style_subtitle(), 0);
    lv_label_set_text(hint, "No notifications");
    lv_obj_center(hint);

    return scr;
}

void notif_enter(lv_obj_t *screen) { (void)screen; }
void notif_update(lv_obj_t *screen) { (void)screen; }
