# Simple Chinese Input

Chinese input for Skyrim SE/AE. Version 1.0.0.

## English

### Overview

Simple Chinese Input is a single-purpose SKSE64 plugin that lets Skyrim's in-game text fields, including the console, accept Chinese text through the local Windows input method. It uses the Windows IME for composition and candidates, but draws a compact preview inside the game instead of showing the native Windows IME windows. This avoids the native candidate window and the screen flicker it can cause.

The plugin is one DLL. It contains no ESP/ESL/BSA, no Papyrus scripts, no MCM or settings menu, and no visible separate input window. Committed characters are inserted directly into the focused game text field.

### Features

- Native Windows Chinese input, including TSF-based input methods such as Microsoft Pinyin, with candidate selection by number keys.
- The IME runs on its own STA message thread and hidden host window, so it does not depend on the game main thread's COM apartment state.
- In-game ImGui preview with a compact Morandi palette: sage green background, cream text, and a dusty-rose selection bar.
- Composition and candidate preview only while text is being composed; when idle, no preview draw call is submitted.
- Preview uses an installed Chinese system font when available and scales with the game's actual client height.
- Committed Unicode text goes straight into the active Skyrim text entry field.
- No visible native Windows IME window, separate input box, clipboard paste, or Windows-key unlocking.
- A single 755 KB DLL. No ESP load-order entry, no Papyrus scripts, and no MCM.
- DirectInput keyboard handling uses non-exclusive mode so the Windows IME can receive keys. This is intentional.

### Requirements

- Skyrim Special Edition 1.5.97 or Skyrim Anniversary Edition 1.6.x. Skyrim VR is not supported.
- SKSE64 matching your game version.
- Address Library for SKSE Plugins.
- Microsoft Visual C++ 2015–2022 Redistributable (x64), if it is not already installed; the plugin uses the shared VC++ runtime.
- A working Chinese Windows input method.
- A game font that can display Chinese characters. The plugin does not replace the game font; if committed text shows as boxes, install a Chinese-capable font.
- SSE Display Tweaks and ConsoleUtilSSE NG are **not** required.

Notes: AE 1.6.x is built as a supported target, but this release has not been separately tested on AE. VR requires different runtime addresses and headset rendering and is outside this release's scope.

### Mod conflicts and compatibility

- **Disable the original Skyrim Input Method mod** (`SkyrimInputMethod.dll`). Both plugins install IME hooks; running them together can produce duplicated input or candidate lists. This plugin checks for `SkyrimInputMethod.dll` while loading and again at SKSE `PostLoad`. If it detects that mod, it disables its own IME hooks and writes a message to the log. Disabling the other mod is still the correct setup.
- UI mods that own their own text-entry widgets and IME handling (for example Lifecast on Magelight UI) keep their own input path. This plugin only handles Skyrim's native text entry and does not draw a second preview for those UI frameworks.
- ConsoleUtilSSE NG is not required and is not a substitute for this plugin. Its functions execute console commands, read/print console messages, and get/set the selected reference; they cannot write characters into the focused text field.
- SSE Display Tweaks is a soft dependency only; see the scaling section below.

### Installation and use

1. Install this archive with MO2 or another mod manager.
2. Disable the original Skyrim Input Method mod. 
3. Enable Simple Chinese Input and launch the game through SKSE64.
4. Open the console or another text field, switch to your Chinese input method, type pinyin, and confirm candidates as usual. Committed characters are inserted into the focused text field.

The archive contains:

```text
SKSE\Plugins\SimpleChineseInput.dll
README.md
LICENSE.txt
THIRD_PARTY_LICENSES.txt
```

No ESP or ESL plugin, no BSA, and no Papyrus scripts are installed. No ESP/ESL load-order slot is used.

Log: `Documents\My Games\Skyrim Special Edition\SKSE\SimpleChineseInput.log`

### Preview scaling and SSE Display Tweaks

The base preview scale is calculated from the game's actual client height when the renderer initializes. At 1080p the base factor is 1.0; the height factor is clamped to 0.75–2.0, and the final scale is clamped to 0.6–2.5.

SSE Display Tweaks is not required. The plugin does not parse its resolution settings; it uses the game window's actual client height. If SSE Display Tweaks changes the window resolution at launch, the resulting client height is used automatically. The scale is computed at startup, so restart the game after changing resolution.

If SSE Display Tweaks is installed, you can add an optional multiplier section at the end of `Data\SKSE\Plugins\SSEDisplayTweaks.ini`:

```ini
[SimpleChineseInput]
Scale=0.85
```

