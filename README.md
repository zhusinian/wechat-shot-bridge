# WeChat Shot Bridge

在 Ubuntu GNOME Wayland 下，通过系统快捷键触发微信 Linux 原生截图界面的桥接工具。

这个项目不是第三方截图器，也不是模拟鼠标点击。它会把一个 helper 加载进微信进程，并在微信进程内调用已定位的原生截图入口，从而拉起微信自己的截图 UI。
本产品完全由本人指挥+AI打造 Codex（100%） 如果在使用过程中产生问题请友好交流，因为开源只是觉得有人能用的上，基本功能也没什么问题。

## 免责声明

- 本项目的目的是在微信 Linux 版本官方完成相关适配前，作为临时过渡方案提供截图调用能力；等官方适配后，本项目也就没有继续存在的必要了。
- 本项目仅包含截图调用相关功能；任何脱离该目的的私自使用、扩展或衍生用途，均与本项目无关，相关后果由使用者自行承担。
- 本项目涉及对目标进程进行注入、调用未公开内部接口以及基于特定版本二进制偏移运行，存在功能失效、进程崩溃等风险。
- 使用者应自行评估并承担使用本项目带来的全部风险，包括但不限于系统稳定性、应用兼容性、账号限制及相关数据损失。

## 功能特性

- 使用微信原生截图界面。
- 支持 GNOME 系统快捷键触发。
- 支持运行中 `gdb + dlopen` 注入 helper。
- 支持 `LD_PRELOAD` 随微信启动自动加载 helper。
- 支持通过配置文件控制是否启用内部调用。
- 支持查看微信 PID、模块基址、helper 状态。
- 支持外部内存指针扫描，便于版本适配和逆向验证。

## 当前验证环境

已验证环境：

- Ubuntu 26.04
- GNOME Wayland
- 官方 Linux 微信 `4.1.1.4`
- 微信主程序：`/opt/wechat/wechat`

已验证截图入口配置：

```ini
enabled=1
module=/opt/wechat/wechat
offset=0x47a42f0
signature=async_glib_getter_field_null_i32
getter_offset=0x47a0910
object_field=0x10
arg2=0
```

## 重要限制

- 这些 offset 只对已验证的微信构建可靠。
- 微信版本变化后，`offset`、`getter_offset`、`object_field` 都可能失效。
- 错误调用微信进程内地址可能导致微信崩溃。
- 当前方案依赖微信截图 controller 已初始化。
- 微信重启后，如果第一次 bridge 触发无效，需要先手动触发一次微信原生截图，让 controller 初始化，之后 bridge 触发即可工作。

## 推荐使用方案

这个项目实际建议只按下面两种方式使用。

### 方案一：原生启动 + 手动 inject

特点：

- 微信保持原生启动方式。
- 不改微信桌面启动项。
- 只有在需要截图时，才向当前微信进程注入 helper。

前提：

```bash
sudo sysctl kernel.yama.ptrace_scope=0
```

使用方式：

1. 正常启动微信：

```bash
/usr/bin/wechat
```

2. 微信启动时执行一次：
```bash
./build/bin/wechat-shot-bridge inject
```

3. 需要截图时执行：

```bash
./build/bin/wechat-shot-bridge trigger
```

适合：

- 希望尽量不侵入微信启动流程。
- 不希望改动应用菜单或自启动行为。
- 可以接受系统放开 `ptrace_scope=0`。

### 方案二：包装启动 + 直接 trigger

特点：

- 微信启动时自动通过 `LD_PRELOAD` 加载 helper。
- 后续截图时不需要再执行 `inject`。
- 快捷键脚本可以只保留 `trigger`。

使用方式：

1. 启用包装启动：

```bash
./scripts/manage-wechat-launcher.sh enable
```

2. 之后从应用菜单或自动启动打开微信。

3. 需要截图时直接执行：

```bash
./build/bin/wechat-shot-bridge trigger
```

适合：

- 不想依赖 `ptrace`。
- 希望截图触发流程更简单、更稳定。
- 可以接受微信启动链路被包装。

