# ov-watch 交接文档

> 📅 最后更新：2026-07-04
> 🏷️ 当前版本：v0.6 — 全部 SUB-FEAT 完成 (相册 3 图 16灰 / 菜单光标记忆)

---

## 1. 当前状态

| 维度 | 状态 |
|------|------|
| **编译** | ✅ 0 error, 0 warning |
| **LVGL 移植** | ✅ 单缓冲 SPI 直通 |
| **FEAT-002 架构** | ✅ 7页懒加载状态机 |
| **菜单** | ✅ 方角卡片 + 5个几何图标 |
| **番茄钟** | ✅ 进度环+纯白大字，暗琥珀专注配色 |
| **秒表** | ✅ 冷青纯白 MM:SS，UP/DOWN/RT/LT |
| **手电筒** | ✅ 全屏白+背光最大，任意键退出 |
| **电机控制** | ✅ 全步500Hz脉冲模式, 25/50/100p, 实时CW/CCW |
| **表盘** | ✅ 时间/日期/星期/天气/温湿度 |
| **ESP32 桥接** | ✅ UART DMA 帧解析 + RTC 同步 |
| **相册** | ✅ 3 张 128×160 16灰(4bpp), 每张10240B, 统一解码 |

## 2. 页面架构

```
7 页枚举 (ui_state_machine.h: page_id_t)
  懒加载：同时只 1 个 screen (~2KB)

PAGE_HOME       ──→ ui_home.c        表盘（时间/天气/温湿度）
PAGE_MENU       ──→ ui_menu.c        方角卡片菜单（5 图标）
PAGE_ALBUM      ──→ ui_album.c       3 图取模 RGB565 ✅
PAGE_STOPWATCH  ──→ ui_stopwatch.c   MM:SS 冷青纯白 ✅
PAGE_FLASHLIGHT ──→ ui_flashlight.c  全白+背光100% ✅
PAGE_MOTOR      ──→ ui_motor.c       脉冲模式 25/50/100p ✅
PAGE_POMODORO   ──→ ui_pomodoro.c    番茄钟 25:00 倒计时 ✅
                          110px 温琥珀进度环 + 24pt 纯白数字
                          状态: ready/focusing/paused/done
                          无标题/无图标/无按键提示，极简专注风

按键映射（按页面不同）：
  表盘:
    PB6(上)=UP    → 菜单
    PB7(下)=DOWN  → 菜单
  菜单:
    UP/DOWN → 切换项  RIGHT→进入  LEFT→表盘
  番茄钟:
    UP=开始  DOWN=暂停  RIGHT=重置  LEFT=菜单
  秒表:
    UP=开始  DOWN=暂停  RIGHT=重置  LEFT=菜单
  电机:
    UP/DOWN=调角度  RIGHT×2=执行  双击RIGHT=切步进  LEFT=菜单
```

## 3. 关键文件

| 文件 | 职责 |
|------|------|
| `PRODUCT.md` | impeccable 产品上下文（register=product） |
| `App/ui/ui_state_machine.c/h` | 7页状态机, ui_switch_to() 懒加载 |
| `App/ui/ui_styles.c/h` | 霓虹赛博配色 |
| `App/ui/ui_menu.c` | 方角卡片菜单, 5几何图标 ✅ |
| `App/ui/ui_pomodoro.c` | 番茄钟, 110px 温琥珀进度环 ✅ |
| `App/ui/ui_stopwatch.c` | 秒表, MM:SS 冷青纯白 ✅ |
| `App/ui/ui_flashlight.c` | 手电筒, ST7735直填+背光100% ✅ |
| `App/ui/ui_motor.c` | 电机角度控制, 队列发目标 ✅ |
| `Core/Src/freertos.c` | StartTaskMotor: 全步500Hz裸寄存器 ✅ |
| `App/ui/ui_apps.c` | 已清空 — 全部迁移 |
| `App/ui/ui_album.c` | 相册, 3 张 128×160 4bpp 取模 ✅ |
| `App/ui/album_img_*_c.inc` | 取模数据 (guga/hua/yue, 各 ~52KB) |
| `App/ui/ui_home.c` | 表盘, 时间/日期/星期/天气/温湿度 |
| `Middleware/gui/gui.c` | g_page_table[7] + gui_init + gui_task |
| `App/tasks/weather_bridge.c` | ESP32 UART DMA 帧解析 + RTC 同步 |

