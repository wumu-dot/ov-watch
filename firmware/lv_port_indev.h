/**
 * lv_port_indev.h — LVGL 输入适配层
 *
 * 从 FreeRTOS 消息队列 QueueBtnEvents 读取按键事件，
 * 映射为 LV_KEY_UP/DOWN/LEFT/RIGHT/ENTER 键码。
 */

#ifndef LV_PORT_INDEV_H
#define LV_PORT_INDEV_H

#include "lvgl.h"

void lv_port_indev_init(void);

#endif /* LV_PORT_INDEV_H */
