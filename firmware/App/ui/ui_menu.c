/**
 * ui_menu.c — 卡片菜单（方角大卡片 + 图标）
 *
 *   ┌──────────────┐
 *   │              │
 *   │   ┌──────┐   │  100×80 方角卡片
 *   │   │ icon │   │  霓虹青边框，磨砂底
 *   │   │Album │   │  图标居中 + 名称居中
 *   │   └──────┘   │
 *   │    * . . .   │  圆点指示器
 *   │              │
 *   └──────────────┘
 */
#include "ui_menu.h"
#include "ui_state_machine.h"
#include "ui_styles.h"
#include "app_config.h"

typedef struct {
    const char *name;
    page_id_t   page;
} menu_item_t;

static const menu_item_t s_items[] = {
    {"Album",      PAGE_ALBUM},
    {"Stopwatch",  PAGE_STOPWATCH},
    {"Flashlight", PAGE_FLASHLIGHT},
    {"Motor",      PAGE_MOTOR},
    {"Pomodoro",   PAGE_POMODORO},
};
#define MENU_COUNT (sizeof(s_items) / sizeof(s_items[0]))

static int       s_index;
static lv_obj_t *s_card;         /* 卡片容器 */
static lv_obj_t *s_label_name;   /* 功能名 */
static lv_obj_t *s_dots;         /* 圆点 */
static lv_obj_t *s_icons[5];     /* 5个图标 */