`Scale` accepts 0.5–2.0 and multiplies the automatic resolution factor. A missing file, missing section, or out-of-range value falls back to `Scale=1.0`. The plugin only reads this optional section; it never modifies `SSEDisplayTweaks.ini`.

### Building from source

Source build dependencies:

- Visual Studio 2019 or newer, x64, with the C++20 toolchain
- CMake 3.21 or newer and Ninja
- vcpkg packages `spdlog`, `detours`, and `rapidcsv`
- CommonLibSSE-NG 3.7.0
- Dear ImGui 1.91.8

Run from an x64 developer command prompt in the source root:

```cmd
vcpkg install spdlog detours rapidcsv --triplet x64-windows-static-md
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE="C:\vcpkg\scripts\buildsystems\vcpkg.cmake" -DVCPKG_TARGET_TRIPLET=x64-windows-static-md -DCOMMONLIB_SSE_DIR="C:\CommonLibSSE-NG"
cmake --build build
```

Replace `C:\vcpkg` and `C:\CommonLibSSE-NG` with your local paths. The DLL is written to `build\bin\SimpleChineseInput.dll`.

When using CommonLibSSE-NG 3.7.0 with Visual Studio 2019, remove the unconditional `#include <format>` from `include\SKSE\Impl\PCH.h` in the CommonLibSSE-NG checkout. No other edits to that checkout are required.

### Credits and license

