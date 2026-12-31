#include "fz_native.h"
#include "fz_i18n.h"

static const WCHAR* const g_str_zh[S_STR_COUNT] = {
    [S_EDITOR_TITLE]         = L"FancyZones 编辑器",
    [S_SETTINGS_TOOLTIP]     = L"设置",
    [S_SECTION_TEMPLATES]    = L"模板",
    [S_SECTION_CUSTOM]       = L"自定义",
    [S_CUSTOM_EMPTY_HINT]    = L"暂无自定义布局，点击右下角“+ 新建布局”创建，或在设置/托盘菜单中从 PowerToys 导入。",
    [S_BOTTOM_HINT_FMT]      = L"按住 Shift 拖动窗口以贴靠  ·  快捷键: %s  ·  右键自定义卡片可复制或删除",
    [S_BTN_NEW_LAYOUT]       = L"+ 新建布局",
    [S_TPL_BLANK]            = L"无布局",
    [S_TPL_FOCUS]            = L"焦点",
    [S_TPL_COLUMNS]          = L"列",
    [S_TPL_ROWS]             = L"行",
    [S_TPL_GRID]             = L"网格",
    [S_TPL_PRIORITY_GRID]    = L"“优先级”网格",
    [S_TPL_VERT_HALVES]      = L"垂直二等分",
    [S_TPL_HORIZ_HALVES]     = L"水平二等分",
    [S_CUSTOM_FALLBACK]      = L"自定义布局",
    [S_CTX_APPLY]            = L"应用到当前显示器",
    [S_CTX_EDIT]             = L"编辑布局...",
    [S_CTX_DUPLICATE]        = L"创建副本",
    [S_CTX_DELETE]           = L"删除布局",
    [S_COPY_SUFFIX]          = L" (副本)",
    [S_CONFIRM_DELETE_TITLE] = L"确认删除",
    [S_CONFIRM_DELETE_MSG]   = L"确定要删除此自定义布局吗？",

    [S_TPL_DLG_TITLE_FMT]    = L"编辑模板 - %s",
    [S_TPL_ZONE_COUNT]       = L"区域数量 (1-128):",
    [S_TPL_SHOW_SPACING]     = L"显示区域周围的间距",
    [S_TPL_SPACING]          = L"突出显示区域间距 (px):",
    [S_TPL_SENSITIVITY]      = L"突出显示区域的距离 (px):",
    [S_BTN_EDIT_CANVAS]      = L"在画布中自定义",
    [S_BTN_SAVE_APPLY]       = L"保存并应用",
    [S_BTN_CANCEL]           = L"取消",
    [S_CUSTOM_GRID_FMT]      = L"自定义网格 %d",

    [S_NEW_DLG_TITLE]        = L"创建自定义布局",
    [S_NEW_NAME_LABEL]       = L"名称:",
    [S_NEW_DEFAULT_NAME_FMT] = L"自定义布局 %d",
    [S_NEW_RADIO_GRID]       = L"网格（拆分、合并、拖拽分割线）",
    [S_NEW_RADIO_CANVAS]     = L"画布（自由拖拽、缩放、允许重叠）",
    [S_BTN_CREATE]           = L"创建",
    [S_ERR_LIMIT_TITLE]      = L"提示",
    [S_ERR_LIMIT_MSG]        = L"已达到自定义布局数量上限。",

    [S_CANVAS_WIN_TITLE]     = L"FancyZones 布局编辑器",
    [S_CANVAS_TB_TITLE]      = L"布局工具栏",
    [S_CANVAS_TIP_GRID]      = L"左键单击拆分区域（按住 Shift 切换横/竖拆分）  ·  拖动分割线调整比例  ·  Ctrl+左键多选合并  ·  右键删除区域  ·  Esc 退出",
    [S_CANVAS_TIP_CANVAS]    = L"拖动区域移动  ·  拖动右下角/边缘手柄调整大小  ·  右键区域复制或删除  ·  Esc 退出",
    [S_TB_NAME]              = L"名称:",
    [S_TB_SPACING]           = L"间距",
    [S_TB_MERGE]             = L"合并所选",
    [S_TB_ADD_ZONE]          = L"+ 添加区域",
    [S_TB_UNDO]              = L"撤销",
    [S_TB_REDO]              = L"重做",
    [S_MERGE_FAIL_TITLE]     = L"无法合并",
    [S_MERGE_FAIL_MSG]       = L"所选区域必须能组成一个完整的矩形才能合并！",
    [S_CANVAS_CTX_DUP]       = L"复制此区域",
    [S_CANVAS_CTX_DEL]       = L"删除此区域",

    [S_TRAY_TIP]             = L"Blood FancyZones - 窗口布局管理器",
    [S_TRAY_OPEN_EDITOR]     = L"打开 FancyZones 编辑器 (Win + `)",
    [S_TRAY_MONITOR_LAYOUT]  = L"当前显示器布局",
    [S_TRAY_SETTINGS]        = L"FancyZones 设置...",
    [S_TRAY_IMPORT_PT]       = L"从 PowerToys FancyZones 导入配置",
    [S_TRAY_OPEN_CONFIG]     = L"打开配置文件夹",
    [S_TRAY_PAUSE]           = L"暂停吸附功能",
    [S_TRAY_AUTOSTART]       = L"开机自动启动",
    [S_TRAY_EXIT]            = L"退出 Blood FancyZones",

    [S_IMPORT_FAIL_TITLE]    = L"导入失败",
    [S_IMPORT_FAIL_MSG]      = L"未找到本机 PowerToys FancyZones 配置目录。",
    [S_IMPORT_OK_TITLE]      = L"导入成功",
    [S_IMPORT_OK_MSG]        = L"已成功从 PowerToys FancyZones 导入全部设置、模板、自定义布局与显示器绑定！",

    [S_SET_TITLE]            = L"FancyZones 设置 (Blood)",
    [S_SET_GRP_ACTIVATION]   = L"区域激活",
    [S_SET_SHIFT_DRAG]       = L"拖动窗口时按住 Shift 键以激活区域",
    [S_SET_MOUSE_SWITCH]     = L"使用非主鼠标按钮切换激活",
    [S_SET_MIDDLE_SPAN]      = L"鼠标中键单击切换跨多个区域",
    [S_SET_WHEEL_SWITCH]     = L"激活时滚动滚轮快速切换布局",
    [S_SET_GRP_BEHAVIOR]     = L"窗口行为",
    [S_SET_OVERRIDE_SNAP]    = L"覆盖 Windows 贴靠快捷键 (Win+方向键)",
    [S_SET_CROSS_MON]        = L"在显示器之间移动窗口",
    [S_SET_POS_MOVE]         = L"基于相对位置在区域间移动窗口",
    [S_SET_OVERLAP_ALGO]     = L"重叠区域判定算法:",
    [S_SET_ALGO_SMALLEST]    = L"最小区域 (Smallest)",
    [S_SET_ALGO_LARGEST]     = L"最大区域 (Largest)",
    [S_SET_ALGO_POSITIONAL]  = L"距离中心最近 (Positional)",
    [S_SET_ALGO_CYCLE]       = L"循环切换 (Cycle)",
    [S_SET_DISP_CHG]         = L"分辨率或工作区变更时保留区域位置",
    [S_SET_ZONE_CHG]         = L"切换布局时移动窗口到对应区域",
    [S_SET_LAST_ZONE]        = L"将新打开应用移至最后已知区域",
    [S_SET_RESTORE_SIZE]     = L"取消贴靠时恢复窗口原始大小",
    [S_SET_TRANSPARENT]      = L"拖动窗口时使其半透明",
    [S_SET_ALLOW_POPUP]      = L"允许弹出窗口贴靠",
    [S_SET_ALLOW_CHILD]      = L"允许子窗口贴靠",
    [S_SET_DISABLE_ROUND]    = L"贴靠窗口时禁用 Win11 圆角",
    [S_SET_GRP_QUICK]        = L"快速布局切换与窗口切换",
    [S_SET_QUICK_SWITCH]     = L"启用快速布局切换 (Win+Ctrl+Alt+0~9)",
    [S_SET_FLASH_ZONES]      = L"快速切换时闪烁显示区域",
    [S_SET_LAYOUT_LABEL]     = L"切换布局时显示布局名称浮窗",
    [S_SET_LABEL_DURATION]   = L"名称浮窗显示时长 (ms):",
    [S_SET_WIN_SWITCH]       = L"启用同区域窗口切换 (Win+PgUp/PgDn)",
    [S_SET_ROTATE]           = L"启用多屏布局旋转快捷键 (Alt+X)",
    [S_SET_GRP_APPEARANCE]   = L"外观与多显示器",
    [S_SET_LANGUAGE]         = L"语言:",
    [S_SET_LANG_AUTO]        = L"跟随系统语言",
    [S_SET_LANG_ZH]          = L"简体中文",
    [S_SET_LANG_EN]          = L"English",
    [S_SET_THEME]            = L"主题:",
    [S_SET_THEME_AUTO]       = L"跟随系统主题",
    [S_SET_THEME_LIGHT]      = L"浅色模式",
    [S_SET_THEME_DARK]       = L"深色模式",
    [S_SET_SHOW_NUM]         = L"在区域中心显示编号",
    [S_SET_SHOW_ALL]         = L"拖动时在所有显示器上显示可用区域",
    [S_SET_SPAN_MON]         = L"允许区域跨多个显示器显示",
    [S_SET_OPACITY]          = L"高亮不透明度 (0-100%):",
    [S_SET_COLOR_HI]         = L"高亮色",
    [S_SET_COLOR_BD]         = L"边框色",
    [S_SET_COLOR_FILL]       = L"填充色",
    [S_SET_COLOR_NUM]        = L"编号色",
    [S_SET_GRP_EXCLUDED]     = L"排除的应用（每行一个进程名）",
    [S_SET_AUTOSTART]        = L"开机自动启动 Blood FancyZones",
    [S_SET_IMPORT_PT]        = L"从 PowerToys 导入配置",
    [S_SET_OPEN_DIR]         = L"打开配置目录",
    [S_NOT_SET]              = L"未设置",
};

