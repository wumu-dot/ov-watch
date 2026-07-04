/**
 * weather_bridge.c — ESP32 UART 天气帧解析（来自 pointer-desk）
 *
 * 协议: $YYYY-MM-DD HH:MM:SS|temp|hum|desc|XX\n
 * DMA 环形缓冲轮询, 每 50ms 调用。
 * 校验通过后写入 RTC + g_weather。
 */
#include "weather_bridge.h"
#include "main.h"
#include "app_config.h"
#include "rtc_drv.h"
#include <stdio.h>
#include <string.h>

/* ── main.c 中定义的 DMA 缓冲区 ── */
extern UART_HandleTypeDef   huart2;
extern DMA_HandleTypeDef    hdma_usart2_rx;
extern weather_data_t       g_weather;
extern uint8_t  uart2_rx_buf[256];
extern char     uart2_line_buf[128];
extern uint8_t  uart2_line_pos;
extern uint32_t uart2_dma_prev;

static weather_data_t last_rendered;

/* ================================================================
 * DMA 轮询 — BG 任务每 50ms 调用
 * ================================================================ */
void weather_bridge_poll_dma(void)
{
    uint32_t ndtr    = __HAL_DMA_GET_COUNTER(&hdma_usart2_rx);
    uint32_t dma_pos = (sizeof(uart2_rx_buf) - ndtr) % sizeof(uart2_rx_buf);
    uint32_t len;

    if (dma_pos >= uart2_dma_prev)
        len = dma_pos - uart2_dma_prev;
    else
        len = (sizeof(uart2_rx_buf) - uart2_dma_prev) + dma_pos;

    if (len == 0) return;
    if (len > sizeof(uart2_rx_buf)) { uart2_dma_prev = dma_pos; return; }

    for (uint32_t i = 0; i < len; i++) {
        uint32_t idx = (uart2_dma_prev + i) % sizeof(uart2_rx_buf);
        uint8_t byte = uart2_rx_buf[idx];

        if (byte == '$') {
            uart2_line_pos = 0;
        } else if (byte == '\n') {
            uart2_line_buf[uart2_line_pos] = '\0';
            if (uart2_line_pos > 0) weather_frame_parse(uart2_line_buf);
            uart2_line_pos = 0;
        } else {
            if (uart2_line_pos < sizeof(uart2_line_buf) - 1)
                uart2_line_buf[uart2_line_pos++] = (char)byte;
            else
                uart2_line_pos = 0;
        }
    }
    uart2_dma_prev = dma_pos;
}

/* ================================================================
 * 帧解析 — 输入不含 $ 和 \n: "YYYY-MM-DD HH:MM:SS|temp|hum|desc|XX"
 * ================================================================ */
void weather_frame_parse(const char *frame)
{
    LOG("weather frame: %s\r\n", frame);

    const char *last_pipe = strrchr(frame, '|');
    if (!last_pipe) return;

    unsigned int rx_cs;
    if (sscanf(last_pipe + 1, "%2X", &rx_cs) != 1) return;

    uint8_t calc_cs = 0;
    for (const char *p = frame; p < last_pipe; p++) calc_cs += (uint8_t)*p;
    if (calc_cs != (uint8_t)rx_cs) return;

    ((char *)last_pipe)[0] = '\0';

    int year, month, day, hour, minute, second;
    float temp;
    int humid;
    char desc[32];
    int matched = sscanf(frame, "%d-%d-%d %d:%d:%d|%f|%d|%31s",
                         &year, &month, &day, &hour, &minute, &second,
                         &temp, &humid, desc);
    if (matched < 9) return;
    if (year < 2000 || month < 1 || month > 12 || day < 1 || day > 31) return;
    if (hour > 23  || minute > 59  || second > 59) return;
    if (humid < 0   || humid > 100) return;

    /* 恢复空格 */
    for (char *p = desc; *p; p++) if (*p == '_') *p = ' ';

    /* 写入 RTC */
    rtc_datetime_t dt = {0};
    dt.time.hours   = (uint8_t)hour;
    dt.time.minutes = (uint8_t)minute;
    dt.time.seconds = (uint8_t)second;
    dt.date.day     = (uint8_t)day;
    dt.date.month   = (uint8_t)month;
    dt.date.year    = (uint16_t)year;
    dt.date.weekday = 1;
    rtc_drv_set_datetime(&dt);

    /* 更新 g_weather */
    weather_data_t tmp;
    tmp.temperature      = temp;
    tmp.humidity         = (uint8_t)humid;
    strncpy(tmp.description, desc, sizeof(tmp.description) - 1);
    tmp.description[sizeof(tmp.description) - 1] = '\0';
    tmp.last_update_tick = HAL_GetTick();
    tmp.valid            = true;

    if (last_rendered.valid &&
        tmp.temperature == last_rendered.temperature &&
        tmp.humidity    == last_rendered.humidity &&
        strcmp(tmp.description, last_rendered.description) == 0) {
        g_weather.last_update_tick = tmp.last_update_tick;
        return;
    }

    g_weather = tmp;
    last_rendered = tmp;
}
