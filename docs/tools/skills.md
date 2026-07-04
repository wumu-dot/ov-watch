# AI 一键可调用操作技能对照表

指令别名 | 功能说明 | 对应执行脚本
--- | --- | ---
/flash | 完整编译+STLink烧录固件 | .skills/flash.sh
/debug | 拉起OpenOCD+GDB硬件在线调试 | .skills/debug.sh
/check | 全量本地CI编译校验 | ./scripts/ci_local.sh
/style | C代码静态规范扫描 | .skills/check_style.sh

使用约束：代码修改完成、CI通过后主动推荐；运行报错时优先推荐调试技能；仅提供调用建议，不自动执行硬件操作。
