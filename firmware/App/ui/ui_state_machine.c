/**
 * ui_state_machine.c — 页面状态机实现
 *
 * 懒加载：ui_switch_to() 删除旧 screen，调用新页 create() 新建。
 * gui_task 每 100ms 调当前页 update()。
 */
#include "ui_state_machine.h"
#include "app_config.h"

static lv_obj_t  *g_cur_screen;          /* 当前活跃 screen */
static page_id_t  g_current = PAGE_HOME;

void ui_switch_to(page_id_t target)
{
    if (target >= PAGE_COUNT) return;
    if (target == g_current && g_cur_screen) return;

    const page_t *p = &g_page_table[target];
    if (!p->create) return;

    /* 建新 screen */
    lv_obj_t *scr = p->create();
    if (!scr) return;

    /* 删旧 screen */
    if (g_cur_screen) {
        lv_obj_delete(g_cur_screen);
        g_cur_screen = NULL;
    }

    g_cur_screen = scr;

    /* 注册 Group 焦点（否则按键事件被丢弃） */
    lv_group_t *g = lv_group_get_default();
    if (!g) {
        g = lv_group_create();
        lv_group_set_default(g);
    }
    lv_group_remove_all_objs(g);
    lv_group_add_obj(g, scr);
    lv_group_focus_obj(scr);

    /* 切入 */
    if (p->enter) p->enter(scr);

    lv_scr_load(scr);
    g_current = target;
    LOG("ui: switch → %s", p->name);
}

page_id_t ui_current_page(void) { return g_current; }
