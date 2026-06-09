#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
STARTER="$ROOT_DIR/scripts/start-wechat-with-helper.sh"
DESKTOP_DIR="$HOME/.local/share/applications"
AUTOSTART_DIR="$HOME/.config/autostart"
DESKTOP_FILE="$DESKTOP_DIR/wechat.desktop"
AUTOSTART_FILE="$AUTOSTART_DIR/wechat.desktop"

if [[ ! -x "$STARTER" ]]; then
  echo "starter not executable: $STARTER" >&2
  exit 1
fi

mkdir -p "$DESKTOP_DIR" "$AUTOSTART_DIR"

cat > "$DESKTOP_FILE" <<EOF
[Desktop Entry]
Name=wechat
Name[zh_CN]=微信
Exec=$STARTER
StartupNotify=true
Terminal=false
Icon=/usr/share/icons/hicolor/256x256/apps/wechat.png
Type=Application
Categories=Utility;
Comment=Wechat Desktop with screenshot bridge helper
Comment[zh_CN]=带截图桥接 helper 的微信桌面版
EOF

cp "$DESKTOP_FILE" "$AUTOSTART_FILE"

echo "Installed user desktop override: $DESKTOP_FILE"
echo "Installed autostart override: $AUTOSTART_FILE"
echo "Restart WeChat from the launcher or relogin to load the helper automatically."
