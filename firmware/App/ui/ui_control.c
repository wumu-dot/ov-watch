/**
 * ui_control.c — 控制中心占位页（PAGE_CONTROL，上滑进入）
 */

#include "ui_control.h"
#include "ui_styles.h"

lv_obj_t *ctrl_init(void)
{
    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_add_style(scr, ui_style_bg(), 0);
    lv_obj_set_scrollbar_mode(scr, LV_SCROLLBAR_MODE_OFF);
    /* 半透明遮罩感 */
    lv_obj_set_style_bg_opa(scr, LV_OPA_90, 0);

    /* 标题 */
    lv_obj_t *title = lv_label_create(scr);
    lv_obj_add_style(title, ui_style_title(), 0);
    lv_label_set_text(title, "Control");
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);

    /* 占位提示 */
    lv_obj_t *hint = lv_label_create(scr);
    lv_obj_add_style(hint, ui_style_subtitle(), 0);
    lv_label_set_text(hint, "Brightness · Vol · Settings");
    lv_obj_center(hint);

    return scr;
}

void ctrl_enter(lv_obj_t *screen) { (void)screen; }
void ctrl_update(lv_obj_t *screen) { (void)screen; }
