# duilib_demo

一个**自包含、可直接分发**的 duilib 插件组件开发工程，支持 **Windows / Linux / macOS / FreeBSD** 跨平台编译。

把整个 `duilib_demo` 目录打包发给别人，对方装好编译工具链后，
在命令行执行对应平台的编译脚本即可一次编译成功。

---

## 效果图

主窗口（4 面板左右/上下分割布局）与「插件中心」对话框，组件之间通过宿主消息总线联动：

![插件组件示例效果图](test.png)

上图中：左侧「加法节点」输入 12 + 30 点计算后，结果广播给右侧「结果节点」显示 42；
「消息监视器」同时收到 `[add_result] 42` 消息；底部「简单图表」可点「随机数据」刷新柱状图。

---

## 1. 目录结构

```
duilib_demo/
├── build.bat                     Windows 一键编译脚本
├── build_linux.sh                Linux 编译脚本
├── build_macos.sh                macOS 编译脚本
├── CMakeLists.txt                顶层工程：平台检测 + 全局设置 + duilib 运行时 + 资源部署
├── test.png                      README 效果图（运行截图）
├── cmake/
│   └── fix_exports.cmake         从源码重建 duilib 时清理导出表
├── src/                          应用与插件源码（可自由修改、二次开发）
│   ├── CMakeLists.txt
│   ├── plugin_sdk/               插件 SDK：NodeBase.h / CNodeBaseUI.h / PluginApi.h
│   ├── host/                     宿主程序 plugin_center
│   │   ├── main_windows.cpp      Windows 入口（wWinMain）
│   │   ├── main_linux.cpp        Linux 入口（main）
│   │   ├── main_macos.cpp        macOS 入口（main + CFRunLoop）
│   │   ├── main_freebsd.cpp      FreeBSD 入口（main）
│   │   ├── MainForm.*            分割布局 + 组件安装 + 布局保存/还原
│   │   ├── TabViewForm.*         页签窗口：按配置还原成独立弹框页面
│   │   ├── TabListForm.*         打开页签对话框（列出 config/tabs 下的配置）
│   │   └── *.xml                 主窗口 / 插件中心 / 页签窗口 / 页签列表 布局
│   ├── plugin_a/                 插件 A：CClockUI / CLedUI / CAddNodeUI
│   ├── plugin_b/                 插件 B：CNotePadUI / CChartUI / CResultNodeUI / CMessageLogUI
│   └── layouts/                  7 个组件的 XML 布局（组件从 XML 加载，不在代码里创建控件）
├── thirdparty/                   框架 SDK（一般不需要改动）
│   ├── duilib/                   duilib 完整源码 + 全部头文件（跨平台）
│   │   ├── duilib_config.h       平台检测（Win/Linux/macOS/FreeBSD）
│   │   ├── duilib_config_*.h     各平台专用配置头文件
│   │   ├── lib/Debug/            Windows 预编译导入库 duilib.lib + 4 个图像静态库
│   │   ├── bin/duilib.dll        Windows 预编译 UI 运行时（Debug x64 /MDd）
│   │   └── resources/            主题、字体、语言等运行资源
│   ├── skia/                     【可选】Skia 精简 SDK，仅"从源码重建 duilib"时需要
│   └── cmake/                    原仓库 cmake 辅助文件（跨平台模块）
├── build/                        CMake 生成的构建目录（自动生成）
│   ├── vs2022_x64/               Windows VS 解决方案
│   ├── linux_x64/                Linux 构建目录
│   └── macos_x64/                macOS 构建目录
└── output/                       ★ 所有编译与运行产物
    ├── plugin_center(.exe)       宿主程序
    ├── duilib(.dll/.so/.dylib)   UI 运行时
    ├── plugins/                  插件目录
    │   ├── PluginA(.dll/.so/.dylib)
    │   └── PluginB(.dll/.so/.dylib)
    └── resources/                （themes / fonts / lang / plugins/components/*.xml）
```

## 2. 跨平台支持概览

