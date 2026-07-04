/**
 * @file lv_conf.h
 * @brief LVGL v9.6 配置 — ov-watch 智能手表
 *
 * 硬件：STM32F407 (128KB SRAM), ST7735S 128×160, RGB565
 * 内存预算：LVGL heap 24KB, flush buffer 5KB
 *
 * 此文件放在 firmware/ 根目录，lvgl/src/lv_conf_internal.h
 * 会通过 #include "lv_conf.h" 自动加载。
 */

#ifndef LV_CONF_H
#define LV_CONF_H

/* ====================
   COLOR SETTINGS
 * ==================== */
#define LV_COLOR_DEPTH              16
#define LV_COLOR_FORMAT             LV_COLOR_FORMAT_RGB565      /* 与 ST7735 一致 */

/** 颜色交换：STM32 小端 → SPI 大端，LVGL 内部做交换 */
#define LV_COLOR_16_SWAP            0

/* ====================
   MEMORY SETTINGS
 * ==================== */
#define LV_MEM_SIZE                 (24UL * 1024UL)             /* 24 KB 内存池 */
#define LV_MEM_POOL_EXPAND_SIZE     0                           /* 不动态扩展 */

/** 使用 LVGL 内置内存分配器（不用 C stdlib malloc） */
#define LV_USE_STDLIB_MALLOC        LV_STDLIB_BUILTIN
#define LV_USE_STDLIB_STRING        LV_STDLIB_BUILTIN
#define LV_USE_STDLIB_SPRINTF       LV_STDLIB_BUILTIN

/* ====================
   HAL SETTINGS
 * ==================== */
#define LV_TICK_CUSTOM              0                           /* 用 lv_tick_set_cb() 代替 */

/** FreeRTOS 互斥锁（用于 LVGL 内部线程安全） */
#define LV_USE_OS                   LV_OS_FREERTOS

/* ====================
   DISPLAY SETTINGS
 * ==================== */
#define LV_DPI_DEF                  130                         /* 1.8" 128×160 约 130 DPI */

/** 默认刷新周期（ms），过大浪费 CPU，过小丢帧 */
#define LV_DEF_REFR_PERIOD          33                          /* 30fps */

/* ====================
   DRAW SETTINGS
 * ==================== */
#define LV_DRAW_SW_COMPLEX          1                           /* 软件复杂绘制（阴影/圆角等） */
#define LV_DRAW_SW_SHADOW_CACHE_SIZE 0                          /* 无阴影缓存 */
#define LV_DRAW_SW_CIRCLE_CACHE_SIZE  4                         /* 圆缓存 4 份 */
#define LV_DRAW_SW_GRADIENT_CACHE_SIZE 0                        /* 无渐变缓存（省内存） */
#define LV_DRAW_SW_IMAGE_CACHE_SIZE  0                          /* 无图片缓存 */
#define LV_DRAW_SW_LAYER_SIMPLE_BUF_SIZE  (24 * 1024)           /* 24KB 简单层缓冲 */

/* ====================
   FONT SETTINGS
 * ==================== */
#define LV_FONT_DEFAULT             &lv_font_montserrat_14      /* 默认 14pt */

#define LV_FONT_MONTSERRAT_14       1                           /* 默认字体 */
#define LV_FONT_MONTSERRAT_18       1                           /* 强调文字 18pt */
#define LV_FONT_MONTSERRAT_24       1                           /* 标题 24pt */
#define LV_FONT_MONTSERRAT_32       1                           /* 时间 32pt */
/* 其他字号关闭省 Flash */
#define LV_FONT_MONTSERRAT_10       0
#define LV_FONT_MONTSERRAT_12       0
#define LV_FONT_MONTSERRAT_16       0
#define LV_FONT_MONTSERRAT_20       0
#define LV_FONT_MONTSERRAT_22       0
#define LV_FONT_MONTSERRAT_28       0
#define LV_FONT_MONTSERRAT_36       0
#define LV_FONT_MONTSERRAT_38       0
#define LV_FONT_MONTSERRAT_40       0
#define LV_FONT_MONTSERRAT_42       0
#define LV_FONT_MONTSERRAT_44       0
#define LV_FONT_MONTSERRAT_46       0
#define LV_FONT_MONTSERRAT_48       0

