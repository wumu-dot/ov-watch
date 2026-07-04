/**
 * ui_gesture.c — 手势 + 按键路由
 *
 * 双通道输入：
 *   触摸手势 (LV_EVENT_GESTURE) → 滑页切换（触摸屏时生效）
 *   物理按键 (LV_EVENT_KEY)     → 按键切换（当前方案）
 *
 * 按键映射：
 *   LV_KEY_LEFT  → PAGE_LEFT（通知中心）
 *   LV_KEY_RIGHT → PAGE_RIGHT（快捷卡片）
 *   LV_KEY_UP    → PAGE_CONTROL（控制中心）
 *   LV_KEY_DOWN  → PAGE_HOME（回表盘）
 */

#include "ui_gesture.h"
#include "gui.h"       /* ui_switch_page / ui_current_page */

/* ── 物理按键 ── */
static void on_key(lv_event_t *e)
{
    uint32_t key = lv_indev_get_key(lv_indev_active());
    ui_page_t cur = ui_current_page();
    ui_page_t next = cur;
    lv_scr_load_anim_t anim = LV_SCR_LOAD_ANIM_NONE;

    switch (key) {
        case LV_KEY_LEFT:
            if (cur != PAGE_LEFT) {
                next  = PAGE_LEFT;
                anim  = (cur == PAGE_HOME) ? LV_SCR_LOAD_ANIM_MOVE_RIGHT
                                           : LV_SCR_LOAD_ANIM_NONE;
            }
            break;

        case LV_KEY_RIGHT:
            if (cur != PAGE_RIGHT) {
                next  = PAGE_RIGHT;
                anim  = (cur == PAGE_HOME) ? LV_SCR_LOAD_ANIM_MOVE_LEFT
                                           : LV_SCR_LOAD_ANIM_NONE;
            }
            break;

        case LV_KEY_UP:
            if (cur != PAGE_CONTROL) {
                next  = PAGE_CONTROL;
                anim  = LV_SCR_LOAD_ANIM_MOVE_BOTTOM;
            }
            break;

        case LV_KEY_DOWN:
            if (cur != PAGE_HOME) {
                next  = PAGE_HOME;
                anim  = LV_SCR_LOAD_ANIM_MOVE_TOP;
            }
            break;

        default:
            break;
    }

    if (next != cur) {
        ui_switch_page(next, anim);
    }
}

/* ── 触摸手势（预留）── */
static void on_gesture(lv_event_t *e)
{
    lv_dir_t dir = lv_indev_get_gesture_dir(lv_indev_active());
    ui_page_t cur = ui_current_page();
    ui_page_t next = cur;
    lv_scr_load_anim_t anim = LV_SCR_LOAD_ANIM_NONE;

    switch (dir) {
        case LV_DIR_LEFT:
            next = (cur + 1) % PAGE_COUNT;
            anim = LV_SCR_LOAD_ANIM_MOVE_LEFT;
            break;

        case LV_DIR_RIGHT:
            next = (cur == 0) ? PAGE_COUNT - 1 : cur - 1;
            anim = LV_SCR_LOAD_ANIM_MOVE_RIGHT;
            break;

        case LV_DIR_BOTTOM:   /* 上滑 → 控制中心 */
            if (cur != PAGE_CONTROL) {
                next = PAGE_CONTROL;
                anim = LV_SCR_LOAD_ANIM_MOVE_BOTTOM;
            }
            break;

        case LV_DIR_TOP:      /* 下滑 → 回表盘 */
            if (cur != PAGE_HOME) {
                next = PAGE_HOME;
                anim = LV_SCR_LOAD_ANIM_MOVE_TOP;
            }
            break;

        default:
            break;
    }

    if (next != cur) {
        ui_switch_page(next, anim);
    }
}

void ui_gesture_register(lv_obj_t *screen)
{
    if (!screen) return;

    /* 物理按键 — 当前主力输入 */
    lv_obj_add_event_cb(screen, on_key, LV_EVENT_KEY, NULL);

    /* 触摸手势 — 预留（触摸屏时自动生效） */
    lv_obj_add_event_cb(screen, on_gesture, LV_EVENT_GESTURE, NULL);
}
