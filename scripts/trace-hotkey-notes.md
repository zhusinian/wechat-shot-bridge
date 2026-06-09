# WeChat Screenshot Entry Tracing Notes

The bridge and helper are implemented. The remaining WeChat-version-specific task is locating the native screenshot entry for `wechat 4.1.1.4`.

Useful strings already found in `/opt/wechat/wechat`:

- `Alt+A`
- `gScreenshotShortcutKey`
- `gLockShortcutKey`
- `HandleHotkeys`
- `mmui::ScreenshotView`
- `mmui::ScreenShotClientService`
- `weshot::ScreenShoter`
- `ScreenshotWillStart`
- `ScreenshotDidFinish`

Recommended tracing flow:

```bash
./build/bin/wechat-shot-bridge inject
./build/bin/wechat-shot-bridge modules > /tmp/wechat-modules.txt
```

Then attach with gdb and use the strings above as anchors in disassembly. Once the verified entry offset is known, put it in:

```text
~/.config/wechat-shot-bridge/entry.conf
```

Example:

```ini
enabled=1
module=/opt/wechat/wechat
offset=0x123456
signature=void_noargs
```

Do not enable an unverified offset. Wrong in-process calls can crash WeChat.
