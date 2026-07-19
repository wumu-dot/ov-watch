#!/bin/bash
# ov-watch 本地CI门禁脚本：编译校验+故障日志自动匹配
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$REPO_ROOT/firmware"

echo "🔨 启动项目编译校验"
mingw32-make -j6 clean && mingw32-make -j6 all

if [ $? -ne 0 ]; then
    echo "❌ 编译构建失败，自动检索bug_log匹配同类故障"
    ERROR_KEY=$(mingw32-make -j6 2>&1 | grep -E "error|undefined|fault" | head -1)
    if [ -n "$ERROR_KEY" ]; then
        grep -i "${ERROR_KEY:0:40}" ../docs/troubleshooting/bug_shturl 2>/dev/null | head -3 || echo "无匹配历史故障记录"
    fi
    exit 1
fi

echo "✅ 编译构建通过"

# ========== 自动化规范校验 ==========
echo "📋 执行嵌入式规范自动化检查"
PASS_CHECK=1

# 校验1：FreeRTOS最小任务堆栈 ≥128 (CMSIS-RTOS v2)
if [ -f "Core/Inc/FreeRTOSConfig.h" ]; then
    STACK_MIN=$(grep -E "configMINIMAL_STACK_SIZE" Core/Inc/FreeRTOSConfig.h | grep -oE "[0-9]+")
    if [[ -n "$STACK_MIN" && "$STACK_MIN" -lt 128 ]]; then
        echo "❌ 规范违规：configMINIMAL_STACK_SIZE 最小128，当前值：$STACK_MIN"
        PASS_CHECK=0
    fi
fi

# 校验2：HSE晶振频率合理区间 4M~25M
if [ -f "Core/Inc/stm32f4xx_hal_conf.h" ]; then
    HSE_VAL=$(grep "HSE_VALUE" Core/Inc/stm32f4xx_hal_conf.h | grep -oE "[0-9]+" | head -1)
    if [[ -n "$HSE_VAL" && ( "$HSE_VAL" -lt 4000000 || "$HSE_VAL" -gt 25000000 ) ]]; then
        echo "❌ 规范违规：HSE_VALUE需在4M~25M区间，当前值：$HSE_VAL"
        PASS_CHECK=0
    fi
fi

if [ "$PASS_CHECK" -eq 0 ]; then
    echo "❌ 自动化规范校验失败，请对照lessons_summary.md修改配置"
    exit 1
fi
echo "✅ 全部自动化规范校验通过"

# ========== CLAUDE.md 文档漂移检查 ==========
echo "📋 检查 CLAUDE.md 文档一致性"
bash "$REPO_ROOT/scripts/check-doc-drift.sh" "$REPO_ROOT/firmware/" "$REPO_ROOT/CLAUDE.md" || { echo "❌ 文档漂移！"; exit 1; }

# 可按需开启单元测试、静态代码检查
# mingw32-make test
# cppcheck --enable=warning,performance Core/ App/

echo "✅ 全量CI校验完成"
exit 0