### 两种方案怎么选

- 想尽量不改微信启动方式：选“原生启动 + 手动 inject”。
- 想更稳定省事，不想每次注入：选“包装启动 + 直接 trigger”。

## 项目结构

```text
.
├── CMakeLists.txt
├── entry.conf                        # 默认截图入口配置
├── helper/
│   └── wechat_hook.cpp              # 注入到微信进程内的 helper
├── scripts/
│   ├── install-gnome-shortcut.sh    # 安装 GNOME 快捷键
│   ├── manage-wechat-launcher.sh    # 管理微信包装启动
│   └── start-wechat-with-helper.sh   # 通过 LD_PRELOAD 启动微信
└── src/
    ├── bridge.cpp                   # CLI、IPC、扫描、命令分发
    ├── injector.cpp                 # gdb + dlopen 注入
    └── wechat_process.cpp           # 查找微信进程
```

## 编译

进入项目目录：

```bash
cd /home/zhusinian/Code/wechat-shot-bridge
```

安装基础构建依赖：

```bash
sudo apt install cmake g++ gdb
```

构建项目：

```bash
cmake -S . -B build
cmake --build build
```

构建产物：

```text
build/bin/wechat-shot-bridge
build/lib/libwechat_shot_helper.so
```

## 配置

默认配置文件在项目根目录：

```text
entry.conf
```

当前已验证配置：

```ini
enabled=1
module=/opt/wechat/wechat
offset=0x47a42f0
signature=async_glib_getter_field_null_i32
getter_offset=0x47a0910
object_field=0x10
arg2=0
```

字段说明：

| 字段 | 说明 |
| --- | --- |
| `enabled` | 是否启用进程内调用。`0` 为关闭，`1` 为开启。 |
| `module` | 目标模块。主程序通常为 `/opt/wechat/wechat`。 |
| `offset` | 实际截图入口函数偏移。当前为 `0x47a42f0`。 |
| `signature` | 调用签名。当前使用异步 GLib 主循环签名。 |
| `getter_offset` | 获取截图 owner/singleton 的函数偏移。 |
| `object_field` | 从 owner 对象中读取 controller 指针的字段偏移。 |
| `arg2` | 传给截图入口的第三个参数，当前为 `0`。 |

## 使用方式

推荐使用“包装启动 + 直接 trigger”，这样微信启动时会自动加载 helper，截图时只需要执行 `trigger`。

### 方式一：包装启动 + 直接 trigger

启用包装启动：

```bash
./scripts/manage-wechat-launcher.sh enable
```

关闭当前微信，重新从应用菜单或自启动打开微信。

确认 helper 已加载：

```bash
./build/bin/wechat-shot-bridge status
```

触发截图：

```bash
./build/bin/wechat-shot-bridge trigger
```

恢复微信原生启动：

```bash
./scripts/manage-wechat-launcher.sh restore
```

### 方式二：原生启动 + 手动 inject

如果不想修改微信启动项，可以保持微信原生启动：

```bash
/usr/bin/wechat
```

微信启动后手动注入 helper：

```bash
./build/bin/wechat-shot-bridge inject
```

触发截图：

```bash
./build/bin/wechat-shot-bridge trigger
```

如果注入被系统限制，需要临时放开 `ptrace`：

```bash
sudo sysctl kernel.yama.ptrace_scope=0
```

## GNOME 快捷键

安装系统快捷键：

```bash
./scripts/install-gnome-shortcut.sh "$PWD/build/bin/wechat-shot-bridge"
```

默认绑定为：

```text
Alt + A
```

快捷键触发的是：

```bash
./build/bin/wechat-shot-bridge trigger
```

如果需要修改快捷键，编辑 `scripts/install-gnome-shortcut.sh` 中的 `SHORTCUT_BINDING` 后重新运行安装脚本。

## 脚本说明

`scripts/` 目录只保留日常使用脚本，不包含重新定位 offset 的逆向脚本。

