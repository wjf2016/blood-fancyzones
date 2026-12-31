(function () {
  "use strict";

  const I18N = {
    en: {
      doc_title: "Blood FancyZones — Ultra-Lightweight Native Window Layout Manager for Windows",
      doc_desc: "A 360 KB native Windows window layout manager written in Blood with PowerToys FancyZones compatibility, 8 built-in templates, 0 px outer margins, 4 px gaps, and bilingual UI.",
      nav_preview: "Preview",
      nav_compare: "Compare",
      nav_features: "Features",
      nav_shortcuts: "Shortcuts",
      nav_build: "Build",
      hero_pill: "v1.0.0 · Written in Blood 0.0.28",
      hero_title: "PowerToys FancyZones ergonomics, at a fraction of the footprint.",
      hero_lead: "A native x86-64 Windows window layout manager built with Blood, Win32, and GDI+. No .NET runtime, no WinUI 3 overhead, 8 built-in templates, and full PowerToys JSON compatibility.",
      btn_download: "Download Installer (v1.0.0)",
      btn_portable: "Portable EXE",
      hero_meta: "Windows 10 / 11 (64-bit) · Bilingual NSIS Installer (264 KB) · Auto Chinese / English",
      m_exe_label: "Standalone EXE",
      m_setup_label: "Bilingual Installer",
      m_ram_label: "Private RAM (Editor)",
      m_tpl_label: "Built-in Templates",
      prev_title: "Real interface & live split preview",
      prev_sub: "Actual screenshots captured on Windows 11 with a 1920 × 1080 dual-monitor setup. Notice the 3 px yellow active-monitor border and 0 px outer margins.",
      tab_halves: "Vertical Halves + 4 px Gap",
      tab_columns: "Columns Split Preview",
      tab_gear: "Gear Icon & Tooltip",
      tab_en: "English UI",
      cap_halves: "Vertical Halves selected: 3 px yellow border highlights Monitor 1, translucent blue split overlay sits behind the editor without moving open windows, 0 px outer margin, 4 px inner gap.",
      cap_columns: "Columns template selected: live 3-column translucent preview updates instantly behind the editor without moving existing desktop windows.",
      cap_gear: "Crisp 8-tooth gear settings icon with hover tooltip (\"Settings\" / \"设置\"), 8 built-in templates laid out cleanly in 4 × 2.",
      cap_en: "Full English interface automatically selected on non-Simplified-Chinese Windows systems, with manual language switching in Settings.",
      cmp_title: "Measured comparison",
      cmp_sub: "Direct comparison against a local PowerToys FancyZones installation on the same Windows machine.",
      cmp_col_metric: "Metric",
      cmp_col_pt: "PowerToys FancyZones",
      cmp_r1_k: "Binary / Install footprint",
      cmp_r1_pt: "~2.6 MB modules in 1,062 MB suite",
      cmp_r1_bf: "360.5 KB EXE / 263.7 KB installer",
      cmp_r2_k: "Runtime architecture",
      cmp_r2_pt: ".NET Runtime + WPF / WinUI 3 + WinAppSDK",
      cmp_r2_bf: "Native x86-64 (Blood + Win32 + GDI+)",
      cmp_r3_k: "Memory (Editor open)",
      cmp_r3_pt: "Background host + separate WPF process",
      cmp_r3_bf: "8.86 MB private / 18.63 MB working set",
      cmp_r4_k: "Built-in templates",
      cmp_r4_pt: "6 templates",
      cmp_r4_bf: "8 templates (+ Vertical & Horizontal Halves)",
      cmp_r5_k: "Default spacing",
      cmp_r5_pt: "16 px outer & inner margin",
      cmp_r5_bf: "0 px outer margin + 4 px inner gap",
      cmp_r6_k: "Localization",
      cmp_r6_pt: "Follows PowerToys suite",
      cmp_r6_bf: "Auto OS match (zh-CN / English fallback)",
      feat_title: "Engineered for daily speed",
      feat_sub: "Everything you rely on in FancyZones, distilled into a crisp single-process native desktop utility.",
      f1_t: "8 Built-in Templates",
      f1_d: "No layout, Focus, Columns, Rows, Grid, Priority Grid, Vertical Halves, and Horizontal Halves ready out of the box with a clean Custom list.",
      f2_t: "0 px Outer Margin, 4 px Gap",
      f2_d: "Zones flush cleanly to screen work-area edges with a minimal 4 px divider between neighboring windows to maximize usable workspace.",
      f3_t: "Active Monitor Border & Preview",
      f3_d: "A crisp 3 px yellow outline identifies the physical monitor being edited, while selecting a template previews its zones behind the editor without disturbing open windows.",
      f4_t: "Grid & Canvas Custom Editors",
      f4_d: "Click to split (Shift toggles H/V), drag dividers to resize ratios, Ctrl+Click to merge, undo/redo, or build overlapping free-form Canvas layouts.",
      f5_t: "PowerToys JSON Compatible",
      f5_d: "Uses its own isolated config directory and supports one-click manual import from PowerToys FancyZones settings, templates, and custom layouts.",
      f6_t: "Bilingual App & Installer",
      f6_d: "Both the client and NSIS installer automatically match Simplified Chinese or fall back to English, with manual override inside Settings.",
      sk_title: "Keyboard & mouse shortcuts",
      sk_sub: "All hotkeys are configurable inside Settings or compatible JSON files.",
      sk_drag: "Drag",
      sk_mid: "Middle Click",
      sk_1: "Open FancyZones Editor",
      sk_2: "Activate zone overlay while dragging",
      sk_3: "Span multiple adjacent zones",
      sk_4: "Quick switch layouts",
      sk_5: "Cycle windows inside the same zone",
      sk_6: "Directional zone snap (optional override)",
      bld_title: "Requirements & build",
      bld_sub: "Runs on 64-bit Windows 10/11 with standard system DLLs plus VCRUNTIME140.dll.",
      btn_copy: "Copy",
      btn_copied: "Copied",
      req_1: "Core layout math, hit-testing, JSON codec & tests written in Blood 0.0.28",
      req_2: "Per-Monitor V2 DPI aware with DWM invisible frame compensation",
      req_3: "11 / 11 unit tests executed automatically during build",
      ft_releases: "Releases",
      ft_docs: "Chinese README"
    },
    zh: {
      doc_title: "Blood FancyZones — 极致轻量的原生 Windows 窗口布局管理器",
      doc_desc: "基于 Blood 编程语言构建的 360 KB 原生 Windows 窗口布局管理器，兼容 PowerToys FancyZones 配置，内置 8 大模板、0 px 外边距与 4 px 窗口间距，中英双语。",
      nav_preview: "界面预览",
      nav_compare: "性能对比",
      nav_features: "核心特性",
      nav_shortcuts: "快捷键",
      nav_build: "源码构建",
      hero_pill: "v1.0.0 · 基于 Blood 0.0.28 构建",
      hero_title: "PowerToys FancyZones 熟悉体验，极小体积与内存占用。",
      hero_lead: "使用 Blood、Win32 与 GDI+ 编写的原生 x86-64 Windows 窗口布局工具。无 .NET 运行时，无 WinUI 3 开销，内置 8 大模板并兼容 PowerToys JSON 配置。",
      btn_download: "下载安装程序 (v1.0.0)",
      btn_portable: "免安装 EXE",
      hero_meta: "Windows 10 / 11（64 位）· 中英双语 NSIS 安装包（264 KB）· 自动匹配系统语言",
      m_exe_label: "独立 EXE 体积",
      m_setup_label: "双语安装包",
      m_ram_label: "私有内存（含编辑器）",
      m_tpl_label: "内置模板数量",
      prev_title: "真实界面与实时分割预览",
      prev_sub: "在 Windows 11 双屏（1920 × 1080）环境下实机截取：3 px 黄色高亮边框标识当前屏幕，0 px 外边距最大化显示面积。",
      tab_halves: "垂直二等分 + 4 px 间距",
      tab_columns: "列模板分割预览",
      tab_gear: "标准齿轮图标与提示",
      tab_en: "英文界面",
      cap_halves: "选中“垂直二等分”：3 px 亮黄边框标识显示器 1，编辑器下方显示半透明蓝色分割预览且不自动挪动窗口，外边距 0 px、内间距 4 px。",
      cap_columns: "选中“列”模板：编辑器下方瞬间切换为 3 列分割预览，背景窗口位置保持不变。",
      cap_gear: "标准 8 齿镂空机械齿轮设置图标，鼠标移上弹出“设置”提示气泡；8 大内置模板以 4 × 2 整齐排布。",
      cap_en: "非简体中文系统自动回退为完整英文界面，设置面板支持手动随时切换语言。",
      cmp_title: "实测对比",
      cmp_sub: "在同一台 Windows 机器上与本机 PowerToys FancyZones 的直接对比。",
      cmp_col_metric: "对比项",
      cmp_col_pt: "PowerToys FancyZones",
      cmp_r1_k: "体积 / 安装包",
      cmp_r1_pt: "模块约 2.6 MB（套件共 1,062 MB）",
      cmp_r1_bf: "360.5 KB EXE / 263.7 KB 安装包",
      cmp_r2_k: "运行架构",
      cmp_r2_pt: ".NET Runtime + WPF / WinUI 3 + WinAppSDK",
      cmp_r2_bf: "原生 x86-64（Blood + Win32 + GDI+）",
      cmp_r3_k: "内存占用（含编辑器）",
      cmp_r3_pt: "后台宿主 + 独立 WPF 进程",
      cmp_r3_bf: "私有内存 8.86 MB / 工作集 18.63 MB",
      cmp_r4_k: "内置模板",
      cmp_r4_pt: "6 个模板",
      cmp_r4_bf: "8 个模板（新增垂直/水平二等分）",
      cmp_r5_k: "默认边距与间距",
      cmp_r5_pt: "外边距与内间距均为 16 px",
      cmp_r5_bf: "外边距 0 px + 内间距 4 px",
      cmp_r6_k: "多语言支持",
      cmp_r6_pt: "跟随 PowerToys 设置",
      cmp_r6_bf: "自动匹配系统语言（简体中文 / 英文回退）",
      feat_title: "为日常效率而生",
      feat_sub: "保留 FancyZones 全部常用能力，浓缩为一个毫秒级启动的单进程原生桌面工具。",
      f1_t: "8 大内置模板",
      f1_d: "开箱内置无布局、焦点、列、行、网格、“优先级”网格、垂直二等分、水平二等分，首次启动自定义区干净为空。",
      f2_t: "0 px 外边距 + 4 px 窗口间距",
      f2_d: "区域四周紧贴屏幕工作区边缘，相邻窗口间默认仅留 4 px 细缝，尽可能多地显示有效内容。",
      f3_t: "屏幕高亮边框与分割预览",
      f3_d: "选中显示器时对应物理屏幕显示 3 px 黄色高亮细框；选中模板时不自动挪动已有窗口，而是实时显示半透明分割预览。",
      f4_t: "网格与自由画布编辑器",
      f4_d: "单击拆分（Shift 切换横/竖），拖动分割线调比例，Ctrl+左键合并，撤销/重做，并支持自由重叠的画布布局。",
      f5_t: "兼容 PowerToys 配置",
      f5_d: "使用独立配置目录，绝不改动原有 PowerToys 文件；在设置或托盘菜单支持一键从 PowerToys 导入全部配置。",
      f6_t: "软件与安装包全双语",
      f6_d: "桌面程序与 NSIS 安装器均自动识别系统语言（简体中文显示中文，其它一律英文），设置内支持手动切换。",
      sk_title: "键盘与鼠标快捷键",
      sk_sub: "全部快捷键与兼容 JSON 配置文件互通。",
      sk_drag: "拖动窗口",
      sk_mid: "鼠标中键",
      sk_1: "打开 FancyZones 编辑器",
      sk_2: "拖动时激活区域吸附叠加层",
      sk_3: "跨越多个相邻区域合并吸附",
      sk_4: "快速切换布局",
      sk_5: "同区域内切换窗口",
      sk_6: "按方向键切换区域（可选覆盖系统贴靠）",
      bld_title: "运行依赖与源码构建",
      bld_sub: "支持 64 位 Windows 10/11，仅依赖系统内置 DLL 与 VCRUNTIME140.dll。",
      btn_copy: "复制",
      btn_copied: "已复制",
      req_1: "核心布局计算、命中判定、JSON 编解码与测试均由 Blood 0.0.28 编写",
      req_2: "Per-Monitor V2 DPI 感知与 DWM 透明阴影边框精确补偿",
      req_3: "构建脚本自动运行 11 / 11 项核心单元测试",
      ft_releases: "版本发布",
      ft_docs: "中文文档"
    }
  };

  function detectLang() {
    try {
      const saved = localStorage.getItem("bfz-lang");
      if (saved === "zh" || saved === "en") return saved;
    } catch (e) {
      // 忽略存储异常
    }
    const langs = navigator.languages && navigator.languages.length ? navigator.languages : [navigator.language || ""];
    for (let i = 0; i < langs.length; i++) {
      const code = String(langs[i] || "").toLowerCase();
      if (code === "zh-cn" || code === "zh-sg" || code.startsWith("zh-hans")) {
        return "zh";
      }
    }
    return "en";
  }

  let currentLang = detectLang();
  let currentCaptionKey = "cap_halves";

  function applyLang(lang, persist) {
    currentLang = lang === "zh" ? "zh" : "en";
    const dict = I18N[currentLang];
    document.documentElement.lang = currentLang === "zh" ? "zh-CN" : "en";
    document.title = dict.doc_title;
    const desc = document.querySelector('meta[name="description"]');
    if (desc) desc.setAttribute("content", dict.doc_desc);

    const nodes = document.querySelectorAll("[data-i18n]");
    for (let i = 0; i < nodes.length; i++) {
      const key = nodes[i].getAttribute("data-i18n");
      if (key && dict[key] !== undefined) {
        nodes[i].textContent = dict[key];
      }
    }
    const cap = document.getElementById("preview-caption");
    if (cap && dict[currentCaptionKey]) {
      cap.textContent = dict[currentCaptionKey];
    }

    const langBtns = document.querySelectorAll(".lang-switch button");
    for (let i = 0; i < langBtns.length; i++) {
      langBtns[i].classList.toggle("active", langBtns[i].getAttribute("data-lang") === currentLang);
    }

    // 默认按语言切换首图展示（用户未手动切换标签时）
    const activeTab = document.querySelector(".tab-btn.active");
    if (activeTab && !persist && currentLang === "en") {
      const enTab = document.querySelector('.tab-btn[data-caption="cap_en"]');
      if (enTab) selectTab(enTab);
    }

    if (persist) {
      try {
        localStorage.setItem("bfz-lang", currentLang);
      } catch (e) {
        // 忽略存储异常
      }
    }
  }

  function selectTab(btn) {
    const tabs = document.querySelectorAll(".tab-btn");
    for (let i = 0; i < tabs.length; i++) {
      const isActive = tabs[i] === btn;
      tabs[i].classList.toggle("active", isActive);
      tabs[i].setAttribute("aria-selected", isActive ? "true" : "false");
    }
    const img = document.getElementById("preview-img");
    const cap = document.getElementById("preview-caption");
    const shot = btn.getAttribute("data-shot");
    const capKey = btn.getAttribute("data-caption");
    if (img && shot) img.setAttribute("src", shot);
    if (capKey) {
      currentCaptionKey = capKey;
      if (cap && I18N[currentLang][capKey]) cap.textContent = I18N[currentLang][capKey];
    }
  }

  document.querySelectorAll(".lang-switch button").forEach(function (btn) {
    btn.addEventListener("click", function () {
      applyLang(btn.getAttribute("data-lang"), true);
    });
  });

  document.querySelectorAll(".tab-btn").forEach(function (btn) {
    btn.addEventListener("click", function () {
      selectTab(btn);
    });
  });

  const copyBtn = document.getElementById("copy-build");
  if (copyBtn) {
    copyBtn.addEventListener("click", function () {
      const text = "git clone https://github.com/wjf2016/blood-fancyzones.git\ncd blood-fancyzones\npowershell -ExecutionPolicy Bypass -File .\\build.ps1";
      if (navigator.clipboard && navigator.clipboard.writeText) {
        navigator.clipboard.writeText(text).then(function () {
          copyBtn.textContent = I18N[currentLang].btn_copied;
          setTimeout(function () {
            copyBtn.textContent = I18N[currentLang].btn_copy;
          }, 1500);
        });
      }
    });
  }

  applyLang(currentLang, false);
})();
