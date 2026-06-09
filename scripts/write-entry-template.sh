#!/usr/bin/env bash
set -euo pipefail

CONFIG_DIR="$HOME/.config/wechat-shot-bridge"
CONFIG_FILE="$CONFIG_DIR/entry.conf"

mkdir -p "$CONFIG_DIR"

cat > "$CONFIG_FILE" <<'EOF'
# This file controls the in-process direct call made by libwechat_shot_helper.so.
# Keep enabled=0 until the screenshot entry offset is verified in gdb.

enabled=0
module=/opt/wechat/wechat
offset=0x0
signature=void_noargs

# Supported signatures in the first implementation:
# signature=void_noargs
# signature=bool_noargs
EOF

echo "Wrote $CONFIG_FILE"
