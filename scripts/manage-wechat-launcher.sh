#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
STARTER="$ROOT_DIR/scripts/start-wechat-with-helper.sh"
DESKTOP_DIR="$HOME/.local/share/applications"
AUTOSTART_DIR="$HOME/.config/autostart"
DESKTOP_FILE="$DESKTOP_DIR/wechat.desktop"
AUTOSTART_FILE="$AUTOSTART_DIR/wechat.desktop"
NATIVE_EXEC="/usr/bin/wechat"

usage() {
  cat <<EOF
Usage: $(basename "$0") <enable|restore|status>

  enable   Wrap launcher/autostart with LD_PRELOAD starter
  restore  Restore launcher/autostart to native /usr/bin/wechat
  status   Show current launcher/autostart Exec targets
EOF
}

write_desktop_file() {
  local target_file="$1"
  local exec_path="$2"
  local comment_en="$3"
  local comment_zh="$4"

  cat > "$target_file" <<EOF
[Desktop Entry]
Name=wechat
Name[zh_CN]=微信
Exec=$exec_path
StartupNotify=true
Terminal=false
Icon=/usr/share/icons/hicolor/256x256/apps/wechat.png
Type=Application
Categories=Utility;
Comment=$comment_en
Comment[zh_CN]=$comment_zh
EOF
}

show_status() {
  for file in "$DESKTOP_FILE" "$AUTOSTART_FILE"; do
    if [[ -f "$file" ]]; then
      local exec_line
      exec_line="$(grep '^Exec=' "$file" || true)"
      echo "$file"
      echo "  ${exec_line:-Exec=<missing>}"
    else
      echo "$file"
      echo "  missing"
    fi
  done
}

enable_wrapper() {
  if [[ ! -x "$STARTER" ]]; then
    echo "starter not executable: $STARTER" >&2
    exit 1
  fi

  mkdir -p "$DESKTOP_DIR" "$AUTOSTART_DIR"
  write_desktop_file "$DESKTOP_FILE" "$STARTER" "Wechat Desktop with screenshot bridge helper" "带截图桥接 helper 的微信桌面版"
  cp "$DESKTOP_FILE" "$AUTOSTART_FILE"

  echo "Enabled wrapped WeChat launcher."
  show_status
}

restore_native() {
  mkdir -p "$DESKTOP_DIR" "$AUTOSTART_DIR"
  write_desktop_file "$DESKTOP_FILE" "$NATIVE_EXEC" "Wechat Desktop" "微信桌面版"
  cp "$DESKTOP_FILE" "$AUTOSTART_FILE"

  echo "Restored native WeChat launcher."
  show_status
}

main() {
  if [[ $# -ne 1 ]]; then
    usage
    exit 1
  fi

  case "$1" in
    enable)
      enable_wrapper
      ;;
    restore)
      restore_native
      ;;
    status)
      show_status
      ;;
    -h|--help|help)
      usage
      ;;
    *)
      usage >&2
      exit 1
      ;;
  esac
}

main "$@"
