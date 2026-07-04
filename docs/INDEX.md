# 项目文档索引（单次会话只读1次）

## 场景快速检索地图
- LVGL界面开发 → App/ui/ 源码、lv_conf.h
- 显示驱动调试 → tools/gdb_debug.md、lv_port_disp.c
- 编译构建报错 → tools/skills.md（/check 命令）
- HardFault死机排查 → tools/gdb_debug.md、troubleshooting/bug_shturl
- 引脚配置变更 → 查看 firmware/Core/Inc/pin_config.h、firmware/Core/Src/stm32f4xx_hal_msp.c
- 功能开发流程 → features/.template.md（FEAT 5 阶段模板）
- 功能开发索引 → features/INDEX.md（主 FEAT + 子 FEAT 总览）
- Bug 登记 → bugs/.template.md

## 现存文档清单
| 文件路径 | 核心摘要 |
| --- | --- |
| tools/gdb_debug.md | STM32 GDB+OpenOCD 硬件调试完整教程 |
| tools/skills.md | /flash /debug /check /style 技能使用说明 |
| features/.template.md | FEAT 功能开发 5 阶段模板（目标→设计→实现→测试→审查）|
| features/FEAT-20260630-001-LVGL移植.md | 🟢 LVGL v9.x 移植与火禾风格界面框架（P1，已完成）|
| features/FEAT-20260702-002-UI架构与按键重构.md | 🔴 表盘→菜单→功能三层架构，7页面状态向量表（P1，未开始）|
| features/INDEX.md | 功能开发索引进度 + 子 FEAT 清单 |
| bugs/.template.md | Bug 登记模板 |
| troubleshooting/bug_shturl | 历史故障复现、根因与修复记录 |
| summary/lessons_summary.md | 经验教训提炼（从 bug 累计生成）|

# 索引维护规则
新增真实业务文档才补充本条目标注，空目录、占位文件不录入；修改文档同步更新对应条目日期。
