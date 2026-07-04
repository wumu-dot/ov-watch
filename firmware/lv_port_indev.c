/**
 * lv_port_indev.c — LVGL v9.x 按键输入适配
 *
 * read_cb 被 LVGL 每 tick 调用一次。
 * 从 FreeRTOS 队列 QueueBtnEventsHandle 非阻塞读取 btn_msg_t，
 * 映射 button_id_t → LV_KEY_* 键码。
 *
 * 注意：QueueBtnEventsHandle 由 main.c 创建，
 *       此文件通过 extern 引用（不修改 Core/ 目录）。
 */

#include "lv_port_indev.h"
#include "tasks.h"
#include "button.h"        /* button_id_t 枚举 */
#include "cmsis_os2.h"     /* osMessageQueueGet */
#include "app_config.h"

/* ── main.c 中定义的队列句柄 ── */
extern osMessageQueueId_t QueueBtnEventsHandle;

static void read_cb(lv_indev_t *indev, lv_indev_data_t *data)
{
    (void)indev;

    btn_msg_t msg;

    /* 非阻塞读取按键队列 */
    if (osMessageQueueGet(QueueBtnEventsHandle, &msg, NULL, 0) == osOK) {

        /* ↓ 修正点8：按键值域校验，防止 LVGL 坐标/键码越界 */
        if (msg.btn_id > BTN_CENTER) {
            return;   /* 非法 ID，忽略 */
        }

        /* button_id_t → LV_KEY */
        switch ((button_id_t)msg.btn_id) {
            case BTN_UP:     data->key = LV_KEY_UP;     break;
            case BTN_DOWN:   data->key = LV_KEY_DOWN;   break;
            case BTN_LEFT:   data->key = LV_KEY_LEFT;   break;
            case BTN_RIGHT:  data->key = LV_KEY_RIGHT;  break;
            case BTN_CENTER: data->key = LV_KEY_ENTER;  break;
            default:         data->key = 0;             break;
        }

        /* 事件 → LVGL 状态
         * BTN_EVENT_SHORT_PRESS / LONG_PRESS / LONG_REPEAT → PRESSED
         * BTN_EVENT_RELEASE → RELEASED */
        data->state = (msg.event == BTN_EVENT_RELEASE)
                      ? LV_INDEV_STATE_RELEASED
                      : LV_INDEV_STATE_PRESSED;
    }
    /* else: 无新事件，data 保持默认 state=RELEASED, key=0 */
}

void lv_port_indev_init(void)
{
    lv_indev_t *indev = lv_indev_create();
    LV_ASSERT_MALLOC(indev);

    lv_indev_set_type(indev, LV_INDEV_TYPE_KEYPAD);
    lv_indev_set_read_cb(indev, read_cb);

    LOG("lv_port_indev: init done");
}