## 4. 技能

- **impeccable** 已装到 `.agents/skills/impeccable/`，重启加载后用来美化 UI

## 5. 编译 & 烧录

```bash
cd firmware
mingw32-make clean && mingw32-make -j6   # 编译
build_and_flash.bat                       # 烧录
```

## 6. 已知 Bug

详见 [docs/bugs/SUB-FEAT-004-motor-debug-log.md](../docs/bugs/SUB-FEAT-004-motor-debug-log.md)

| # | Bug | 严重性 | 状态 |
|---|-----|--------|------|
| 1 | BSRR 置位/复位方向写反 (EN pin) | P0 | ✅ 已修 |
| 2 | RELEASE 事件误杀电机 (50ms就停) | P0 | ✅ 已修 |
| 3 | LONG_REPEAT 灌满队列 (45°转3圈) | P0 | ✅ 已修 |
| 4 | motor.is_moving 与裸寄存器竞态 | P1 | ✅ 已修 |
| 5 | 16微步 50Hz 肉眼看不到 | P2 | ✅ 已修 |
| 6 | 500Hz 满载启动丢步 (叫不转) | P1 | ⚠️ 降速至200Hz缓解 |
| 7 | TIM2 旧状态未清零导致第二次不动 | P1 | ✅ 已修 |
| 8 | osDelay(3) 小于 FreeRTOS tick | P2 | ✅ 已修 |
| 9 | 后台 TaskMotor 循环 kill 前台控制 | P0 | ✅ 已修 |
| 11 | EGR 缺失, PSC/ARR 影子寄存器不生效 | P0 | ✅ 已修 |
| 12 | 取模工具 BE∝LE 字节序不对齐 | P1 | ✅ `(hi<<8)|lo` |

**3 条铁律：**
1. PA2(EN) 只用 `HAL_GPIO_WritePin`，**永远不用 BSRR 裸操作**
2. 按键事件只处理 `LV_INDEV_STATE_PRESSED`，执行中加 `running` 标志互斥
3. 电机硬件只由 StartTaskMotor 一个任务拥有，其他任务只发消息

---

## 7. 电机控制架构速查

```
UI: ui_motor.c → osMessageQueuePut({target_angle, MOVE_FAST})
                        ↓
Motor Task: StartTaskMotor (freertos.c)
  osMessageQueueGet(osWaitForever)
  → GPIOA->BSRR: PA1=1 PA2=0 PA3=0 (全步CW使能)
  → TIM2: PSC=167 ARR=999 → 500Hz → 900°/s
  → while(tick<deadline): 每10ms查 DISABLE(0xFF)
  → GC: CR1=0 CCER=0 EN=1(断电)
                        ↓
UI: motor_update() 每100ms查 EvtMotorHandle → "running"→"idle"
```

## 8. 仓库

- GitHub: [https://github.com/wumu-dot/ov-watch](https://github.com/wumu-dot/ov-watch)

## 9. 最新变更 (v0.6 final)

- **相册统一 4bpp**: 3 张全部 128×160 16灰, 移除 RGB565/8bit 分支, 代码精简 ~30 行
- **菜单光标记忆**: 从子页面返回时停在上次位置, 不再跳回第一项
- **垃圾清理**: 删除 11 个旧版取模中间文件 (gen_album.c/exe, *_fixed/*_clean/*_3/4/5.inc)

## 10. 待办

1. ~~番茄钟 UI 重做~~ ✅ v0.4
2. ~~SUB-FEAT-002 秒表~~ ✅ v0.5
3. ~~SUB-FEAT-003 手电筒~~ ✅ v0.5
4. ~~SUB-FEAT-004 电机控制~~ ✅ v0.5
5. ~~SUB-FEAT-005 相册~~ ✅ v0.6
