/**
 * gui.h — LVGL GUI 核心调度器
 *
 * 依赖 ui_state_machine.h 的 page_id_t / page_t 类型。
 * 状态向量表 g_page_table[] 在 gui.c 中定义。
 */
#ifndef GUI_H
#define GUI_H

#include "lvgl.h"
#include "ui_state_machine.h"

void gui_init(void);
void gui_task(void *pvParameters);

#endif