| 脚本 | 作用 |
| --- | --- |
| `install-gnome-shortcut.sh` | 安装 GNOME 系统快捷键，默认绑定 `Alt + A`。 |
| `manage-wechat-launcher.sh` | 管理微信包装启动，支持 `enable`、`restore`、`status`。 |
| `start-wechat-with-helper.sh` | 通过 `LD_PRELOAD` 启动微信，供包装启动使用，也可手动执行。 |

`manage-wechat-launcher.sh` 修改的是用户级 desktop 文件：

```text
~/.local/share/applications/wechat.desktop
~/.config/autostart/wechat.desktop
```

注意：

- 如果你通过应用菜单或自启动打开微信，包装启动会生效。
- 如果你直接在终端执行 `/usr/bin/wechat`，包装启动不会生效。
- 这些脚本不能用于微信升级后自动检测新的 offset。

## 常用命令

```bash
./build/bin/wechat-shot-bridge pid
./build/bin/wechat-shot-bridge status
./build/bin/wechat-shot-bridge modules
./build/bin/wechat-shot-bridge inject
./build/bin/wechat-shot-bridge trigger
./build/bin/wechat-shot-bridge scan-remote-ptr 0x12345678
```

## 工作原理

整体链路如下：

```text
GNOME 快捷键
  -> wechat-shot-bridge
  -> Unix socket
  -> libwechat_shot_helper.so
  -> GLib 主循环异步回调
  -> 微信进程内截图入口
  -> 微信原生截图 UI
```

`wechat-shot-bridge` 负责查找微信进程、注入 helper、与 helper 通讯。

`libwechat_shot_helper.so` 运行在微信进程内，提供 Unix socket 服务，并根据 `entry.conf` 调用配置好的进程内入口。

当前已验证的调用流程是：

```text
getter_offset=0x47a0910
  -> owner
  -> *(owner + 0x10) 得到 controller
  -> offset=0x47a42f0(controller, nullptr, 0)
```

这个调用通过 `g_idle_add_full` 投递到 GLib 主循环执行，避免从 helper socket 线程直接调用微信内部 UI 逻辑。

## 故障排查

### `helper: not injected`

说明 helper 没有加载进微信进程。

处理方式：

```bash
./build/bin/wechat-shot-bridge inject
```

或者使用 preload 启动：

```bash
./scripts/start-wechat-with-helper.sh
```

### `Could not attach to process`

通常是 Yama ptrace 限制。

临时处理：

```bash
sudo sysctl kernel.yama.ptrace_scope=0
```

### `error: direct call is disabled`

配置文件里 `enabled=0`。

处理方式：

```ini
enabled=1
```

### `error: target module not found`

检查 `module` 是否正确：

```ini
module=/opt/wechat/wechat
```

并确认 helper 是最新构建版本。

### `trigger` 没反应

可能是微信截图 controller 尚未初始化。

处理方式：

1. 手动在微信内触发一次原生截图。
2. 再执行：

```bash
./build/bin/wechat-shot-bridge trigger
```

### 微信崩溃

先关闭进程内调用：

```ini
enabled=0
```

然后正常启动微信。不要继续调用未验证的 offset。

## 安全说明

这个项目会把动态库加载进微信进程，并调用微信进程内的非公开函数。请理解以下风险：

- 微信升级后可能失效。
- 错误地址可能导致微信崩溃。
- 该项目不保证适用于所有发行版、桌面环境或微信版本。

## 开发说明

代码使用 C++17 编写，构建系统为 CMake。

主要组件：

- `wechat-shot-bridge`：命令行工具，运行在微信进程外。
- `libwechat_shot_helper.so`：注入到微信进程内，负责 IPC 和进程内调用。

调试时常用命令：

```bash
cmake --build build
./build/bin/wechat-shot-bridge status
./build/bin/wechat-shot-bridge modules
./build/bin/wechat-shot-bridge trigger
```

## 许可证

当前项目尚未声明许可证。发布到 GitHub 前建议补充 `LICENSE` 文件。