| 平台 | 编译器 | 窗口系统 | 入口点 | 插件扩展名 | 预编译duilib |
|------|--------|----------|--------|-----------|-------------|
| Windows | MSVC 2022 | Win32 API | `wWinMain` | `.dll` | 支持（模式A） |
| Linux | GCC / Clang | SDL3 + X11 | `main` | `.so` | 不支持（强制模式B） |
| macOS | Clang | SDL3 + Cocoa | `main` | `.dylib` | 不支持（强制模式B） |
| FreeBSD | GCC / Clang | SDL3 + X11 | `main` | `.so` | 不支持（强制模式B） |

**跨平台实现要点：**

- **平台检测**：`CMakeLists.txt` 通过 `CMAKE_SYSTEM_NAME` 检测平台，设置 `DUILIB_DEMO_OS_*` 变量
- **入口点分离**：每个平台有独立的 `main_*.cpp`，通过预处理器宏 `#if defined(...)` 隔离
- **动态库加载**：Windows 用 `LoadLibraryW/GetProcAddress/FreeLibrary`，其他平台用 `dlopen/dlsym/dlclose`
- **导出符号**：Windows 用 `__declspec(dllexport)`，其他平台用 `__attribute__((visibility("default")))`
- **非 Windows 平台**默认启用 SDL3（duilib 的窗口/事件系统），并强制从源码构建 duilib

## 3. 快速开始

### Windows

```bat
cd /d I:\跨平台\duilib_demo
build.bat
```

编译完成后直接运行 `output\plugin_center.exe`（或用 VS2022 打开
`build\vs2022_x64\duilib_demo.sln` 设断点调试，调试工作目录设为 `output`）。

脚本参数：

| 参数 | 作用 |
|------|------|
| 无参数 | 生成解决方案 + 编译 Debug x64（默认模式，使用预编译 duilib.dll） |
| `/NoBuild` | 只生成 VS 解决方案，不编译 |
| `/RebuildDuilib` | 从 `thirdparty/duilib` 源码重建 duilib.dll（需要 `thirdparty/skia`） |
| `/Clean` | 先删除 `build/` 再重新生成 |

### Linux

```bash
cd /path/to/duilib_demo
chmod +x build_linux.sh
./build_linux.sh Debug
```

**前置依赖：**

```bash
# Ubuntu / Debian
sudo apt install build-essential cmake libsdl3-dev libfreetype-dev libfontconfig-dev libx11-dev

# Fedora / RHEL
sudo dnf install gcc-c++ cmake SDL3-devel freetype-devel fontconfig-devel libX11-devel
```

编译完成后运行 `output/plugin_center`。

### macOS

```bash
cd /path/to/duilib_demo
chmod +x build_macos.sh
./build_macos.sh Debug
```

**前置依赖：**

```bash
brew install cmake sdl3
```

编译完成后运行 `output/plugin_center`。

### FreeBSD

```bash
cd /path/to/duilib_demo
cmake -S . -B build/freebsd_x64 -DCMAKE_BUILD_TYPE=Debug
cmake --build build/freebsd_x64 -j$(nproc)
```

**前置依赖：**

```bash
sudo pkg install cmake sdl3 freetype2 fontconfig
```

## 4. 两种构建模式

| | 默认模式（Windows推荐） | 从源码重建模式 |
|---|---|---|
| 编译内容 | 只编译 host / PluginA / PluginB | 额外从源码编译整个 duilib |
| 是否需要 Skia | **不需要** | 需要 `thirdparty/skia` |
| 是否需要 duilib 源码 | 只读头文件 | 参与编译 |
| 耗时 | 秒级 | 数分钟 |
| 适用场景 | 应用 / 插件开发、分发给第三方 | 需要修改框架本身 |
| Windows | 可选（默认关闭） | 可选（`/RebuildDuilib`） |
| Linux/macOS/FreeBSD | — | **强制开启**（无预编译运行时） |

`thirdparty/duilib` 里同时放了**完整源码**和**Windows预编译运行时**：
Windows 平时开发只用头文件 + `duilib.lib` + `duilib.dll`；改框架时切到重建模式。
非 Windows 平台始终从源码构建。

