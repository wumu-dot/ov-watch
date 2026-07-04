/**
 * ui_styles.h — 火禾风格公共样式
 *
 * 配色体系：
 *   #000000  深黑背景（AMOLED 省电）
 *   #1A1A1A  卡片底
 *   #FFFFFF  白色高对比文字
 *   #FF6900  橙色强调（品牌色）
 *   #888888  灰色辅文
 */

#ifndef UI_STYLES_H
#define UI_STYLES_H

#include "lvgl.h"

void ui_styles_init(void);

/* ── 样式获取器 ── */
lv_style_t *ui_style_bg(void);        /* 深黑背景          */
lv_style_t *ui_style_card(void);      /* 圆角卡片 12px     */
lv_style_t *ui_style_title(void);     /* 白色大标题        */
lv_style_t *ui_style_subtitle(void);  /* 灰色辅文          */
lv_style_t *ui_style_accent(void);    /* 橙色强调          */
lv_style_t *ui_style_btn(void);       /* 圆角按钮          */

#endif /* UI_STYLES_H */
