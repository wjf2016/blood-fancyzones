<div align="center">

<img src="website/assets/logo.png" alt="Blood FancyZones" width="84" height="84">

# Blood FancyZones

**基于 [Blood](https://blood-lang.org) 编程语言构建的极致轻量 Windows 窗口布局管理器。**

还原 PowerToys FancyZones 熟悉体验 —— 单文件仅 **360 KB**，打开编辑器私有内存 **< 9 MB**。

[English](README.md) · [简体中文](README.zh-CN.md) · [官方网站](https://wjf2016.github.io/blood-fancyzones/) · [下载 v1.0.0](https://github.com/wjf2016/blood-fancyzones/releases/tag/v1.0.0)

</div>

---

<p align="center">
  <img src="website/assets/preview-zh.png" alt="Blood FancyZones 编辑器（简体中文）" width="88%">
</p>

## 与 PowerToys FancyZones 对比

| 对比项 | PowerToys FancyZones（本机实测） | Blood FancyZones |
| :--- | :--- | :--- |
| **体积 / 安装包** | 仅 FancyZones 模块约 2.6 MB，整个 PowerToys 目录 **1,062 MB** | 单文件 EXE **360.50 KB** / 双语 NSIS 安装包 **263.71 KB** |
| **运行架构** | .NET Runtime + WPF / WinUI 3 + Windows App SDK | 原生 x86-64 机器码（Blood + Win32 + GDI+） |
| **内存占用（编辑器打开）** | 后台宿主 + 独立 WPF 编辑器进程 | 私有内存 **8.86 MB** / 工作集 **18.63 MB** |
| **内置模板** | 6 个内置模板 | **8 个内置模板**（新增 **垂直二等分**、**水平二等分**） |
| **默认边距与间距** | 外边距与内间距均为 16 px | **屏幕外边距 0 px** + **窗口默认间距 4 px** |
| **多语言** | 跟随 PowerToys 设置 | 自动匹配系统语言（**简体中文**，其余默认**英文**） |

> *以上数据在 Windows 10/11 x86-64 环境使用 Blood 0.0.28 与 NSIS LZMA 压缩实测得到。*

## 核心特性

- **8 大内置模板**（首次启动自定义区为空）：
  `无布局`、`焦点`、`列`、`行`、`网格`、`“优先级”网格`、**`垂直二等分`**、**`水平二等分`**。
- **最大化屏幕显示面积**：
  区域紧贴屏幕工作区四周（外边距 **`0 px`**），相邻窗口之间默认仅保留 **`4 px`** 细缝，减少无效留白。
- **物理屏幕高亮边框与实时分割预览**：
  - 编辑器中选中某个显示器时，对应物理屏幕四周显示 **`3 px` 亮黄色高亮细边框**（鼠标穿透置顶）。
  - 选中模板或自定义布局时**不自动移动/调整当前屏幕窗口**，而是在编辑器下方实时显示该模板的半透明分割预览框。
- **完整自定义布局编辑器**：
  - **网格编辑器**：悬停虚线预览、左键拆分（按住 `Shift` 切换横/竖拆分）、拖拽分割线调整比例、`Ctrl + 左键` 多选合并、右键删除、撤销/重做。
  - **画布编辑器**：自由拖拽移动、边缘/角落手柄缩放、支持重叠区域、复制/删除。
- **兼容 PowerToys FancyZones 配置**：
  使用独立配置目录 `%LOCALAPPDATA%\BloodFancyZones\`，绝不修改原有 PowerToys 配置；在“设置”或托盘菜单中支持一键从 `%LOCALAPPDATA%\Microsoft\PowerToys\FancyZones\` 导入配置。
- **精准窗口吸附与多显示器支持**：
  Per-Monitor V2 DPI 感知、DWM 透明阴影边框精确补偿（`DWMWA_EXTENDED_FRAME_BOUNDS`）、可选禁用 Win11 圆角、拖动半透明、跨显示器跨越区域、4 种重叠判定算法（最小 / 最大 / 距离中心最近 / 循环）。
- **程序与安装包均支持中英双语**：
  自动调用 `GetUserDefaultUILanguage()` 匹配（简体中文 `zh-CN` / `zh-SG` 显示中文，其它语言一律默认英文），软件设置面板支持手动切换 `跟随系统语言` / `简体中文` / `English`。

## 默认快捷键

| 快捷键 | 功能 |
| :--- | :--- |
| `` Win + ` `` | 打开 FancyZones 编辑器 |
| `Shift + 拖动窗口` | 激活区域高亮并吸附 |
| 拖动时按 `Ctrl`（或中键） | 跨越多个区域合并吸附 |
| `Win + Ctrl + Alt + 0–9` | 快速切换布局 |
| `Win + 方向键` | 按方向切换区域*（可在设置中开启覆盖系统贴靠）* |
| `Win + PgUp / PgDn` | 同区域内切换窗口 |
| `Alt + X` | 旋转多显示器布局*（可在设置中开启）* |

## 下载与运行环境

- **下载地址**：前往 [Releases](https://github.com/wjf2016/blood-fancyzones/releases/tag/v1.0.0) 下载 `BloodFancyZones-Setup-1.0.0.exe`（263.71 KB）或免安装版 `BloodFancyZones.exe`（360.50 KB）。
- **支持系统**：64 位 Windows 10 / Windows 11（x86-64）。
- **运行依赖**：仅依赖系统内置 Win32 / GDI+ / DWM / UCRT DLL 与 `VCRUNTIME140.dll`（Microsoft Visual C++ 2015–2022 x64 运行库，绝大多数电脑已自带）。**无需** .NET、WinUI 3、Windows App SDK 或 WebView2。

## 从源码构建

需要 [Blood 0.0.28+](https://github.com/anomalyco/blood/releases)、Clang/LLVM（`clang.exe`）、`lld-link.exe`、MSVC Build Tools + Windows 10/11 SDK 与 [NSIS](https://nsis.sourceforge.io/)。

```powershell
# 如工具链路径不同，请先修改 build.ps1 顶部路径
powershell -ExecutionPolicy Bypass -File .\build.ps1
```

脚本将依次执行：
1. `blood test` — 运行 11 项核心单元测试（模板算法、0 外边距/4px 间距、重叠判定、网格编辑、JSON 往返）
2. `blood build blood_fancyzones.main -o dist\BloodFancyZones.exe`
3. `makensis /INPUTCHARSET UTF8 installer\blood-fancyzones.nsi` → `dist\BloodFancyZones-Setup-1.0.0.exe`

## 目录结构

```text
blood-fancyzones/
├── src/                  # Blood 核心引擎（通过 @export C ABI 导出）
│   ├── types.blood       # 核心数据结构、枚举与默认值
│   ├── layouts.blood     # 8 大内置模板、网格/画布计算、拆分/合并/删除/拖拽缩放
│   ├── snap.blood        # 重叠命中、跨区并集、方向导航、排除应用匹配
│   ├── config.blood      # 兼容 PowerToys 的 JSON 解析与序列化
│   ├── exports.blood     # 供 Native 层调用的无状态 C ABI 导出函数
│   ├── main.blood        # 程序入口
│   └── tests.blood       # 核心单元测试（11/11 通过）
├── native/               # 轻量 Win32 + GDI+ 宿主层
│   ├── fz_i18n.{h,c}     # 简体中文 / 英文多语言模块
│   ├── fz_platform.c     # 单实例、多显示器、托盘、热键、钩子、DWM 吸附
│   ├── fz_overlay.c      # 区域叠加层、3px 黄色屏幕边框、编辑器分割预览层
│   ├── fz_editor.c       # 编辑器主界面、标准齿轮图标 + 悬浮提示、弹窗
│   ├── fz_canvas_editor.c# 全屏网格与自由画布编辑器
│   ├── fz_settings.c     # 完整设置对话框（语言、主题、颜色、行为、导入）
│   └── fz_util.c         # 配置读写、Blood std.json 解码、自启、DWM
├── installer/            # 中英双语 NSIS Unicode + LZMA 安装脚本
└── website/              # 中英双语 GitHub Pages 官网（纯 HTML/CSS/JS）
```

## 开源说明

Copyright © 2026 Blood FancyZones. 欢迎提交 Issue 与 PR 一起完善。