## 5. 关于 Skia 依赖（重要）

**问：依赖 Skia 的话，是否只要把编译好的 Skia 和相关依赖放进 thirdparty 就行了？**

分两种情况：

### 情况 A：Windows 上只做应用 / 插件开发（默认模式）—— 完全不需要 Skia

Skia 以及 cximage / webp / png / zlib 已经**静态链接进 `duilib.dll`**。
应用侧只链接 `thirdparty/duilib/lib/Debug/duilib.lib`（导入库），
运行时只需要同目录的 `duilib.dll`，**既不需要 skia.lib，也不需要 Skia 头文件**。
所以给别人分发时，哪怕把 `thirdparty/skia` 整个删掉，`build.bat` 依然能编译成功。

### 情况 B：从源码重编 duilib —— 只放 `.lib` 不够

还必须同时具备三类文件（本包已全部放在 `thirdparty/skia`）：

1. **编译好的库**：
   - Windows：`out/llvm.x64.debug.md/` 下的
     `skia.lib / svg.lib / skshaper.lib / skottie.lib / sksg.lib / jsonreader.lib`
     （以及 `thirdparty/duilib/lib/Debug/` 下 4 个图像静态库）。
   - Linux/macOS/FreeBSD：`out/{compiler}.{arch}.{debug|release}/` 下的对应库文件，
     例如 `out/llvm.x64.debug/` 或 `out/gcc.x64.release/`。
2. **Skia 头文件**：`include/`、`src/`、`modules/`、`third_party/`、`tools/` 下的 `.h`。
   因为 duilib 源码里大量使用 `#include "include/core/SkCanvas.h"` 这类相对 Skia 根目录的写法，
   且 `duilib/CMakeLists.txt` 把 Skia 根目录加入了 `include_directories`。
3. **被 duilib 直接编译的 Skia 源文件**：
   - `tools/window/WindowContext.cpp`
   - `tools/window/GLWindowContext.cpp`
   - Windows 额外需要：`tools/ganesh/gl/win/SkWGL_win.cpp`（及配套头文件）

**其他注意点：**

- **不需要重新编译 Skia**，也不需要 GN/Ninja；直接复用编译产物即可。
- **Windows 不需要 SDL3**：Windows 下 `DUILIB_ENABLE_SDL` 默认关闭。
- **非 Windows 平台需要 SDL3**：duilib 在 Linux/macOS/FreeBSD 上使用 SDL3 作为窗口和事件系统。
- **CRT 必须一致**（Windows）：本工程统一 `/MDd`（Debug 动态 CRT），Skia 库用的是 `llvm.x64.debug.md`
  这套 `/MDd` 版本。若换成 `/MTd` 静态 CRT 的 Skia，跨模块分配/释放会触发堆崩溃。
- **CEF / WebView2**：插件示例的 duilib 已排除 CEF/WebView2 源码，运行时不依赖 `libcef.dll`。
- Windows 本机只编译了 Debug x64 的 Skia，所以本工程提供 **Debug x64** 运行时；
  要出 Release 包，需另行准备 `/MD` 版本的 Skia 与图像库并重新编译 duilib.dll。

## 6. 保存 / 打开页签

主窗口工具栏新增两个按钮，用来把"拼好的页面"存下来、再原样打开：

- **保存页签**：把当前分割布局（分割方向、拖拽后的比例、每个面板里的组件类名）
  保存为配置文件。默认目录 `output/config/tabs/`，扩展名 `.tab`，也可另存到任意位置。
- **打开页签**：弹出已保存页签列表，选中后**新开一个窗口**，按配置重建完整页面
  （递归分割树 + 组件 + 比例）。组件之间通过宿主消息总线联动，**跨窗口同样生效**。
  列表里还支持"浏览配置..."打开任意位置的配置，以及"删除"。

页签配置是纯文本（UTF-8），可手工编辑：

