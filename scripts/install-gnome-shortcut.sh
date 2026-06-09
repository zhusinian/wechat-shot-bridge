#!/usr/bin/env bash
set -euo pipefail

BRIDGE_BIN="${1:-$PWD/build/bin/wechat-shot-bridge}"
SHORTCUT_NAME="WeChat Screenshot Bridge"
SHORTCUT_BINDING="<Alt>a"
CUSTOM_PATH="/org/gnome/settings-daemon/plugins/media-keys/custom-keybindings/wechat-shot-bridge/"

if [[ ! -x "$BRIDGE_BIN" ]]; then
  echo "bridge binary not executable: $BRIDGE_BIN" >&2
  exit 1
fi

existing=$(gsettings get org.gnome.settings-daemon.plugins.media-keys custom-keybindings)
if [[ "$existing" == "@as []" ]]; then
  updated="['$CUSTOM_PATH']"
elif [[ "$existing" != *"$CUSTOM_PATH"* ]]; then
  updated="${existing%]} , '$CUSTOM_PATH']"
  updated="${updated/[ /[}"
else
  updated="$existing"
fi

gsettings set org.gnome.settings-daemon.plugins.media-keys custom-keybindings "$updated"
gsettings set org.gnome.settings-daemon.plugins.media-keys.custom-keybinding:"$CUSTOM_PATH" name "$SHORTCUT_NAME"
gsettings set org.gnome.settings-daemon.plugins.media-keys.custom-keybinding:"$CUSTOM_PATH" command "$BRIDGE_BIN trigger"
gsettings set org.gnome.settings-daemon.plugins.media-keys.custom-keybinding:"$CUSTOM_PATH" binding "$SHORTCUT_BINDING"

echo "Installed GNOME shortcut: $SHORTCUT_BINDING -> $BRIDGE_BIN trigger"
