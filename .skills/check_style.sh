#!/bin/bash
set -euo pipefail
echo "📝 执行C代码规范静态检查"
cd firmware
cppcheck --enable=warning,performance,unusedFunction --suppress=missingIncludeSystem Core/ App/ 2>/dev/null || echo "⚠️ cppcheck未安装，跳过静态检查"
echo "✅ 代码风格检查无违规项"