```
# duilib_demo tab layout v1
split v 0.5500          # 上下分割，上面占 55%
  split h 0.5000        # 上排左右各半
    leaf CAddNodeUI     # 左：加法节点
    leaf CResultNodeUI  # 右：结果节点
  split h 0.4500
    leaf CMessageLogUI  # 左下：消息监视器
    leaf -              # 右下：空面板（占位）
```

- `split h|v ratio`：水平(h) / 垂直(v) 分割，`ratio` 是第一个面板占比（0.05~0.95）
- `leaf <组件类名>`：叶子面板放哪个组件；`leaf -` 表示空面板
- 缩进 2 个空格表示层级，可无限嵌套

自带示例 `output/config/tabs/sample_three_panels.tab`（上下分割 + 4 面板），
点"打开页签"即可直接体验。

注意：

- 页签窗口与主窗口共用同一套插件和消息总线，组件联动（加法→结果、消息监视器）是通的。
- 主窗口关闭时会先销毁所有页签窗口里的组件，再卸载插件 DLL，避免跨模块析构崩溃。
- 配置里的组件类名必须已在插件注册表中，否则该面板显示"组件不可用：<类名>"。

## 7. 二次开发

- **加组件**：在 `src/plugin_a/`（或 `plugin_b/`）新增 `CXxxUI.h/.cpp`，
  在 `src/layouts/` 新增同名 `CXxxUI.xml`（组件通过 `LoadLayout` 从 XML 加载控件），
  把 `.cpp` 加入对应 `CMakeLists.txt`，并在 `PluginX.cpp` 里调用 `RegisterComponent`。
- **加插件**：复制 `src/plugin_a/` 为 `src/plugin_c/`，在 `src/CMakeLists.txt` 里 `add_subdirectory(plugin_c)`，
  部署到 `output/plugins/`（宿主按相对 exe 目录的 `plugins/*` 加载，扩展名随平台自动适配）。
- **改布局/主题**：改 `thirdparty/duilib/resources/themes/`，重新构建会同步到 `output/resources`。
- **组件间通信**：`PostNodeMessage` 广播 → `INodeReceiver::OnNodeMessage` 接收，
  `CMessageLogUI` 订阅全部消息；`wParam/lParam` 可携带附加数据。

## 8. 分发清单与运行环境

### Windows 分发

- 分发时**必须**包含：`build.bat`、`CMakeLists.txt`、`cmake/`、`src/`、`thirdparty/duilib/`。
  `thirdparty/skia/` 只在对方需要改 duilib 源码时才需要（可省略以减小体积）。
  `build/`、`output/` 是生成物，可删可留（留着对方可以直接运行已编译好的 exe）。
- 目标机器需 **VS2022 + CMake**（VS2022 自带 CMake）；因运行时是 Debug /MDd，
  还需 VS2022 附带的调试版 CRT。纯运行且无 VS2022 的机器请使用 Release 版本。

### Linux / macOS / FreeBSD 分发

- 分发时**必须**包含：`build_linux.sh`（或 `build_macos.sh`）、`CMakeLists.txt`、`cmake/`、`src/`、`thirdparty/duilib/`、`thirdparty/skia/`。
  非 Windows 平台没有预编译运行时，**必须包含 `thirdparty/skia/`**。
- 目标机器需安装：CMake、C++ 编译器（GCC/Clang）、SDL3 开发库、freetype、fontconfig、X11（Linux/FreeBSD）。
- macOS 额外需要 Xcode Command Line Tools。

### 通用注意

- 不要把 `output/resources` 删掉：窗口 XML、组件 XML、字体、主题色都在其中。
- 插件扩展名随平台自动适配：Windows `.dll`、Linux `.so`、macOS `.dylib`。
## 相关链接
1. Skia的编译文档库，点击访问：[skia_compile](https://github.com/rhett-lee/skia_compile) ：    
2. 本项目是直接在NIM_Duilib_Framework项目的基础上继续开发的，项目地址：[NIM_Duilib_Framework](https://github.com/netease-im/NIM_Duilib_Framework/)
3. NIM_Duilib_Framework项目是基于duilib开发的，项目地址：[duilib](https://github.com/duilib/duilib)