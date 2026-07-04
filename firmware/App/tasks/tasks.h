/**
 * tasks.h — 任务共享类型定义
 *
 * 解除 freertos.c / main.c 对 btn_msg_t、motor_msg_t、dirty_rect_t
 * 的未定义依赖。ov-watch 所有 FreeRTOS 任务通过此头文件共享消息结构。
 */

#ifndef TASKS_H
#define TASKS_H

#include <stdint.h>
#include "button.h"           /* button_id_t, button_event_t */

/* ================================================================
 * 按键消息
 *
 * freertos.c StartTaskButton 将 button_msg_t 转换为此结构，
 * 通过 QueueBtnEvents 发送给 TaskBG 和 LVGL indev。
 * ================================================================ */

typedef struct {
    uint8_t  btn_id;       /* button_id_t，0=NONE,1=UP,2=DOWN,... */
    uint8_t  event;        /* button_event_t 强转 uint8_t，值域 0-4，单字节够用 */
    uint32_t timestamp;    /* HAL_GetTick() 时间戳 */
} btn_msg_t;               /* 总大小 8 字节 = 匹配 QueueBtnEvents 槽位 */

/* ================================================================
 * 电机消息
 *
 * 其他模式通过 QueueMotorTargets 下发目标角度给 TaskMotor。
 * ================================================================ */
typedef enum {
    MOVE_SMOOTH = 0,
    MOVE_NORMAL,
    MOVE_FAST,
    MOVE_URGENT,
} motor_move_t;

typedef struct {
    float    target_angle;    /* 0-360 度 */
    uint8_t  move_mode;       /* motor_move_t */
} motor_msg_t;

/* ================================================================
 * 脏矩形（兼容现有 freertos.c 中的 gui_dirty_* 引用）
 *
 * LVGL 自带脏区管理，此结构保留用于非 LVGL 渲染回退。
 * ================================================================ */
#define MAX_DIRTY_RECTS  8

typedef struct {
    uint8_t  valid;           /* 1=有效脏区，0=空槽位 */
    uint16_t x, y, w, h;      /* 矩形坐标（帧缓冲坐标系） */
} dirty_rect_t;

#endif /* TASKS_H */