static const WCHAR* const g_str_en[S_STR_COUNT] = {
    [S_EDITOR_TITLE]         = L"FancyZones Editor",
    [S_SETTINGS_TOOLTIP]     = L"Settings",
    [S_SECTION_TEMPLATES]    = L"Templates",
    [S_SECTION_CUSTOM]       = L"Custom",
    [S_CUSTOM_EMPTY_HINT]    = L"No custom layouts yet. Click \"+ New layout\" below, or import from PowerToys in Settings / Tray menu.",
    [S_BOTTOM_HINT_FMT]      = L"Hold Shift while dragging a window to snap  ·  Shortcut: %s  ·  Right-click a custom card to duplicate or delete",
    [S_BTN_NEW_LAYOUT]       = L"+ New layout",
    [S_TPL_BLANK]            = L"No layout",
    [S_TPL_FOCUS]            = L"Focus",
    [S_TPL_COLUMNS]          = L"Columns",
    [S_TPL_ROWS]             = L"Rows",
    [S_TPL_GRID]             = L"Grid",
    [S_TPL_PRIORITY_GRID]    = L"Priority Grid",
    [S_TPL_VERT_HALVES]      = L"Vertical Halves",
    [S_TPL_HORIZ_HALVES]     = L"Horizontal Halves",
    [S_CUSTOM_FALLBACK]      = L"Custom Layout",
    [S_CTX_APPLY]            = L"Apply to selected monitor",
    [S_CTX_EDIT]             = L"Edit layout...",
    [S_CTX_DUPLICATE]        = L"Duplicate",
    [S_CTX_DELETE]           = L"Delete layout",
    [S_COPY_SUFFIX]          = L" (Copy)",
    [S_CONFIRM_DELETE_TITLE] = L"Confirm Delete",
    [S_CONFIRM_DELETE_MSG]   = L"Delete this custom layout?",

    [S_TPL_DLG_TITLE_FMT]    = L"Edit Template - %s",
    [S_TPL_ZONE_COUNT]       = L"Zone count (1-128):",
    [S_TPL_SHOW_SPACING]     = L"Show space around zones",
    [S_TPL_SPACING]          = L"Space around zones (px):",
    [S_TPL_SENSITIVITY]      = L"Distance to highlight (px):",
    [S_BTN_EDIT_CANVAS]      = L"Customize in Canvas",
    [S_BTN_SAVE_APPLY]       = L"Save and apply",
    [S_BTN_CANCEL]           = L"Cancel",
    [S_CUSTOM_GRID_FMT]      = L"Custom Grid %d",

    [S_NEW_DLG_TITLE]        = L"Create Custom Layout",
    [S_NEW_NAME_LABEL]       = L"Name:",
    [S_NEW_DEFAULT_NAME_FMT] = L"Custom Layout %d",
    [S_NEW_RADIO_GRID]       = L"Grid (split, merge, drag dividers)",
    [S_NEW_RADIO_CANVAS]     = L"Canvas (free drag, resize, overlapping)",
    [S_BTN_CREATE]           = L"Create",
    [S_ERR_LIMIT_TITLE]      = L"Notice",
    [S_ERR_LIMIT_MSG]        = L"Maximum number of custom layouts reached.",

    [S_CANVAS_WIN_TITLE]     = L"FancyZones Layout Editor",
    [S_CANVAS_TB_TITLE]      = L"Layout Toolbar",
    [S_CANVAS_TIP_GRID]      = L"Click to split (hold Shift to toggle H/V)  ·  Drag dividers to resize  ·  Ctrl+Click to select & merge  ·  Right-click to delete  ·  Esc to exit",
    [S_CANVAS_TIP_CANVAS]    = L"Drag zone to move  ·  Drag corner/edge handles to resize  ·  Right-click to duplicate or delete  ·  Esc to exit",
    [S_TB_NAME]              = L"Name:",
    [S_TB_SPACING]           = L"Space",
    [S_TB_MERGE]             = L"Merge",
    [S_TB_ADD_ZONE]          = L"+ Add zone",
    [S_TB_UNDO]              = L"Undo",
    [S_TB_REDO]              = L"Redo",
    [S_MERGE_FAIL_TITLE]     = L"Cannot Merge",
    [S_MERGE_FAIL_MSG]       = L"Selected zones must form a single rectangle to merge.",
    [S_CANVAS_CTX_DUP]       = L"Duplicate zone",
    [S_CANVAS_CTX_DEL]       = L"Delete zone",

    [S_TRAY_TIP]             = L"Blood FancyZones - Window Layout Manager",
    [S_TRAY_OPEN_EDITOR]     = L"Open FancyZones Editor (Win + `)",
    [S_TRAY_MONITOR_LAYOUT]  = L"Current Monitor Layout",
    [S_TRAY_SETTINGS]        = L"FancyZones Settings...",
    [S_TRAY_IMPORT_PT]       = L"Import from PowerToys FancyZones",
    [S_TRAY_OPEN_CONFIG]     = L"Open Config Folder",
    [S_TRAY_PAUSE]           = L"Pause Snapping",
    [S_TRAY_AUTOSTART]       = L"Start with Windows",
    [S_TRAY_EXIT]            = L"Exit Blood FancyZones",

    [S_IMPORT_FAIL_TITLE]    = L"Import Failed",
    [S_IMPORT_FAIL_MSG]      = L"PowerToys FancyZones config folder not found.",
    [S_IMPORT_OK_TITLE]      = L"Import Complete",
    [S_IMPORT_OK_MSG]        = L"Imported settings, templates, custom layouts, and monitor bindings from PowerToys FancyZones.",

    [S_SET_TITLE]            = L"FancyZones Settings (Blood)",
    [S_SET_GRP_ACTIVATION]   = L"Zone Activation",
    [S_SET_SHIFT_DRAG]       = L"Hold Shift key to activate zones while dragging",
    [S_SET_MOUSE_SWITCH]     = L"Use non-primary mouse button to toggle zones",
    [S_SET_MIDDLE_SPAN]      = L"Middle click to span multiple zones",
    [S_SET_WHEEL_SWITCH]     = L"Scroll mouse wheel to switch layouts",
    [S_SET_GRP_BEHAVIOR]     = L"Window Behavior",
    [S_SET_OVERRIDE_SNAP]    = L"Override Windows Snap (Win+Arrow keys)",
    [S_SET_CROSS_MON]        = L"Move windows across monitors",
    [S_SET_POS_MOVE]         = L"Move windows based on relative position",
    [S_SET_OVERLAP_ALGO]     = L"Overlapping zones:",
    [S_SET_ALGO_SMALLEST]    = L"Smallest zone",
    [S_SET_ALGO_LARGEST]     = L"Largest zone",
    [S_SET_ALGO_POSITIONAL]  = L"Closest to center (Positional)",
    [S_SET_ALGO_CYCLE]       = L"Cycle zones",
    [S_SET_DISP_CHG]         = L"Keep windows in zones on resolution change",
    [S_SET_ZONE_CHG]         = L"Move windows when active layout changes",
    [S_SET_LAST_ZONE]        = L"Move newly opened apps to last known zone",
    [S_SET_RESTORE_SIZE]     = L"Restore original size when unsnapping",
    [S_SET_TRANSPARENT]      = L"Make dragged window translucent",
    [S_SET_ALLOW_POPUP]      = L"Allow popup windows",
    [S_SET_ALLOW_CHILD]      = L"Allow child windows",
    [S_SET_DISABLE_ROUND]    = L"Disable Win11 rounded corners on snap",
    [S_SET_GRP_QUICK]        = L"Quick Layout & Window Switching",
    [S_SET_QUICK_SWITCH]     = L"Quick layout switch (Win+Ctrl+Alt+0~9)",
    [S_SET_FLASH_ZONES]      = L"Flash zones on quick switch",
    [S_SET_LAYOUT_LABEL]     = L"Show layout name popup on switch",
    [S_SET_LABEL_DURATION]   = L"Popup duration (ms):",
    [S_SET_WIN_SWITCH]       = L"Switch windows in zone (Win+PgUp/PgDn)",
    [S_SET_ROTATE]           = L"Rotate monitor layouts (Alt+X)",
    [S_SET_GRP_APPEARANCE]   = L"Appearance & Monitors",
    [S_SET_LANGUAGE]         = L"Language:",
    [S_SET_LANG_AUTO]        = L"System Default",
    [S_SET_LANG_ZH]          = L"简体中文",
    [S_SET_LANG_EN]          = L"English",
    [S_SET_THEME]            = L"Theme:",
    [S_SET_THEME_AUTO]       = L"System Default",
    [S_SET_THEME_LIGHT]      = L"Light",
    [S_SET_THEME_DARK]       = L"Dark",
    [S_SET_SHOW_NUM]         = L"Show zone numbers",
    [S_SET_SHOW_ALL]         = L"Show zones on all monitors while dragging",
    [S_SET_SPAN_MON]         = L"Allow zones to span across monitors",
    [S_SET_OPACITY]          = L"Highlight opacity (0-100%):",
    [S_SET_COLOR_HI]         = L"Highlight",
    [S_SET_COLOR_BD]         = L"Border",
    [S_SET_COLOR_FILL]       = L"Fill",
    [S_SET_COLOR_NUM]        = L"Number",
    [S_SET_GRP_EXCLUDED]     = L"Excluded apps (one process name per line)",
    [S_SET_AUTOSTART]        = L"Start Blood FancyZones with Windows",
    [S_SET_IMPORT_PT]        = L"Import from PowerToys",
    [S_SET_OPEN_DIR]         = L"Open Config Folder",
    [S_NOT_SET]              = L"Not set",
};

