# SUB-FEAT-004 电机控制调试日志 — 踩过的每一个坑

> 一个步进电机驱动折腾了 60+ 轮迭代。记录每一个 bug，防止以后再犯。

---

## Bug #1 — BSRR 置位/复位方向写反 ⭐⭐⭐⭐⭐ 严重

**现象**：退出电机页面后电机还在转，`send_disable()` 完全无效。

**根因**： STM32 `GPIOA->BSRR` 寄存器分两部分：
- 低 16 位（bits 0-15）：**置位**（SET = HIGH）
- 高 16 位（bits 16-31）：**复位**（RESET = LOW）

写 `GPIOA->BSRR = (1U<<2)<<16;` → **BR2 = 1 → 复位 PA2 → LOW → 电机使能**！

**修复**：改用 `HAL_GPIO_WritePin(MOTOR_EN_PORT, MOTOR_EN_PIN, GPIO_PIN_SET)`，不用裸 BSRR。

**教训**：永远不用 BSRR 裸操作 GPIO。HAL_GPIO_WritePin 只有一行宏，慢不了多少，但不会写反。

---

## Bug #2 — RELEASE 事件误杀电机 ⭐⭐⭐⭐⭐ 严重

**现象**：按 RIGHT 两次执行 → 电机叫一声就停（~50ms）。

**根因**：按键按下是 `LV_INDEV_STATE_PRESSED`，松手是 `LV_INDEV_STATE_RELEASED`。两个事件都触发 `on_key()`。执行代码调 `a4988_set_speed(200)` 启动电机，50ms 后松手事件进来，`s_executing=true` 那条判断把 `motor_stop()` 调了。

**修复**：`on_key()` 第一行加 `if (!press) return;` — 只处理 PRESSED。

**教训**：LV_EVENT_KEY 有按下和释放两个事件。永远先过滤 state。

---

## Bug #3 — LONG_REPEAT 灌满队列 ⭐⭐⭐⭐⭐ 严重

**现象**：设 45°，转了 3 圈多，转一下停一下又继续。

**根因**：button 驱动在按住超过 500ms 后每 200ms 发一个 `LONG_REPEAT` 事件。用户按住 RIGHT 确认时，3 秒内队列被灌入 15 条角度消息。`StartTaskMotor` 逐条处理，每条转 50ms 停一下 — 总共转了 750ms，远超 45° 所需的 50ms。

**修复**：
1. UI 侧：`s_running=true` 时 `if (s_running) break;` 挡住所有后续按键
2. 电机侧：处理前 `while (nonblocking_read())` 排干积压，只保留最后一条

**教训**：按键驱动的 LONG_REPEAT 是定时炸弹。任何"确认执行"操作必须加 `running` 互斥锁。

---

## Bug #4 — `motor.is_moving` 私有状态竞争 ⭐⭐⭐⭐

**现象**：用 `a4988_set_speed()` API 时电机不动，裸写寄存器能转。

**根因**：`a4988.c` 内部 `static motor_state_t motor;` 追踪 `is_moving` 标志。自检时用裸寄存器停 PWM (`CR1=0`) 但没更新 `motor.is_moving`。下次调 `a4988_set_speed(500)` 时，函数里判断 `motor.is_moving` 已经是 true（因为自检没清零），跳过了 `PWM_Start()` 调用。

**修复**：最终方案——StartTaskMotor 只调 `HAL_GPIO_WritePin` 和写 `TIM2` 寄存器，不调任何 `a4988_*` API。API 层和裸寄存器层之间不要混用。

**教训**：API 有内部状态时，不要混用裸操作。要么全用 API，要么全用裸寄存器。

---

## Bug #5 — 16 微步太慢看不到 ⭐⭐⭐

**现象**：自检代码跑了，但肉眼看不见电机动。GDB `go` 能看是因为全步 500Hz = 2.5 圈/秒。

**根因**：16 微步 = 3200 步/圈。50Hz 自检 = 50/3200 = **0.015 圈/秒 = 1 圈 64 秒**。根本不是肉眼能看的。

**修复**：自检和执行都先用 `a4988_set_microstep(STEP_FULL)` 切全步。全步 200 步/圈，500Hz = 2.5 圈/秒 = 一眼看清。

**教训**：步进电机有 200 步/圈（全步）和 3200 步/圈（16 微步）两种模式。算速度时微步要除 16。

---

## Bug #6 — 满速启动丢步 ⭐⭐⭐

**现象**：0→500Hz 瞬间启动，电机叫一声不动（"只叫不转"）。GDB `go` 能转是因为微控制器刚从 reset 出来、TIM2 从头计数。

**根因**：步进电机转子有惯性，500Hz = 1.8° × 500 / 秒，要求转子在 2ms 内加速到 900°/s。物理上做不到，丢步。

