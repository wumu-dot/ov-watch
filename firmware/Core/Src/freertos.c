/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  ******************************************************************************
  */
/* USER CODE END Header */

#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
/* USER CODE BEGIN Includes */
#include "main.h"
#include "cmsis_os2.h"
#include "tasks.h"
#include "button.h"
#include "pointer_engine.h"
#include "a4988.h"
#include "st7735.h"
#include "gui.h"
#include "fs_mgr.h"
#include "pin_config.h"
#include "app_config.h"
#include "temp_sensor.h"
#include "rtc_drv.h"
#include "weather_bridge.h"
/* USER CODE END Includes */
#include "lv_port_indev.h"

extern osMessageQueueId_t QueueBtnEventsHandle;
extern osMessageQueueId_t QueueRenderCmdsHandle;
extern osMessageQueueId_t QueueMotorTargetsHandle;
extern osEventFlagsId_t   EvtMotorHandle;

void StartTaskButton(void *argument) {
  (void)argument;
  for (;;) {
    button_scan();
    while (button_has_event()) {
      button_msg_t evt = button_get_event();
      btn_msg_t msg = { (uint8_t)evt.id, (uint8_t)evt.event, evt.timestamp_ms };
      osMessageQueuePut(QueueBtnEventsHandle, &msg, 0, 0);
    }
    osDelay(pdMS_TO_TICKS(BTN_SCAN_MS));
  }
}

void StartTaskBG(void *argument) {
  (void)argument; fs_mgr_init();
  for (;;) { weather_bridge_poll_dma(); osDelay(pdMS_TO_TICKS(50)); }
}

void StartTaskDisplay(void *argument) {
  (void)argument; gui_task(NULL);
}

/* ═══════════════════════════════════════════════════
   电机: 小角用16微步(慢但不动丢步) 大角用全步(快)
   公式: 全步=1.8°/步, 16微步=0.1125°/步
   ═══════════════════════════════════════════════════ */
void StartTaskMotor(void *argument) {
  (void)argument;

  /* 自检 */
  GPIOA->ODR = (GPIOA->ODR & ~((1<<2)|(1<<3))) | (1<<1);
  TIM2->PSC = 167; TIM2->ARR = 999; TIM2->CCR1 = 2;
  TIM2->CCMR1 = (6U<<4)|(1U<<3); TIM2->CCER = 1U;
  TIM2->EGR = 1U;   /* 加载影子寄存器 */
  TIM2->CR1 = (1U<<7)|1U;
  osDelay(pdMS_TO_TICKS(1200));
  TIM2->CR1 = 0; TIM2->CCER = 0;
  GPIOA->ODR |= (1<<2);
  pointer_calibrate();
  LOG("Motor self-test OK");

  for (;;) {
    motor_msg_t msg, drain;
    osMessageQueueGet(QueueMotorTargetsHandle, &msg, NULL, osWaitForever);
    while (osMessageQueueGet(QueueMotorTargetsHandle, &drain, NULL, 0) == osOK) msg = drain;

    if (msg.move_mode == 0xFF) {
      TIM2->CR1 = 0; TIM2->CCER = 0;
      GPIOA->ODR |= (1<<2);
      osEventFlagsClear(EvtMotorHandle, 1);
      osEventFlagsSet(EvtMotorHandle, 1);
      continue;
    }

    float delta = msg.target_angle;
    bool  cw    = (delta >= 0);

    /* delta 直接是脉冲数. 500Hz → 每个脉冲 2ms */
    int32_t pulses = (int32_t)((delta >= 0) ? delta : -delta);
    if (pulses < 100) pulses = 100;
    uint32_t dur = (uint32_t)pulses * 2;   /* ms */

    LOG("Motor: %s %ld pulses %lums",
        cw ? "CW" : "CCW", (long)pulses, (unsigned long)dur);

    GPIOA->ODR = (GPIOA->ODR & ~((1<<2)|(1<<3))) | (1<<1);
    if (!cw) GPIOA->ODR &= ~(1<<1);

    TIM2->PSC = 167; TIM2->ARR = 999; TIM2->CCR1 = 2;
    TIM2->CCMR1 = (6U<<4)|(1U<<3); TIM2->CCER = 1U;
    TIM2->EGR = 1U;
    TIM2->CR1 = (1U<<7)|1U;

    osDelay(pdMS_TO_TICKS(dur));

    TIM2->CR1 = 0; TIM2->CCER = 0;
    GPIOA->ODR |= (1<<2);
    osEventFlagsClear(EvtMotorHandle, 1);
    osEventFlagsSet(EvtMotorHandle, 1);
  }
}

/* USER CODE END Application */
