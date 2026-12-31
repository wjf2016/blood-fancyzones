<div align="center">

<img src="website/assets/logo.png" alt="Blood FancyZones" width="84" height="84">

# Blood FancyZones

**An ultra-lightweight, native Windows window layout manager written in [Blood](https://blood-lang.org).**

Familiar PowerToys FancyZones workflow — at **360 KB** single binary size and **< 9 MB** private RAM.

[English](README.md) · [简体中文](README.zh-CN.md) · [Website](https://wjf2016.github.io/blood-fancyzones/) · [Download v1.0.0](https://github.com/wjf2016/blood-fancyzones/releases/tag/v1.0.0)

</div>

---

<p align="center">
  <img src="website/assets/preview-en.png" alt="Blood FancyZones Editor (English)" width="88%">
</p>

## Why Blood FancyZones?

| Metric | PowerToys FancyZones (local install) | Blood FancyZones |
| :--- | :--- | :--- |
| **Executable / Installer** | ~2.6 MB FancyZones modules inside a **1,062 MB** PowerToys suite | **360.50 KB** EXE / **263.71 KB** bilingual NSIS installer |
| **Runtime** | .NET Runtime + WPF / WinUI 3 + Windows App SDK | Native x86-64 machine code (Blood + Win32 + GDI+) |
| **Memory (Editor Open)** | Multi-process host + WPF editor | **8.86 MB** private / **18.63 MB** working set |
| **Built-in Templates** | 6 templates | **8 templates** (adds *Vertical Halves* & *Horizontal Halves*) |
| **Default Margins & Gap** | 16 px outer + inner spacing | **0 px** outer screen margin + **4 px** inner gap |
| **Languages** | Follows PowerToys language | Auto-matches OS (**Simplified Chinese** / **English** fallback) |

> *Measured on Windows 10/11 x86-64 with Blood 0.0.28 and NSIS LZMA solid compression.*

## Features

- **8 Built-in Templates** (with clean empty Custom section on first launch):
  `No layout`, `Focus`, `Columns`, `Rows`, `Grid`, `Priority Grid`, **`Vertical Halves`**, and **`Horizontal Halves`**.
- **Maximize Screen Real Estate**:
  `0 px` outer margin against monitor work-area edges and a crisp `4 px` default inner gap between snapped windows.
- **Visual Monitor Identification & Live Split Preview**:
  - A slim **`3 px` yellow highlight border** outlines the physical monitor currently selected in the editor.
  - Selecting a template immediately displays a translucent **split-zone preview overlay** behind the editor **without moving or resizing existing windows**.
- **Full Custom Layout Editor**:
  - **Grid Editor**: Hover preview dashed line, click to split (`Shift` toggles horizontal/vertical), drag dividers to resize percentages, `Ctrl + Click` multi-select to merge, right-click to delete, Undo/Redo.
  - **Canvas Editor**: Free-form overlapping zones, drag to move, drag edge/corner handles to resize, duplicate/delete.
- **PowerToys FancyZones Config Compatibility**:
  Reads/writes PowerToys-compatible JSON (`settings.json`, `layout-templates.json`, `custom-layouts.json`, `applied-layouts.json`, `layout-hotkeys.json`) in `%LOCALAPPDATA%\BloodFancyZones\`. One-click manual import from `%LOCALAPPDATA%\Microsoft\PowerToys\FancyZones\` is available in Settings and the tray menu (never modifies your PowerToys directory).
- **Exact Window Snapping & Multi-Monitor**:
  Per-Monitor V2 DPI aware, DWM invisible border compensation (`DWMWA_EXTENDED_FRAME_BOUNDS`), optional Win11 rounded-corner disable, drag translucency, spanning zones across multiple monitors, and 4 overlap algorithms (*Smallest*, *Largest*, *Positional*, *Cycle*).
- **Bilingual App & Installer**:
  Both the desktop app and the NSIS installer detect `GetUserDefaultUILanguage()` automatically (`zh-CN` / `zh-SG` → Simplified Chinese; everything else → English). Manual switching (`System Default` / `简体中文` / `English`) is built into Settings.

## Default Shortcuts

| Shortcut | Action |
| :--- | :--- |
| `` Win + ` `` | Open FancyZones Editor |
| `Shift + Drag` | Activate zones while dragging a window |
| `Ctrl` while dragging (or Middle-Click) | Span multiple zones |
| `Win + Ctrl + Alt + 0–9` | Quick layout switch |
| `Win + Arrow Keys` | Directional snap *(optional override in Settings)* |
| `Win + PgUp / PgDn` | Cycle windows in the same zone |
| `Alt + X` | Rotate layouts across monitors *(optional in Settings)* |

## Download & System Requirements

- **Download**: Grab `BloodFancyZones-Setup-1.0.0.exe` (263.71 KB) or portable `BloodFancyZones.exe` (360.50 KB) from [Releases](https://github.com/wjf2016/blood-fancyzones/releases/tag/v1.0.0).
- **OS**: 64-bit Windows 10 or Windows 11 (x86-64).
- **Dependencies**: Standard Windows DLLs (`USER32`, `GDI32`, `gdiplus`, `dwmapi`, `SHELL32`, `ole32`, `ADVAPI32`, `COMDLG32`, `KERNEL32`, UCRT) plus `VCRUNTIME140.dll` (Microsoft Visual C++ 2015–2022 Redistributable x64, already present on most systems). No .NET, WinUI 3, or WebView2 required.

## Build from Source

Requires [Blood 0.0.28+](https://github.com/anomalyco/blood/releases), Clang/LLVM (`clang.exe`), `lld-link.exe`, MSVC Build Tools + Windows 10/11 SDK, and [NSIS](https://nsis.sourceforge.io/).

```powershell
# Adjust tool paths in build.ps1 if yours differ
powershell -ExecutionPolicy Bypass -File .\build.ps1
```

This runs:
1. `blood test` — 11 unit tests for core layout math, overlapping hit-tests, grid operations, JSON round-trip, and default spacing
2. `blood build blood_fancyzones.main -o dist\BloodFancyZones.exe`
3. `makensis /INPUTCHARSET UTF8 installer\blood-fancyzones.nsi` → `dist\BloodFancyZones-Setup-1.0.0.exe`

## Architecture

```text
blood-fancyzones/
├── src/                  # Blood core engine (exported via @export C ABI)
│   ├── types.blood       # Data models, enums, defaults
│   ├── layouts.blood     # 8 built-in templates, grid/canvas math, split/merge/delete/resize
│   ├── snap.blood        # Overlap hit-testing, spanning union, arrow nav, excluded apps
│   ├── config.blood      # PowerToys-compatible JSON parser & serializer
│   ├── exports.blood     # Stateless C ABI exports called by native host
│   ├── main.blood        # Entry point
│   └── tests.blood       # Unit tests (11/11 passing)
├── native/               # Thin Win32 + GDI+ host layer
│   ├── fz_i18n.{h,c}     # Simplified Chinese / English localization
│   ├── fz_platform.c     # Single instance, monitors, tray, hotkeys, hooks, DWM snapping
│   ├── fz_overlay.c      # Zone overlay, 3px yellow monitor border, editor split preview
│   ├── fz_editor.c       # Editor main UI, gear icon + tooltip, template/new dialogs
│   ├── fz_canvas_editor.c# Full-screen grid & canvas interactive editors
│   ├── fz_settings.c     # Full settings panel (language, theme, colors, behavior, import)
│   └── fz_util.c         # Config I/O, Unicode decode via Blood std.json, autostart, DWM
├── installer/            # Bilingual NSIS Unicode + LZMA installer
└── website/              # Bilingual GitHub Pages website (pure HTML/CSS/JS)
```

## License

Copyright © 2026 Blood FancyZones. Open source — pull requests and feedback are welcome.