static int detect_system_is_zh_cn(void) {
    LANGID lang = GetUserDefaultUILanguage();
    WORD prim = PRIMARYLANGID(lang);
    WORD sub = SUBLANGID(lang);
    // 严格匹配简体中文（zh-CN / zh-SG），其余全部回退英文
    if (prim == LANG_CHINESE && (sub == SUBLANG_CHINESE_SIMPLIFIED || sub == SUBLANG_CHINESE_SINGAPORE)) {
        return 1;
    }
    return 0;
}

void fz_refresh_language(void) {
    if (g_fz.settings.language == FZ_LANG_ZH) {
        g_fz.active_lang = FZ_LANG_ZH;
    } else if (g_fz.settings.language == FZ_LANG_EN) {
        g_fz.active_lang = FZ_LANG_EN;
    } else {
        g_fz.active_lang = detect_system_is_zh_cn() ? FZ_LANG_ZH : FZ_LANG_EN;
    }
}

int fz_is_zh(void) {
    return g_fz.active_lang == FZ_LANG_ZH ? 1 : 0;
}

const WCHAR* fz_tr(FzStrId id) {
    if (id < 0 || id >= S_STR_COUNT) return L"";
    if (g_fz.active_lang == FZ_LANG_ZH) {
        return g_str_zh[id] ? g_str_zh[id] : L"";
    }
    return g_str_en[id] ? g_str_en[id] : L"";
}

const WCHAR* fz_template_name(int kind) {
    switch (kind) {
        case FZ_KIND_BLANK:            return fz_tr(S_TPL_BLANK);
        case FZ_KIND_FOCUS:            return fz_tr(S_TPL_FOCUS);
        case FZ_KIND_COLUMNS:          return fz_tr(S_TPL_COLUMNS);
        case FZ_KIND_ROWS:             return fz_tr(S_TPL_ROWS);
        case FZ_KIND_GRID:             return fz_tr(S_TPL_GRID);
        case FZ_KIND_PRIORITY_GRID:    return fz_tr(S_TPL_PRIORITY_GRID);
        case FZ_KIND_VERTICAL_HALVES:  return fz_tr(S_TPL_VERT_HALVES);
        case FZ_KIND_HORIZONTAL_HALVES:return fz_tr(S_TPL_HORIZ_HALVES);
        default:                       return fz_tr(S_TPL_BLANK);
    }
}