**修复**：降到 200Hz 非满速场景、最小持续 90ms（约 16°）。更大角度放更多的脉冲自然更快到位。500Hz 只留为未来的加速峰。

**教训**：步进电机不能从静止跳变到高频。要加速至少需要低速启动段。负载大的场景必须用加速曲线。

---

## Bug #7 — TIM2 旧状态不清零 ⭐⭐⭐

**现象**：第一次执行角度 OK，第二次不动。

**根因**：`CCER` 和 `CR1` 用 `&= ~1U` 只清了 bit 0。但 `DIER/CNT/SR/EGR` 的残留值可能影响下次启动。尤其是 `SR` 里的 UIF 标志如果没清，下一次 `PWM_Start` 可能立即触发中断而不是真正输出脉冲。

**修复**：每次启动前 `CR1=0; CCER=0;`（整字清），再完整配置所有寄存器。

**教训**：定时器寄存器是网状依赖的。每次配置前先全清，不要寄希望于增量修改。

---

## Bug #8 — `osDelay(3)` 比 FreeRTOS tick 短 ⭐⭐

**现象**：手动加减速 `for` 循环里用 `osDelay(3)`，300 步的循环瞬间完成，电机根本没转过。

**根因**：FreeRTOS `configTICK_RATE_HZ=1000` → 1 tick = 1ms。`osDelay(3)` ≈ 3ms 没问题...但加上 `a4988_set_speed` 里的 `PWM_Start` 调用时间，3ms 够了吗？不够 — PWM 频繁启停更糟糕。而且 `set_speed()` 有内部 `is_moving` 检查，第一次启、后续改 ARR 不重启。

**修复**：移除手动调速 for 循环，改用固定时长 `osDelay(dur_ms)` 阻塞等。

**教训**：步进电机调速应该交给**定时器中断**做，不应该用软件循环+delay。每 10ms 调一次速就够了，不需要每步都改。

---

## Bug #9 — 后台 FreeRTOS 电机任务抢占 ⭐⭐⭐⭐

**现象**：电机页直接调 `a4988_set_speed(500)`，50ms 后停了。GDB 下看是 `StartTaskMotor` 循环里 `pointer_engine` 杀了电机。

**根因**：`StartTaskMotor` (freertos.c) 是一个一直在跑的 FreeRTOS 任务。它的主循环每 50ms 调 `pointer_engine_update()` → 算 `diff = target_steps - current_steps` → `diff ≤ 10` → `set_speed(0) + enable(false)`。自检完 `pointer_calibrate()` → 两个角度都 0 → diff=0 → 一直调 `enable(false)`。

**修复**：不暂停，改成独立路径——`ui_motor.c` 只发队列消息，`StartTaskMotor` 收到后裸写寄存器驱动。所有操作在同一个任务上下文里做。

**教训**：FreeRTOS 多任务不会自动互斥。搞清楚**谁拥有硬件**（电机任务的 TaskMotor），其他任务只发消息不直接操作硬件。

---

## Bug #10 — DIR 极性误改 ⭐⭐

**现象**：怀疑 B+ B- 接反，把 `a4988_set_direction()` 里的 HIGH/LOW 对调了。结果反而方向乱了。

**根因**：GDB `go` (全步500Hz) 能转正方向 → 硬件没有反接，是微步/速度问题导致的错觉。B+ B- 反接的唯一症状是**所有命令方向都反了，没有例外**。但 GDB `go` 方向是对的 → 线序没问题。

**修复**：恢复 pointer-desk 原版 `dir ? GPIO_PIN_SET : GPIO_PIN_RESET`。

**教训**：改硬件配置前先确定是不是软件问题。GDB 能转 = 软件问题，不要动硬件。

---

## 当前架构（最终正确方案）

```
ui_motor.c (GUI task)
  ├─ on_key: READ PRESSED only, s_running 互斥
  ├─ send_target(): push {angle, MOVE_FAST} to QueueMotorTargets
  └─ motor_update(): poll EvtMotorHandle → s_running=false

        ↓ (FreeRTOS 队列)
        
StartTaskMotor (freertos.c, Motor task)
  ├─ 自检: HAL_GPIO_WritePin + TIM2 裸写, 1500ms
  ├─ 等消息 osWaitForever
  ├─ drain 积压 (only keep last)
  ├─ 0xFF → HAL_GPIO_WritePin(EN, SET) → done
  ├─ else → HAL_GPIO_WritePin(EN, RESET) → TIM2 start
  ├─ while(deadline): 10ms poll DISABLE
  └─ cleanup: HAL_GPIO_WritePin(EN, SET), TIM2 CR1=0 CCER=0
```

**3 条铁律：**
1. PA2(EN) 只用 `HAL_GPIO_WritePin`，不用 BSRR
2. 按键事件只处理 PRESSED，执行中加 running 锁
3. 电机硬件只由一个任务拥有，其他任务只发消息