/** 字体渲染：抗锯齿 4bpp（比 8bpp 省一半） */
#define LV_FONT_FMT_TXT_LARGE       0

/* ====================
   WIDGET SETTINGS — 按需开启/关闭
 * ==================== */
#define LV_USE_ANIM                 1
#define LV_USE_ARC                  1
#define LV_USE_BAR                  1
#define LV_USE_BUTTON               1
#define LV_USE_BUTTONMATRIX         0
#define LV_USE_CALENDAR             0                           /* 不用日历 */
#define LV_USE_CANVAS               0
#define LV_USE_CHART                0                           /* 不用图表 */
#define LV_USE_CHECKBOX             0
#define LV_USE_DROPDOWN             0
#define LV_USE_IMAGE                1
#define LV_USE_IMAGEBUTTON          0
#define LV_USE_KEYBOARD             0
#define LV_USE_LABEL                1
#define LV_USE_LED                  0
#define LV_USE_LINE                 1
#define LV_USE_LIST                 0
#define LV_USE_LOTTIE               0
#define LV_USE_MENU                 0
#define LV_USE_MSGBOX               0
#define LV_USE_ROLLER               0
#define LV_USE_SCALE                0
#define LV_USE_SLIDER               0
#define LV_USE_SPAN                 0
#define LV_USE_SPINBOX              0
#define LV_USE_SPINNER              1
#define LV_USE_SWITCH               0
#define LV_USE_TEXTAREA             0
#define LV_USE_TABLE                0
#define LV_USE_TABVIEW              0
#define LV_USE_TILEVIEW             0
#define LV_USE_WIN                  0

/* ====================
   THEME SETTINGS
 * ==================== */
#define LV_USE_THEME_DEFAULT        1
#define LV_USE_THEME_SIMPLE         0
#define LV_USE_THEME_MONO           0

/* ====================
   EXTRA MODULES — 全部关闭
 * ==================== */
#define LV_USE_FILE_EXPLORER        0
#define LV_USE_TINY_TTF             0
#define LV_USE_OBSERVER             0
#define LV_USE_SYSMON               0
#define LV_USE_PERF_MONITOR         0
#define LV_USE_MONKEY               0
#define LV_USE_SNAPSHOT             0
#define LV_USE_IME_PINYIN           0
#define LV_USE_GRIDNAVI             0
#define LV_USE_FRAGMENT             0
#define LV_USE_IMGFONT              0
#define LV_USE_GRID                 0
#define LV_USE_FLEX                 1                           /* 弹性布局有用 */
#define LV_USE_GESTURE              1                           /* 滑动手势必须 */
#define LV_USE_BIN_DECODER          0
#define LV_USE_BMP                  0
#define LV_USE_GIF                  0
#define LV_USE_PNG                  0
#define LV_USE_JPEG                 0
#define LV_USE_SJPG                 0
#define LV_USE_FREETYPE             0
#define LV_USE_FFMPEG               0
#define LV_USE_PROFILER             0
#define LV_USE_PROFILER_BUILTIN     0
#define LV_USE_PROFILER_SYSMON      0
#define LV_USE_PROFILER_PERFMON     0

/* ====================
   DEBUG — 发布时关闭
 * ==================== */
#define LV_USE_DEBUG                0
#define LV_USE_LOG                  0
#define LV_USE_ASSERT_NULL          1                           /* 空指针断言保留 */
#define LV_USE_ASSERT_MALLOC        1                           /* 内存分配失败断言 */
#define LV_USE_ASSERT_STYLE         0
#define LV_USE_ASSERT_MEM_INTEGRITY 0
#define LV_USE_ASSERT_OBJ           0
#define LV_USE_ASSERT_MSG           0

#endif /* LV_CONF_H */