Simple Chinese Input is a minimal no-GUI fork of [SkyrimInputMethod](https://github.com/Kerite/SkyrimInputMethod) by ColaTea, used under the MIT License. The IME hooks, window procedure, DirectInput compatibility handling, TSF integration, and Skyrim input injection logic are derived from that project, with features removed.

The in-game preview uses Dear ImGui 1.91.8 by Omar Cornut and contributors: <https://github.com/ocornut/imgui>.

License: MIT. See `LICENSE.txt` and `THIRD_PARTY_LICENSES.txt` in the archive for the license and third-party notices. Full source code is provided in the separate source archive.

## 中文

### 简介

Simple Chinese Input 是一个单功能的 SKSE64 插件，让《上古卷轴5：天际》特别版/周年纪念版的游戏内文本输入区域（包括控制台）可以通过本地 Windows 输入法输入中文。插件使用 Windows 输入法处理组字和候选，但在游戏内绘制紧凑的预览，不显示 Windows 原生输入法窗口，从而避开原生候选窗及其可能造成的闪屏。

本插件只有一个 DLL，不包含 ESP/ESL/BSA、Papyrus 脚本、MCM 或设置菜单，也没有可见的独立输入窗口。确认提交的字符会直接写入当前获得焦点的游戏文本框。

### 特点

- 使用本地 Windows 中文输入法，包括微软拼音等 TSF 输入法，支持数字键选字。
- 输入法运行在插件自建的 STA 消息线程和隐藏宿主窗口中，不依赖游戏主线程的 COM 套间状态。
- 游戏内 ImGui 预览，采用紧凑的莫兰迪配色：鼠尾草绿背景、米白文字、灰粉选中条。
- 只在组字或候选存在时绘制预览；空闲时不提交预览绘制。
- 预览优先使用系统中文字体，并随游戏实际客户区高度缩放。
- 提交的 Unicode 文本直接进入当前获得焦点的游戏文本框。
- 不显示原生 Windows 输入法窗口，不提供独立输入框、剪贴板粘贴或解锁 Windows 键等功能。
- 单个 755 KB 的 DLL，无需 ESP 加载顺序项、Papyrus 脚本或 MCM。
- 为了让 Windows 输入法接收按键，DirectInput 键盘使用非独占模式；这是预期行为。

### 要求

- 天际特别版 1.5.97 或周年纪念版 1.6.x。不支持天际 VR。
- 与游戏版本匹配的 SKSE64。
- Address Library for SKSE Plugins。
- Microsoft Visual C++ 2015–2022 可再发行组件包（x64），若系统尚未安装；本插件使用共享 VC++ 运行库。
- 一个可用的中文 Windows 输入法。
- 游戏字体能够显示中文字符。插件不替换游戏字体；若提交中文后显示为方块，请安装包含中文字形的字体。
- **软需求** SSE Display Tweaks，也**不需要** ConsoleUtilSSE NG。

说明：AE 1.6.x 是已构建的目标平台，但本版本尚未在 AE 上单独实机测试。VR 需要独立的运行时地址和头显内渲染路径，不在本版本支持范围内。

### 模组冲突与兼容性

- **必须禁用原版 Skyrim Input Method 模组**（`SkyrimInputMethod.dll`）。两个插件都会安装输入法钩子，同时启用来回产生重复输入或重复候选列表。本插件会在加载时以及 SKSE `PostLoad` 时检测 `SkyrimInputMethod.dll`；检测到后会停用自己的输入法钩子并写入日志。即便如此，正确做法仍是禁用该模组。
- 由其他 UI 框架自行管理文本框和输入法处理的界面（例如 Magelight UI 上的 Lifecast）保留各自的输入路径。本插件只处理原版游戏的文本输入，不会为这些 UI 框架绘制第二份候选预览。
- 不需要 ConsoleUtilSSE NG。其函数仅用于执行控制台命令、读写控制台消息以及在控制台中设置选中引用，不能向当前获得焦点的文本框写入字符。
- SSE Display Tweaks 仅作为可选软前置，详见下面的缩放说明。

### 安装与使用

1. 用 MO2 或其他模组管理器安装本模组。
2. 禁用原版 Skyrim Input Method 模组（如果有）。
3. 启用 Simple Chinese Input，并通过 SKSE 启动游戏。
4. 打开文本输入区域，切换到中文输入法，正常输入拼音并确认候选字。提交的字符会进入当前文本框。

压缩包内容：

```text
SKSE\Plugins\SimpleChineseInput.dll
README.md
LICENSE.txt
THIRD_PARTY_LICENSES.txt
```

不安装 ESP/ESL 插件、BSA 或 Papyrus 脚本，也不占用 ESP/ESL 加载顺序槽位。

日志：`Documents\My Games\Skyrim Special Edition\SKSE\SimpleChineseInput.log`

### 预览缩放与 SSE Display Tweaks

基础预览比例在渲染器初始化时根据游戏实际客户区高度计算。1080p 下基础比例为 1.0；高度系数限制在 0.75–2.0，最终比例限制在 0.6–2.5。

不需要安装 SSE Display Tweaks。本插件不解析它的分辨率设置，而是使用游戏窗口的实际客户区高度。如果 SSE Display Tweaks 在启动时改变了窗口分辨率，计算会使用变化后的客户区高度。比例在启动时计算一次，修改分辨率后请重启游戏。

如果已安装 SSE Display Tweaks，可以在 `Data\SKSE\Plugins\SSEDisplayTweaks.ini` 末尾加入可选的倍率段落：

```ini
[SimpleChineseInput]
Scale=0.85
```

`Scale` 允许 0.5–2.0，作为自动分辨率比例的额外倍率。文件不存在、段落不存在或数值超出范围时，回退为 `Scale=1.0`。插件只读取这个可选段落，不会修改 `SSEDisplayTweaks.ini`。

### 构建说明

源码构建依赖：

- Visual Studio 2019 或更新版本，x64，支持 C++20 的工具链
- CMake 3.21 或更新版本，以及 Ninja
- vcpkg 包 `spdlog`、`detours`、`rapidcsv`
- CommonLibSSE-NG 3.7.0
- Dear ImGui 1.91.8

在源码根目录打开 x64 开发者命令提示符后执行：

```cmd
vcpkg install spdlog detours rapidcsv --triplet x64-windows-static-md
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE="C:\vcpkg\scripts\buildsystems\vcpkg.cmake" -DVCPKG_TARGET_TRIPLET=x64-windows-static-md -DCOMMONLIB_SSE_DIR="C:\CommonLibSSE-NG"
cmake --build build
```

请将命令中的 `C:\vcpkg` 和 `C:\CommonLibSSE-NG` 替换为你本地的实际路径。DLL 输出到 `build\bin\SimpleChineseInput.dll`。

使用 Visual Studio 2019 搭配 CommonLibSSE-NG 3.7.0 时，需移除 CommonLibSSE-NG 中 `include\SKSE\Impl\PCH.h` 里无条件的 `#include <format>`；该仓库本身不需要其他修改。

### 来源与许可

Simple Chinese Input 是基于 [SkyrimInputMethod](https://github.com/Kerite/SkyrimInputMethod)（作者 ColaTea，MIT 许可）制作的精简无界面分支。输入法钩子、窗口过程、DirectInput 兼容处理、TSF 接入和天际输入注入逻辑均源自该项目，并移除了其中的额外功能。

游戏内预览使用 Omar Cornut 及贡献者开发的 Dear ImGui 1.91.8：<https://github.com/ocornut/imgui>。

许可：MIT。许可证与第三方声明见压缩包内的 `LICENSE.txt` 和 `THIRD_PARTY_LICENSES.txt`。完整源码见单独的源码压缩包。
