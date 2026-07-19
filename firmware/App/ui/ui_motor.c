/**
 * ui_motor.c — 电机实时模式（SUB-FEAT-004）
 *
 * 开环无反馈，显示脉冲数而非度数。
 *   UP   → CW 转 step 个脉冲
 *   DOWN → CCW 转 step 个脉冲
 *   RIGHT→ 双击切步进 25/50/100 脉冲
 *   LEFT → 停电机 + 回菜单
 */
#include "ui_motor.h"
#include "ui_state_machine.h"
#include "ui_styles.h"
#include "tasks.h"
#include "cmsis_os2.h"
#include "app_config.h"

extern osMessageQueueId_t QueueMotorTargetsHandle;
extern osEventFlagsId_t   EvtMotorHandle;

static int32_t  s_step;       /* 每按一次发的脉冲数: 25/50/100 */
static bool     s_running;
static int8_t   s_dir;        /* 1=CW -1=CCW */
static uint32_t s_right_tick;

static lv_obj_t *s_label_val;
static lv_obj_t *s_label_step;
static lv_obj_t *s_label_dir;
static lv_obj_t *s_label_status;

#define CLR_COPPER lv_color_hex(0xB87333)
#define CLR_DIM    lv_color_hex(0x4A3020)
#define CLR_ON     lv_color_hex(0xD4884C)
#define CLR_TRACK  lv_color_hex(0x151820)
#define CLR_WHITE  lv_color_hex(0xFFFFFF)
#define CLR_GRAY   lv_color_hex(0x6A6050)

/* ── 发脉冲数 (正转=CW, 反转=CCW, 1脉冲=全步1.8°) ── */
static void send_pulses(int32_t n)
{
    motor_msg_t msg;
    msg.target_angle = (float)n;  /* 正负 = 方向 */
    msg.move_mode    = MOVE_FAST;
    osMessageQueuePut(QueueMotorTargetsHandle, &msg, 0, 0);
    s_running = true;
    s_dir     = (n > 0) ? 1 : -1;

    lv_label_set_text(s_label_dir, s_dir > 0 ? "CW" : "CCW");
    lv_obj_set_style_text_color(s_label_dir, CLR_ON, 0);
    lv_label_set_text(s_label_status, "move");
    lv_obj_set_style_text_color(s_label_status, CLR_ON, 0);
}

static void send_disable(void)
{
    motor_msg_t msg = { .target_angle = 0, .move_mode = 0xFF };
    osMessageQueuePut(QueueMotorTargetsHandle, &msg, 0, 0);
}

/* ── 按键 ── */
static void on_key(lv_event_t *e)
{
    lv_indev_t *indev = lv_indev_active();
    uint32_t    k     = lv_indev_get_key(indev);
    uint32_t    now   = HAL_GetTick();
    bool        press = (lv_indev_get_state(indev) == LV_INDEV_STATE_PRESSED);
    (void)e;

    if (!press) return;

    switch (k) {
    case LV_KEY_UP:
        if (!s_running) send_pulses(s_step);
        break;
    case LV_KEY_DOWN:
        if (!s_running) send_pulses(-s_step);
        break;
    case LV_KEY_RIGHT:
        if (s_running) break;
        if (now - s_right_tick < 400) {
            if (s_step == 50)      s_step = 100;
            else if (s_step == 100) s_step = 150;
            else                    s_step = 50;
            s_right_tick = 0;
            lv_label_set_text_fmt(s_label_step, "+%ldp", (long)s_step);
            lv_label_set_text_fmt(s_label_val, "%ld", (long)s_step);
        } else {
            s_right_tick = now;
        }
        break;
    case LV_KEY_LEFT:
        send_disable();
        ui_switch_to(PAGE_MENU);
        break;
    }
}

static void on_delete(lv_event_t *e)
{
    (void)e;
    send_disable();
}

/* ── 创建 ── */
lv_obj_t *motor_create(void)
{
    lv_obj_t *scr = lv_obj_create(NULL);
    lv_obj_add_style(scr, ui_style_bg(), 0);
    lv_obj_set_scrollbar_mode(scr, LV_SCROLLBAR_MODE_OFF);
    lv_obj_add_event_cb(scr, on_key, LV_EVENT_KEY, NULL);
    lv_obj_add_event_cb(scr, on_delete, LV_EVENT_DELETE, NULL);

    /* 方向 */
    s_label_dir = lv_label_create(scr);
    lv_obj_set_style_text_color(s_label_dir, CLR_DIM, 0);
    lv_obj_set_style_text_font(s_label_dir, &lv_font_montserrat_14, 0);
    lv_label_set_text(s_label_dir, "CW");
    lv_obj_align(s_label_dir, LV_ALIGN_TOP_MID, 0, 14);

    /* 每按一次的脉冲数 (大字居中) */
    s_label_val = lv_label_create(scr);
    lv_obj_set_style_text_color(s_label_val, CLR_WHITE, 0);
    lv_obj_set_style_text_font(s_label_val, &lv_font_montserrat_32, 0);
    lv_label_set_text(s_label_val, "100");
    lv_obj_align(s_label_val, LV_ALIGN_CENTER, 0, -4);

    /* 状态 */
    s_label_status = lv_label_create(scr);
    lv_obj_set_style_text_color(s_label_status, CLR_GRAY, 0);
    lv_obj_set_style_text_font(s_label_status, &lv_font_montserrat_14, 0);
    lv_label_set_text(s_label_status, "idle");
    lv_obj_align(s_label_status, LV_ALIGN_CENTER, 0, 22);

    /* 步进值 */
    s_label_step = lv_label_create(scr);
    lv_obj_set_style_text_color(s_label_step, CLR_DIM, 0);
    lv_obj_set_style_text_font(s_label_step, &lv_font_montserrat_14, 0);
    lv_label_set_text(s_label_step, "+100p");
    lv_obj_align(s_label_step, LV_ALIGN_BOTTOM_MID, 0, -8);

    LOG("motor: pulse mode create done");
    return scr;
}

void motor_enter(lv_obj_t *scr)
{
    (void)scr;
    s_step        = 100;
    s_running     = false;
    s_dir         = 1;
    s_right_tick  = 0;
    osEventFlagsClear(EvtMotorHandle, 0x01);  /* 清上次退出残留的完成标志 */
}

void motor_update(lv_obj_t *scr)
{
    (void)scr;
    if (s_running) {
        uint32_t f = osEventFlagsGet(EvtMotorHandle);
        if (f & 0x01) {
            osEventFlagsClear(EvtMotorHandle, 0x01);
            s_running = false;
            lv_label_set_text(s_label_status, "idle");
            lv_obj_set_style_text_color(s_label_status, CLR_GRAY, 0);
            lv_obj_set_style_text_color(s_label_dir, CLR_DIM, 0);
        }
    }
}
