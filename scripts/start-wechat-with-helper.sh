#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
HELPER="${1:-$ROOT_DIR/build/lib/libwechat_shot_helper.so}"

if [[ ! -f "$HELPER" ]]; then
  echo "helper not found: $HELPER" >&2
  exit 1
fi

exec env LD_PRELOAD="$HELPER${LD_PRELOAD:+:$LD_PRELOAD}" /usr/bin/wechat