/* ── 图标工厂 ── */
static lv_obj_t *make_icon(lv_obj_t *parent, int kind)
{
    lv_obj_t *c = lv_obj_create(parent);
    lv_obj_set_size(c, 48, 36);
    lv_obj_set_style_bg_opa(c, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_width(c, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(c, 0, LV_PART_MAIN);
    lv_obj_set_scrollbar_mode(c, LV_SCROLLBAR_MODE_OFF);
    lv_obj_align(c, LV_ALIGN_CENTER, 0, -10);

    lv_color_t clr = lv_color_hex(0x00F0FF);

    switch (kind) {
    case 0: { /* Album — 双矩形 */
        lv_obj_t *r1 = lv_obj_create(c);
        lv_obj_set_size(r1, 22, 28);
        lv_obj_set_style_bg_color(r1, clr, LV_PART_MAIN);
        lv_obj_set_style_bg_opa(r1, LV_OPA_30, LV_PART_MAIN);
        lv_obj_set_style_border_width(r1, 0, LV_PART_MAIN);
        lv_obj_set_style_radius(r1, 2, LV_PART_MAIN);
        lv_obj_set_scrollbar_mode(r1, LV_SCROLLBAR_MODE_OFF);
        lv_obj_align(r1, LV_ALIGN_LEFT_MID, 0, 0);
        lv_obj_t *r2 = lv_obj_create(c);
        lv_obj_set_size(r2, 18, 24);
        lv_obj_set_style_bg_color(r2, clr, LV_PART_MAIN);
        lv_obj_set_style_bg_opa(r2, LV_OPA_50, LV_PART_MAIN);
        lv_obj_set_style_border_width(r2, 0, LV_PART_MAIN);
        lv_obj_set_style_radius(r2, 2, LV_PART_MAIN);
        lv_obj_set_scrollbar_mode(r2, LV_SCROLLBAR_MODE_OFF);
        lv_obj_align(r2, LV_ALIGN_RIGHT_MID, -2, 2);
        break;
    }
    case 1: { /* Stopwatch — 圆+指针 */
        lv_obj_t *ring = lv_obj_create(c);
        lv_obj_set_size(ring, 30, 30);
        lv_obj_set_style_bg_opa(ring, LV_OPA_TRANSP, LV_PART_MAIN);
        lv_obj_set_style_border_color(ring, clr, LV_PART_MAIN);
        lv_obj_set_style_border_width(ring, 3, LV_PART_MAIN);
        lv_obj_set_style_radius(ring, LV_RADIUS_CIRCLE, LV_PART_MAIN);
        lv_obj_set_scrollbar_mode(ring, LV_SCROLLBAR_MODE_OFF);
        lv_obj_center(ring);
        lv_obj_t *hand = lv_obj_create(ring);
        lv_obj_set_size(hand, 2, 12);
        lv_obj_set_style_bg_color(hand, clr, LV_PART_MAIN);
        lv_obj_set_style_radius(hand, 1, LV_PART_MAIN);
        lv_obj_set_scrollbar_mode(hand, LV_SCROLLBAR_MODE_OFF);
        lv_obj_align(hand, LV_ALIGN_CENTER, 0, -3);
        break;
    }
    case 2: { /* Flashlight — 竖条+横条 */
        lv_obj_t *body = lv_obj_create(c);
        lv_obj_set_size(body, 12, 28);
        lv_obj_set_style_bg_color(body, clr, LV_PART_MAIN);
        lv_obj_set_style_bg_opa(body, LV_OPA_70, LV_PART_MAIN);
        lv_obj_set_style_radius(body, 4, LV_PART_MAIN);
        lv_obj_set_scrollbar_mode(body, LV_SCROLLBAR_MODE_OFF);
        lv_obj_center(body);
        lv_obj_t *beam = lv_obj_create(c);
        lv_obj_set_size(beam, 28, 4);
        lv_obj_set_style_bg_color(beam, clr, LV_PART_MAIN);
        lv_obj_set_style_bg_opa(beam, LV_OPA_30, LV_PART_MAIN);
        lv_obj_set_style_radius(beam, 2, LV_PART_MAIN);
        lv_obj_set_scrollbar_mode(beam, LV_SCROLLBAR_MODE_OFF);
        lv_obj_align(beam, LV_ALIGN_BOTTOM_MID, 0, 2);
        break;
    }
    case 3: { /* Motor — 齿轮（双圆） */
        lv_obj_t *outer = lv_obj_create(c);
        lv_obj_set_size(outer, 34, 34);
        lv_obj_set_style_bg_opa(outer, LV_OPA_TRANSP, LV_PART_MAIN);
        lv_obj_set_style_border_color(outer, clr, LV_PART_MAIN);
        lv_obj_set_style_border_width(outer, 2, LV_PART_MAIN);
        lv_obj_set_style_radius(outer, LV_RADIUS_CIRCLE, LV_PART_MAIN);
        lv_obj_set_scrollbar_mode(outer, LV_SCROLLBAR_MODE_OFF);
        lv_obj_center(outer);
        lv_obj_t *inner = lv_obj_create(outer);
        lv_obj_set_size(inner, 12, 12);
        lv_obj_set_style_bg_color(inner, clr, LV_PART_MAIN);
        lv_obj_set_style_bg_opa(inner, LV_OPA_50, LV_PART_MAIN);
        lv_obj_set_style_radius(inner, LV_RADIUS_CIRCLE, LV_PART_MAIN);
        lv_obj_set_scrollbar_mode(inner, LV_SCROLLBAR_MODE_OFF);
        lv_obj_center(inner);
        break;
    }
    case 4: { /* Pomodoro — 番茄圆+叶子 */
        lv_obj_t *tomato = lv_obj_create(c);
        lv_obj_set_size(tomato, 26, 26);
        lv_obj_set_style_bg_color(tomato, lv_color_hex(0xFF3B30), LV_PART_MAIN);
        lv_obj_set_style_bg_opa(tomato, LV_OPA_80, LV_PART_MAIN);
        lv_obj_set_style_radius(tomato, LV_RADIUS_CIRCLE, LV_PART_MAIN);
        lv_obj_set_scrollbar_mode(tomato, LV_SCROLLBAR_MODE_OFF);
        lv_obj_align(tomato, LV_ALIGN_CENTER, 0, -2);
        lv_obj_t *leaf = lv_obj_create(tomato);
        lv_obj_set_size(leaf, 8, 5);
        lv_obj_set_style_bg_color(leaf, lv_color_hex(0x34C759), LV_PART_MAIN);
        lv_obj_set_style_radius(leaf, 3, LV_PART_MAIN);
        lv_obj_set_scrollbar_mode(leaf, LV_SCROLLBAR_MODE_OFF);
        lv_obj_align(leaf, LV_ALIGN_TOP_MID, 0, -3);
        break;
    }
    }
    return c;
}

static void update_display(void)
{
    for (int i = 0; i < 5; i++)
        if (s_icons[i]) lv_obj_add_flag(s_icons[i], LV_OBJ_FLAG_HIDDEN);
    if (s_icons[s_index]) lv_obj_remove_flag(s_icons[s_index], LV_OBJ_FLAG_HIDDEN);

    lv_label_set_text(s_label_name, s_items[s_index].name);

    char buf[24]; int p = 0;
    for (int i = 0; i < 5; i++) { buf[p++] = (i == s_index) ? '*' : '.'; buf[p++] = ' '; }
    buf[p] = '\0';
    lv_label_set_text(s_dots, buf);
}

static void on_key(lv_event_t *e)
{
    uint32_t key = lv_indev_get_key(lv_indev_active());
    switch (key) {
        case LV_KEY_UP:
            s_index = (s_index > 0) ? s_index - 1 : 4; update_display(); break;
        case LV_KEY_DOWN:
            s_index = (s_index < 4) ? s_index + 1 : 0; update_display(); break;
        case LV_KEY_RIGHT:
            ui_switch_to(s_items[s_index].page); break;
        case LV_KEY_LEFT:
            ui_switch_to(PAGE_HOME); break;
    }
}

lv_obj_t *menu_create(void)
{
    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_add_style(scr, ui_style_bg(), 0);
    lv_obj_set_scrollbar_mode(scr, LV_SCROLLBAR_MODE_OFF);
    lv_obj_add_event_cb(scr, on_key, LV_EVENT_KEY, NULL);

    /* 标题 */
    lv_obj_t *title = lv_label_create(scr);
    lv_obj_add_style(title, ui_style_accent(), 0);
    lv_label_set_text(title, "Menu");
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 10);

    /* 方角卡片 — 100×90, 16px 圆角，2px 边框 */
    s_card = lv_obj_create(scr);
    lv_obj_set_size(s_card, 100, 90);
    lv_obj_set_style_bg_color(s_card, lv_color_hex(0x141820), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(s_card, LV_OPA_80, LV_PART_MAIN);
    lv_obj_set_style_border_color(s_card, lv_color_hex(0x00F0FF), LV_PART_MAIN);
    lv_obj_set_style_border_width(s_card, 2, LV_PART_MAIN);
    lv_obj_set_style_border_opa(s_card, LV_OPA_50, LV_PART_MAIN);
    lv_obj_set_style_radius(s_card, 16, LV_PART_MAIN);
    lv_obj_set_style_pad_all(s_card, 0, LV_PART_MAIN);
    lv_obj_set_scrollbar_mode(s_card, LV_SCROLLBAR_MODE_OFF);
    lv_obj_align(s_card, LV_ALIGN_CENTER, 0, -8);

    /* 5个图标 */
    for (int i = 0; i < 5; i++) s_icons[i] = make_icon(s_card, i);

    /* 功能名 — 卡片内底部 */
    s_label_name = lv_label_create(s_card);
    lv_obj_add_style(s_label_name, ui_style_subtitle(), 0);
    lv_obj_align(s_label_name, LV_ALIGN_BOTTOM_MID, 0, -10);

    /* 圆点指示 */
    s_dots = lv_label_create(scr);
    lv_obj_set_style_text_color(s_dots, lv_color_hex(0x00F0FF), 0);
    lv_obj_set_style_text_font(s_dots, &lv_font_montserrat_14, 0);
    lv_obj_align(s_dots, LV_ALIGN_CENTER, 0, 58);

    update_display();
    return scr;
}

void menu_enter(lv_obj_t *scr) { (void)scr; update_display(); }
void menu_update(lv_obj_t *scr) { (void)scr; }
