#include "fz_native.h"
#include "fz_i18n.h"
#include "fz_blood_abi.h"
#include "fz_gdiplus.h"
#include <shellapi.h>
#include <dwmapi.h>
#include <objbase.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#ifndef DWMWA_EXTENDED_FRAME_BOUNDS
#define DWMWA_EXTENDED_FRAME_BOUNDS 9
#endif
#ifndef MONITOR_DPI_TYPE
typedef enum { MDT_EFFECTIVE_DPI = 0 } MONITOR_DPI_TYPE_C;
#endif
typedef HRESULT (WINAPI *GetDpiForMonitorFn)(HMONITOR, int, UINT*, UINT*);
typedef BOOL (WINAPI *SetProcessDpiAwarenessContextFn)(DPI_AWARENESS_CONTEXT);

FzHost g_fz;

static NOTIFYICONDATAW g_nid = {0};
static int g_tray_added = 0;
static UINT g_wm_taskbar_created = 0;
static int g_prev_shift_down = 0;
static int g_prev_ctrl_down = 0;
static int g_right_btn_toggled = 0;

// ---------------- 显示器枚举 ----------------

typedef struct {
    int count;
    FzMonitor* list;
} MonEnumCtx;

static BOOL CALLBACK enum_monitors_proc(HMONITOR hmon, HDC hdc, LPRECT lprc, LPARAM lp) {
    (void)hdc; (void)lprc;
    MonEnumCtx* ctx = (MonEnumCtx*)lp;
    if (ctx->count >= FZ_MAX_MONITORS) return FALSE;
    MONITORINFOEXW mi;
    memset(&mi, 0, sizeof(mi));
    mi.cbSize = sizeof(mi);
    if (!GetMonitorInfoW(hmon, (MONITORINFO*)&mi)) return TRUE;

    FzMonitor* m = &ctx->list[ctx->count];
    memset(m, 0, sizeof(*m));
    m->hmon = hmon;
    m->monitor_number = ctx->count + 1;
    m->is_primary = (mi.dwFlags & MONITORINFOF_PRIMARY) ? 1 : 0;
    m->mon = (FzRect){ mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right, mi.rcMonitor.bottom };
    m->work = (FzRect){ mi.rcWork.left, mi.rcWork.top, mi.rcWork.right, mi.rcWork.bottom };
    strcpy_s(m->virtual_desktop, sizeof(m->virtual_desktop), "{1B68C76D-39C5-4B62-B0E3-083D0EAC15CD}");

    // 读取显示器友好名与设备实例
    DISPLAY_DEVICEW dd;
    memset(&dd, 0, sizeof(dd));
    dd.cb = sizeof(dd);
    if (EnumDisplayDevicesW(mi.szDevice, 0, &dd, 0)) {
        fz_wide_to_utf8(dd.DeviceID, m->monitor_instance, sizeof(m->monitor_instance));
        // 从 DeviceID 提取简短型号名（如 MONITOR\AOC2490\{...} -> AOC2490）
        char* p1 = strchr(m->monitor_instance, '\\');
        if (p1) {
            char* p2 = strchr(p1 + 1, '\\');
            size_t len = p2 ? (size_t)(p2 - (p1 + 1)) : strlen(p1 + 1);
            if (len > sizeof(m->monitor) - 1) len = sizeof(m->monitor) - 1;
            memcpy(m->monitor, p1 + 1, len);
            m->monitor[len] = 0;
        }
    }
    if (!m->monitor[0]) {
        fz_wide_to_utf8(mi.szDevice, m->monitor, sizeof(m->monitor));
    }

    // 读取每显示器 DPI
    UINT dx = 96, dy = 96;
    HMODULE shcore = GetModuleHandleW(L"shcore.dll");
    if (!shcore) shcore = LoadLibraryW(L"shcore.dll");
    if (shcore) {
        GetDpiForMonitorFn fn = (GetDpiForMonitorFn)GetProcAddress(shcore, "GetDpiForMonitor");
        if (fn && SUCCEEDED(fn(hmon, 0, &dx, &dy))) {
            m->dpi = (int32_t)dx;
        }
    }
    if (m->dpi <= 0) m->dpi = 96;
    m->scale_pct = (m->dpi * 100 + 48) / 96;

    ctx->count++;
    return TRUE;
}

void fz_refresh_monitors(void) {
    MonEnumCtx ctx = { 0, g_fz.monitors };
    EnumDisplayMonitors(NULL, NULL, enum_monitors_proc, (LPARAM)&ctx);
    g_fz.monitor_count = ctx.count;
    // 主显示器优先排在靠前并分配稳定编号（从左到右按主次也可保留 PowerToys 习惯）
    if (g_fz.selected_monitor >= g_fz.monitor_count) g_fz.selected_monitor = 0;
    if (g_fz.selected_monitor < 0) g_fz.selected_monitor = 0;
}

int fz_find_monitor_for_point(POINT pt) {
    for (int i = 0; i < g_fz.monitor_count; i++) {
        FzRect r = g_fz.monitors[i].mon;
        if (pt.x >= r.left && pt.x < r.right && pt.y >= r.top && pt.y < r.bottom) return i;
    }
    // 回退到距离最近的监视器
    HMONITOR hmon = MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST);
    for (int i = 0; i < g_fz.monitor_count; i++) {
        if (g_fz.monitors[i].hmon == hmon) return i;
    }
    return 0;
}

// ---------------- 绑定查询与布局计算（调用 Blood @export 函数） ----------------

int fz_find_applied_index(const FzMonitor* m) {
    // 1. 优先精确匹配 monitor_instance
    if (m->monitor_instance[0]) {
        for (int i = 0; i < g_fz.applied_count; i++) {
            if (_stricmp(g_fz.applied[i].monitor_instance, m->monitor_instance) == 0 &&
                (g_fz.applied[i].monitor_number == m->monitor_number || g_fz.applied[i].monitor_number == 0)) {
                return i;
            }
        }
        for (int i = 0; i < g_fz.applied_count; i++) {
            if (_stricmp(g_fz.applied[i].monitor_instance, m->monitor_instance) == 0) return i;
        }
    }
    // 2. 匹配 monitor 名称 + 编号
    for (int i = 0; i < g_fz.applied_count; i++) {
        if (_stricmp(g_fz.applied[i].monitor, m->monitor) == 0 &&
            g_fz.applied[i].monitor_number == m->monitor_number) {
            return i;
        }
    }
    // 3. 仅匹配 monitor 名称
    for (int i = 0; i < g_fz.applied_count; i++) {
        if (_stricmp(g_fz.applied[i].monitor, m->monitor) == 0) return i;
    }
    return -1;
}

void fz_get_monitor_applied(const FzMonitor* m, FzAppliedEntry* out) {
    int idx = fz_find_applied_index(m);
    if (idx >= 0) {
        *out = g_fz.applied[idx];
        return;
    }
    memset(out, 0, sizeof(*out));
    strcpy_s(out->monitor, sizeof(out->monitor), m->monitor);
    strcpy_s(out->monitor_instance, sizeof(out->monitor_instance), m->monitor_instance);
    out->monitor_number = m->monitor_number;
    strcpy_s(out->virtual_desktop, sizeof(out->virtual_desktop), m->virtual_desktop);
    strcpy_s(out->uuid, sizeof(out->uuid), "{00000000-0000-0000-0000-000000000000}");
    // 默认水平用 priority-grid，竖屏用 rows（与 PowerToys default-layouts.json 一致）
    int mw = m->work.right - m->work.left;
    int mh = m->work.bottom - m->work.top;
    strcpy_s(out->layout_type, sizeof(out->layout_type), (mh > mw) ? "rows" : "priority-grid");
    out->show_spacing = 1;
    out->spacing = 4;
    out->zone_count = 3;
    out->sensitivity_radius = 20;
}

static int kind_from_type(const char* t) {
    if (strcmp(t, "blank") == 0) return FZ_KIND_BLANK;
    if (strcmp(t, "focus") == 0) return FZ_KIND_FOCUS;
    if (strcmp(t, "columns") == 0) return FZ_KIND_COLUMNS;
    if (strcmp(t, "rows") == 0) return FZ_KIND_ROWS;
    if (strcmp(t, "grid") == 0) return FZ_KIND_GRID;
    if (strcmp(t, "priority-grid") == 0) return FZ_KIND_PRIORITY_GRID;
    if (strcmp(t, "vertical-halves") == 0) return FZ_KIND_VERTICAL_HALVES;
    if (strcmp(t, "horizontal-halves") == 0) return FZ_KIND_HORIZONTAL_HALVES;
    return FZ_KIND_CUSTOM_GRID;
}

static const char* type_from_kind(int k) {
    switch (k) {
        case FZ_KIND_BLANK: return "blank";
        case FZ_KIND_FOCUS: return "focus";
        case FZ_KIND_COLUMNS: return "columns";
        case FZ_KIND_ROWS: return "rows";
        case FZ_KIND_GRID: return "grid";
        case FZ_KIND_PRIORITY_GRID: return "priority-grid";
        case FZ_KIND_VERTICAL_HALVES: return "vertical-halves";
        case FZ_KIND_HORIZONTAL_HALVES: return "horizontal-halves";
        default: return "custom";
    }
}

void fz_get_layout_display_name(const FzAppliedEntry* app, WCHAR* out, int cap) {
    if (strcmp(app->layout_type, "custom") == 0) {
        for (int i = 0; i < g_fz.custom_count; i++) {
            if (_stricmp(g_fz.custom_layouts[i].uuid, app->uuid) == 0) {
                fz_utf8_to_wide(g_fz.custom_layouts[i].name, out, cap);
                return;
            }
        }
        wcsncpy_s(out, cap, fz_tr(S_CUSTOM_FALLBACK), _TRUNCATE);
        return;
    }
    wcsncpy_s(out, cap, fz_template_name(kind_from_type(app->layout_type)), _TRUNCATE);
}

static FzAppliedEntry* ensure_applied_slot(const FzMonitor* m) {
    int idx = fz_find_applied_index(m);
    if (idx >= 0) return &g_fz.applied[idx];
    if (g_fz.applied_count >= FZ_MAX_APPLIED) return &g_fz.applied[0];
    FzAppliedEntry* e = &g_fz.applied[g_fz.applied_count++];
    memset(e, 0, sizeof(*e));
    strcpy_s(e->monitor, sizeof(e->monitor), m->monitor);
    strcpy_s(e->monitor_instance, sizeof(e->monitor_instance), m->monitor_instance);
    strcpy_s(e->serial_number, sizeof(e->serial_number), m->serial_number);
    e->monitor_number = m->monitor_number;
    strcpy_s(e->virtual_desktop, sizeof(e->virtual_desktop), m->virtual_desktop);
    return e;
}

void fz_apply_template_to_monitor(int mon_idx, int kind, int move_windows) {
    if (mon_idx < 0 || mon_idx >= g_fz.monitor_count || kind < 0 || kind >= FZ_TEMPLATE_COUNT) return;
    FzMonitor* m = &g_fz.monitors[mon_idx];
    FzAppliedEntry* e = ensure_applied_slot(m);
    FzTemplate* t = &g_fz.templates[kind];
    strcpy_s(e->uuid, sizeof(e->uuid), "{00000000-0000-0000-0000-000000000000}");
    strcpy_s(e->layout_type, sizeof(e->layout_type), type_from_kind(kind));
    e->show_spacing = t->show_spacing;
    e->spacing = t->spacing;
    e->zone_count = t->zone_count;
    e->sensitivity_radius = t->sensitivity_radius;
    fz_save_config();
    if (move_windows && g_fz.settings.zone_set_change_move) fz_move_windows_on_layout_change(mon_idx);
}

void fz_apply_custom_to_monitor(int mon_idx, const char* uuid, int move_windows) {
    if (mon_idx < 0 || mon_idx >= g_fz.monitor_count || !uuid || !uuid[0]) return;
    int ci = -1;
    for (int i = 0; i < g_fz.custom_count; i++) {
        if (_stricmp(g_fz.custom_layouts[i].uuid, uuid) == 0) { ci = i; break; }
    }
    if (ci < 0) return;
    FzMonitor* m = &g_fz.monitors[mon_idx];
    FzAppliedEntry* e = ensure_applied_slot(m);
    FzCustomLayout* cl = &g_fz.custom_layouts[ci];
    strcpy_s(e->uuid, sizeof(e->uuid), cl->uuid);
    strcpy_s(e->layout_type, sizeof(e->layout_type), "custom");
    e->show_spacing = cl->show_spacing;
    e->spacing = cl->spacing;
    e->zone_count = cl->is_canvas ? cl->canvas_zone_count : fz_grid_zone_count(cl);
    e->sensitivity_radius = cl->sensitivity_radius;
    fz_save_config();
    if (move_windows && g_fz.settings.zone_set_change_move) fz_move_windows_on_layout_change(mon_idx);
}

// 全部核心计算 100% 委托给 Blood @export 函数！
int fz_compute_template_zones(const FzTemplate* tpl, FzRect work, FzRect* out, int max_out) {
    if (!tpl || !out || max_out <= 0) return 0;
    return fz_blood_calc_template_zones(
        tpl->kind, tpl->zone_count, tpl->show_spacing, tpl->spacing, tpl->sensitivity_radius,
        work.left, work.top, work.right, work.bottom,
        (int32_t*)out, (size_t)max_out * 4);
}

int fz_compute_grid_zones(const FzCustomLayout* cl, FzRect work, FzRect* out, int max_out) {
    if (!cl || !out || max_out <= 0) return 0;
    return fz_blood_calc_grid_zones(
        cl->rows, cl->cols,
        cl->rows_pct, (size_t)cl->rows,
        cl->cols_pct, (size_t)cl->cols,
        cl->cell_map, (size_t)(cl->rows * cl->cols),
        cl->show_spacing, cl->spacing, cl->sensitivity_radius,
        work.left, work.top, work.right, work.bottom,
        (int32_t*)out, (size_t)max_out * 4);
}

int fz_compute_canvas_zones(const FzCustomLayout* cl, FzRect work, FzRect* out, int max_out) {
    if (!cl || !out || max_out <= 0) return 0;
    return fz_blood_calc_canvas_zones(
        cl->ref_width, cl->ref_height,
        (const int32_t*)cl->canvas_zones, (size_t)cl->canvas_zone_count * 4,
        cl->canvas_zone_count,
        work.left, work.top, work.right, work.bottom,
        (int32_t*)out, (size_t)max_out * 4);
}

int fz_compute_zones_for_applied(const FzAppliedEntry* app, FzRect work, FzRect* out, int max_out, int32_t* out_sens) {
    if (!app || !out || max_out <= 0) return 0;
    if (out_sens) *out_sens = app->sensitivity_radius;
    if (strcmp(app->layout_type, "custom") == 0) {
        for (int i = 0; i < g_fz.custom_count; i++) {
            if (_stricmp(g_fz.custom_layouts[i].uuid, app->uuid) == 0) {
                FzCustomLayout* cl = &g_fz.custom_layouts[i];
                if (out_sens) *out_sens = cl->sensitivity_radius;
                return cl->is_canvas ? fz_compute_canvas_zones(cl, work, out, max_out)
                                     : fz_compute_grid_zones(cl, work, out, max_out);
            }
        }
        return 0;
    }
    int k = kind_from_type(app->layout_type);
    if (k >= 0 && k < FZ_TEMPLATE_COUNT) {
        FzTemplate tpl = g_fz.templates[k];
        if (app->zone_count > 0) tpl.zone_count = app->zone_count;
        tpl.show_spacing = app->show_spacing;
        tpl.spacing = app->spacing;
        tpl.sensitivity_radius = app->sensitivity_radius;
        if (out_sens) *out_sens = tpl.sensitivity_radius;
        return fz_compute_template_zones(&tpl, work, out, max_out);
    }
    return 0;
}

int fz_grid_zone_count(const FzCustomLayout* cl) {
    int m = -1;
    int total = cl->rows * cl->cols;
    for (int i = 0; i < total && i < FZ_MAX_GRID_CELLS; i++) {
        if (cl->cell_map[i] > m) m = cl->cell_map[i];
    }
    return m < 0 ? 0 : m + 1;
}

void fz_build_template_grid(int kind, int zone_count, int show_spacing, int spacing, int sens, FzCustomLayout* out) {
    memset(out, 0, sizeof(*out));
    int32_t dims[2] = { 1, 1 };
    fz_blood_build_template_grid(
        kind, zone_count, show_spacing, spacing, sens,
        dims, 2, out->rows_pct, FZ_MAX_GRID_DIM, out->cols_pct, FZ_MAX_GRID_DIM, out->cell_map, FZ_MAX_GRID_CELLS);
    out->rows = dims[0];
    out->cols = dims[1];
    out->show_spacing = show_spacing;
    out->spacing = spacing;
    out->sensitivity_radius = sens;
}

int fz_grid_split(FzCustomLayout* cl, int zone_id, int vertical, int ratio_pct) {
    int32_t dims[2] = { 0, 0 };
    int32_t rp[FZ_MAX_GRID_DIM] = {0}, cp[FZ_MAX_GRID_DIM] = {0}, cm[FZ_MAX_GRID_CELLS] = {0};
    int32_t rc = fz_blood_grid_split(
        cl->rows, cl->cols, cl->rows_pct, (size_t)cl->rows, cl->cols_pct, (size_t)cl->cols,
        cl->cell_map, (size_t)(cl->rows * cl->cols), zone_id, vertical, ratio_pct,
        dims, 2, rp, FZ_MAX_GRID_DIM, cp, FZ_MAX_GRID_DIM, cm, FZ_MAX_GRID_CELLS);
    if (rc < 0 || dims[0] < 1 || dims[0] > FZ_MAX_GRID_DIM || dims[1] < 1 || dims[1] > FZ_MAX_GRID_DIM) return 0;
    cl->rows = dims[0]; cl->cols = dims[1];
    memcpy(cl->rows_pct, rp, (size_t)dims[0] * sizeof(int32_t));
    memcpy(cl->cols_pct, cp, (size_t)dims[1] * sizeof(int32_t));
    memcpy(cl->cell_map, cm, (size_t)(dims[0] * dims[1]) * sizeof(int32_t));
    return 1;
}

int fz_grid_merge(FzCustomLayout* cl, const int* ids, int id_count) {
    int32_t dims[2] = { 0, 0 };
    int32_t rp[FZ_MAX_GRID_DIM] = {0}, cp[FZ_MAX_GRID_DIM] = {0}, cm[FZ_MAX_GRID_CELLS] = {0};
    int32_t rc = fz_blood_grid_merge(
        cl->rows, cl->cols, cl->rows_pct, (size_t)cl->rows, cl->cols_pct, (size_t)cl->cols,
        cl->cell_map, (size_t)(cl->rows * cl->cols), ids, (size_t)id_count, id_count,
        dims, 2, rp, FZ_MAX_GRID_DIM, cp, FZ_MAX_GRID_DIM, cm, FZ_MAX_GRID_CELLS);
    if (rc < 0 || dims[0] < 1 || dims[1] < 1) return 0;
    cl->rows = dims[0]; cl->cols = dims[1];
    memcpy(cl->rows_pct, rp, (size_t)dims[0] * sizeof(int32_t));
    memcpy(cl->cols_pct, cp, (size_t)dims[1] * sizeof(int32_t));
    memcpy(cl->cell_map, cm, (size_t)(dims[0] * dims[1]) * sizeof(int32_t));
    return 1;
}

int fz_grid_delete(FzCustomLayout* cl, int zone_id) {
    int32_t dims[2] = { 0, 0 };
    int32_t rp[FZ_MAX_GRID_DIM] = {0}, cp[FZ_MAX_GRID_DIM] = {0}, cm[FZ_MAX_GRID_CELLS] = {0};
    int32_t rc = fz_blood_grid_delete(
        cl->rows, cl->cols, cl->rows_pct, (size_t)cl->rows, cl->cols_pct, (size_t)cl->cols,
        cl->cell_map, (size_t)(cl->rows * cl->cols), zone_id,
        dims, 2, rp, FZ_MAX_GRID_DIM, cp, FZ_MAX_GRID_DIM, cm, FZ_MAX_GRID_CELLS);
    if (rc < 0 || dims[0] < 1 || dims[1] < 1) return 0;
    cl->rows = dims[0]; cl->cols = dims[1];
    memcpy(cl->rows_pct, rp, (size_t)dims[0] * sizeof(int32_t));
    memcpy(cl->cols_pct, cp, (size_t)dims[1] * sizeof(int32_t));
    memcpy(cl->cell_map, cm, (size_t)(dims[0] * dims[1]) * sizeof(int32_t));
    return 1;
}

void fz_grid_resize_splitter(FzCustomLayout* cl, int is_vertical, int splitter_idx, int delta_pct) {
    int32_t dims[2] = { cl->rows, cl->cols };
    int32_t rp[FZ_MAX_GRID_DIM] = {0}, cp[FZ_MAX_GRID_DIM] = {0}, cm[FZ_MAX_GRID_CELLS] = {0};
    fz_blood_grid_resize(
        cl->rows, cl->cols, cl->rows_pct, (size_t)cl->rows, cl->cols_pct, (size_t)cl->cols,
        cl->cell_map, (size_t)(cl->rows * cl->cols), is_vertical, splitter_idx, delta_pct,
        dims, 2, rp, FZ_MAX_GRID_DIM, cp, FZ_MAX_GRID_DIM, cm, FZ_MAX_GRID_CELLS);
    if (dims[0] >= 1 && dims[1] >= 1) {
        cl->rows = dims[0]; cl->cols = dims[1];
        memcpy(cl->rows_pct, rp, (size_t)dims[0] * sizeof(int32_t));
        memcpy(cl->cols_pct, cp, (size_t)dims[1] * sizeof(int32_t));
    }
}

int fz_hit_test_zones(const FzRect* zones, int count, int x, int y, int sens, int algo, int cycle_idx) {
    return fz_blood_hit_test((const int32_t*)zones, (size_t)count * 4, count, x, y, sens, algo, cycle_idx);
}

FzRect fz_union_zones(const FzRect* zones, int zone_count, const int* indices, int idx_count) {
    FzRect r = { 0, 0, 0, 0 };
    fz_blood_union_zones((const int32_t*)zones, (size_t)zone_count * 4, zone_count,
        indices, (size_t)idx_count, idx_count, (int32_t*)&r, 4);
    return r;
}

// ---------------- 窗口精准吸附（DWM 透明边框补偿） ----------------

static int is_window_snappable(HWND hwnd) {
    if (!hwnd || !IsWindow(hwnd) || !IsWindowVisible(hwnd)) return 0;
    if (hwnd == g_fz.hwnd_host || hwnd == g_fz.hwnd_editor || hwnd == g_fz.hwnd_settings ||
        hwnd == g_fz.hwnd_canvas_editor || hwnd == g_fz.hwnd_label) return 0;
    for (int i = 0; i < FZ_MAX_MONITORS; i++) {
        if (hwnd == g_fz.hwnd_overlays[i]) return 0;
    }
    WCHAR cls[128] = {0};
    GetClassNameW(hwnd, cls, 128);
    if (wcscmp(cls, L"Shell_TrayWnd") == 0 || wcscmp(cls, L"Shell_SecondaryTrayWnd") == 0 ||
        wcscmp(cls, L"Progman") == 0 || wcscmp(cls, L"WorkerW") == 0) return 0;

    LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
    LONG_PTR ex = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    if (ex & WS_EX_TOOLWINDOW) return 0;
    if (!g_fz.settings.allow_child_window_snap && (style & WS_CHILD)) return 0;
    if (!g_fz.settings.allow_popup_window_snap && (style & WS_POPUP) && !(style & WS_THICKFRAME)) return 0;
    if (!(style & WS_THICKFRAME) && !(style & WS_MAXIMIZEBOX)) return 0;
    if (fz_is_app_excluded_hwnd(hwnd)) return 0;
    return 1;
}

static void save_restore_rect(HWND hwnd) {
    RECT r;
    if (!GetWindowRect(hwnd, &r)) return;
    for (int i = 0; i < g_fz.restore_count; i++) {
        if (g_fz.restores[i].valid && g_fz.restores[i].hwnd == hwnd) return;
    }
    if (g_fz.restore_count < FZ_MAX_RESTORE) {
        g_fz.restores[g_fz.restore_count].hwnd = hwnd;
        g_fz.restores[g_fz.restore_count].orig_rect = r;
        g_fz.restores[g_fz.restore_count].valid = 1;
        g_fz.restore_count++;
    }
}

void fz_restore_window_if_needed(HWND hwnd) {
    if (!g_fz.settings.restore_size) return;
    for (int i = 0; i < g_fz.restore_count; i++) {
        if (g_fz.restores[i].valid && g_fz.restores[i].hwnd == hwnd) {
            RECT r = g_fz.restores[i].orig_rect;
            SetWindowPos(hwnd, NULL, 0, 0, r.right - r.left, r.bottom - r.top,
                SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
            g_fz.restores[i].valid = 0;
            return;
        }
    }
}

void fz_snap_window_to_rect(HWND hwnd, FzRect target) {
    if (!hwnd || !IsWindow(hwnd)) return;
    if (target.right <= target.left || target.bottom <= target.top) return;

    if (IsZoomed(hwnd)) ShowWindow(hwnd, SW_RESTORE);
    save_restore_rect(hwnd);

    // DWM 透明阴影边框精确补偿
    RECT wr = {0}, fr = {0};
    GetWindowRect(hwnd, &wr);
    int dl = 0, dt = 0, dr = 0, db = 0;
    if (SUCCEEDED(DwmGetWindowAttribute(hwnd, DWMWA_EXTENDED_FRAME_BOUNDS, &fr, sizeof(fr)))) {
        dl = fr.left - wr.left;
        dt = fr.top - wr.top;
        dr = wr.right - fr.right;
        db = wr.bottom - fr.bottom;
    }

    int x = target.left - dl;
    int y = target.top - dt;
    int w = (target.right - target.left) + dl + dr;
    int h = (target.bottom - target.top) + dt + db;
    SetWindowPos(hwnd, NULL, x, y, w, h, SWP_NOZORDER | SWP_NOACTIVATE | SWP_SHOWWINDOW);
    if (g_fz.settings.disable_round_corners_on_snap) {
        fz_set_dwm_round_corners(hwnd, 1);
    }
}

void fz_record_app_zone(HWND hwnd, int mon_idx, const int* zones, int zc) {
    if (!hwnd || zc <= 0 || mon_idx < 0 || mon_idx >= g_fz.monitor_count) return;
    char path[MAX_PATH];
    fz_get_process_path_utf8(hwnd, path, sizeof(path));
    if (!path[0]) return;
    FzAppliedEntry app;
    fz_get_monitor_applied(&g_fz.monitors[mon_idx], &app);
    int slot = -1;
    for (int i = 0; i < g_fz.history_count; i++) {
        if (_stricmp(g_fz.history[i].app_path, path) == 0) { slot = i; break; }
    }
    if (slot < 0) {
        if (g_fz.history_count < 64) slot = g_fz.history_count++;
        else slot = 0;
    }
    FzAppZoneHistory* h = &g_fz.history[slot];
    strcpy_s(h->app_path, sizeof(h->app_path), path);
    strcpy_s(h->zoneset_uuid, sizeof(h->zoneset_uuid), app.uuid);
    strcpy_s(h->monitor_instance, sizeof(h->monitor_instance), g_fz.monitors[mon_idx].monitor_instance);
    h->monitor_number = g_fz.monitors[mon_idx].monitor_number;
    h->zone_count = zc > 8 ? 8 : zc;
    for (int i = 0; i < h->zone_count; i++) h->zone_indices[i] = zones[i];
}

static BOOL CALLBACK move_windows_enum_cb(HWND hwnd, LPARAM lp) {
    int mon_idx = (int)lp;
    if (!is_window_snappable(hwnd) || IsIconic(hwnd) || IsZoomed(hwnd)) return TRUE;
    HMONITOR hm = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
    if (hm != g_fz.monitors[mon_idx].hmon) return TRUE;
    FzAppliedEntry app;
    fz_get_monitor_applied(&g_fz.monitors[mon_idx], &app);
    FzRect zones[FZ_MAX_ZONES];
    int32_t sens = 20;
    int zc = fz_compute_zones_for_applied(&app, g_fz.monitors[mon_idx].work, zones, FZ_MAX_ZONES, &sens);
    if (zc <= 0) return TRUE;
    RECT wr;
    GetWindowRect(hwnd, &wr);
    int zi = fz_blood_find_zone_for_window((const int32_t*)zones, (size_t)zc * 4, zc,
        wr.left, wr.top, wr.right, wr.bottom);
    if (zi >= 0 && zi < zc) {
        fz_snap_window_to_rect(hwnd, zones[zi]);
    }
    return TRUE;
}

void fz_move_windows_on_layout_change(int mon_idx) {
    if (mon_idx < 0 || mon_idx >= g_fz.monitor_count) return;
    EnumWindows(move_windows_enum_cb, (LPARAM)mon_idx);
}

// ---------------- 跨区 & 拖动状态机 ----------------

static void compute_active_zones_for_drag(int mon_idx) {
    g_fz.active_mon_idx = mon_idx;
    if (mon_idx < 0 || mon_idx >= g_fz.monitor_count) {
        g_fz.active_zone_count = 0;
        return;
    }
    if (g_fz.settings.span_zones_across_monitors) {
        // 合并全部显示器为单一虚拟工作区
        FzRect vwork = g_fz.monitors[0].work;
        for (int i = 1; i < g_fz.monitor_count; i++) {
            FzRect w = g_fz.monitors[i].work;
            if (w.left < vwork.left) vwork.left = w.left;
            if (w.top < vwork.top) vwork.top = w.top;
            if (w.right > vwork.right) vwork.right = w.right;
            if (w.bottom > vwork.bottom) vwork.bottom = w.bottom;
        }
        FzAppliedEntry app;
        fz_get_monitor_applied(&g_fz.monitors[mon_idx], &app);
        g_fz.span_zone_count = fz_compute_zones_for_applied(&app, vwork, g_fz.span_zones, FZ_MAX_ZONES, &g_fz.active_sensitivity);
        g_fz.active_zone_count = g_fz.span_zone_count;
        memcpy(g_fz.active_zones, g_fz.span_zones, (size_t)g_fz.span_zone_count * sizeof(FzRect));
    } else {
        FzAppliedEntry app;
        fz_get_monitor_applied(&g_fz.monitors[mon_idx], &app);
        g_fz.active_zone_count = fz_compute_zones_for_applied(&app, g_fz.monitors[mon_idx].work, g_fz.active_zones, FZ_MAX_ZONES, &g_fz.active_sensitivity);
    }
}

static void restore_dragged_transparency(void) {
    if (g_fz.dragged_made_transparent && g_fz.dragged_hwnd && IsWindow(g_fz.dragged_hwnd)) {
        SetLayeredWindowAttributes(g_fz.dragged_hwnd, 0, g_fz.dragged_orig_alpha ? g_fz.dragged_orig_alpha : 255, LWA_ALPHA);
        if (!(g_fz.dragged_orig_exstyle & WS_EX_LAYERED)) {
            SetWindowLongPtrW(g_fz.dragged_hwnd, GWL_EXSTYLE, g_fz.dragged_orig_exstyle);
        }
    }
    g_fz.dragged_made_transparent = 0;
}

static void apply_dragged_transparency(HWND hwnd) {
    if (!g_fz.settings.make_dragged_window_transparent || g_fz.dragged_made_transparent) return;
    if (!hwnd || !IsWindow(hwnd)) return;
    LONG_PTR ex = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    g_fz.dragged_orig_exstyle = ex;
    g_fz.dragged_orig_alpha = 255;
    if (!(ex & WS_EX_LAYERED)) {
        SetWindowLongPtrW(hwnd, GWL_EXSTYLE, ex | WS_EX_LAYERED);
    }
    SetLayeredWindowAttributes(hwnd, 0, 175, LWA_ALPHA);
    g_fz.dragged_made_transparent = 1;
}

static void update_drag_selection(POINT pt) {
    g_fz.last_cursor = pt;
    int mon_idx = fz_find_monitor_for_point(pt);
    if (!g_fz.settings.span_zones_across_monitors && mon_idx != g_fz.active_mon_idx) {
        compute_active_zones_for_drag(mon_idx);
        fz_overlay_show_active(mon_idx, 0);
    }
    int ctrl_down = (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;
    if ((ctrl_down && g_fz.settings.shift_drag) || g_fz.middle_span_active) {
        if (!g_fz.span_mode) {
            g_fz.span_mode = 1;
            g_fz.span_anchor = pt;
        }
        int32_t idxs[FZ_MAX_ZONES];
        int n = fz_blood_zones_in_drag(
            (const int32_t*)g_fz.active_zones, (size_t)g_fz.active_zone_count * 4, g_fz.active_zone_count,
            g_fz.span_anchor.x, g_fz.span_anchor.y, pt.x, pt.y, g_fz.active_sensitivity,
            idxs, FZ_MAX_ZONES);
        g_fz.selected_zone_count = n;
        for (int i = 0; i < n; i++) g_fz.selected_zones[i] = idxs[i];
    } else {
        g_fz.span_mode = 0;
        int hit = fz_hit_test_zones(g_fz.active_zones, g_fz.active_zone_count,
            pt.x, pt.y, g_fz.active_sensitivity,
            g_fz.settings.overlapping_zones_algorithm, g_fz.cycle_idx);
        if (hit >= 0) {
            g_fz.selected_zone_count = 1;
            g_fz.selected_zones[0] = hit;
        } else {
            g_fz.selected_zone_count = 0;
        }
    }
    fz_overlay_update_selection();
}

// ---------------- 键盘导航 / 快捷切换 / 窗口循环 / 旋转 ----------------

void fz_snap_foreground_direction(int dir) {
    HWND hwnd = GetForegroundWindow();
    if (!is_window_snappable(hwnd)) return;
    RECT wr;
    GetWindowRect(hwnd, &wr);
    POINT c = { (wr.left + wr.right) / 2, (wr.top + wr.bottom) / 2 };
    int mon_idx = fz_find_monitor_for_point(c);
    FzAppliedEntry app;
    fz_get_monitor_applied(&g_fz.monitors[mon_idx], &app);
    FzRect zones[FZ_MAX_ZONES];
    int32_t sens = 20;
    int zc = fz_compute_zones_for_applied(&app, g_fz.monitors[mon_idx].work, zones, FZ_MAX_ZONES, &sens);
    if (zc <= 0) return;
    int next = fz_blood_next_zone_dir((const int32_t*)zones, (size_t)zc * 4, zc,
        wr.left, wr.top, wr.right, wr.bottom, dir);
    if (next >= 0 && next < zc) {
        fz_snap_window_to_rect(hwnd, zones[next]);
        fz_record_app_zone(hwnd, mon_idx, &next, 1);
    } else if (g_fz.settings.move_window_across_monitors && g_fz.monitor_count > 1) {
        int next_mon = (dir == 1 || dir == 3) ? (mon_idx + 1) % g_fz.monitor_count
                                              : (mon_idx + g_fz.monitor_count - 1) % g_fz.monitor_count;
        FzAppliedEntry napp;
        fz_get_monitor_applied(&g_fz.monitors[next_mon], &napp);
        FzRect nzones[FZ_MAX_ZONES];
        int nzc = fz_compute_zones_for_applied(&napp, g_fz.monitors[next_mon].work, nzones, FZ_MAX_ZONES, &sens);
        if (nzc > 0) {
            int pick = (dir == 0 || dir == 2) ? nzc - 1 : 0;
            fz_snap_window_to_rect(hwnd, nzones[pick]);
            fz_record_app_zone(hwnd, next_mon, &pick, 1);
        }
    }
}

typedef struct {
    FzRect target;
    HWND list[32];
    int count;
} CycleCtx;

static BOOL CALLBACK cycle_enum_cb(HWND hwnd, LPARAM lp) {
    CycleCtx* ctx = (CycleCtx*)lp;
    if (ctx->count >= 32 || !is_window_snappable(hwnd) || IsIconic(hwnd)) return TRUE;
    RECT fr;
    if (FAILED(DwmGetWindowAttribute(hwnd, DWMWA_EXTENDED_FRAME_BOUNDS, &fr, sizeof(fr)))) {
        GetWindowRect(hwnd, &fr);
    }
    int dl = abs(fr.left - ctx->target.left);
    int dt = abs(fr.top - ctx->target.top);
    int dr = abs(fr.right - ctx->target.right);
    int db = abs(fr.bottom - ctx->target.bottom);
    if (dl < 24 && dt < 24 && dr < 24 && db < 24) {
        ctx->list[ctx->count++] = hwnd;
    }
    return TRUE;
}

void fz_cycle_windows_in_zone(int forward) {
    HWND fg = GetForegroundWindow();
    if (!fg) return;
    CycleCtx ctx;
    memset(&ctx, 0, sizeof(ctx));
    RECT fr;
    if (FAILED(DwmGetWindowAttribute(fg, DWMWA_EXTENDED_FRAME_BOUNDS, &fr, sizeof(fr)))) {
        GetWindowRect(fg, &fr);
    }
    ctx.target = (FzRect){ fr.left, fr.top, fr.right, fr.bottom };
    EnumWindows(cycle_enum_cb, (LPARAM)&ctx);
    if (ctx.count < 2) return;
    int cur = 0;
    for (int i = 0; i < ctx.count; i++) {
        if (ctx.list[i] == fg) { cur = i; break; }
    }
    int next = forward ? (cur + 1) % ctx.count : (cur + ctx.count - 1) % ctx.count;
    HWND target = ctx.list[next];
    SetForegroundWindow(target);
    BringWindowToTop(target);
}

void fz_quick_switch_layout(int key_digit) {
    POINT pt;
    GetCursorPos(&pt);
    int mon_idx = fz_find_monitor_for_point(pt);
    // 先查自定义布局快捷键
    for (int i = 0; i < g_fz.custom_count; i++) {
        if (g_fz.custom_layouts[i].hotkey_index == key_digit) {
            fz_apply_custom_to_monitor(mon_idx, g_fz.custom_layouts[i].uuid, 1);
            WCHAR name[128];
            fz_utf8_to_wide(g_fz.custom_layouts[i].name, name, 128);
            if (g_fz.settings.flash_zones_on_quick_switch) fz_overlay_flash_monitor(mon_idx, 600);
            fz_label_show(mon_idx, name);
            fz_editor_refresh();
            return;
        }
    }
    // 未绑定自定义快捷键时，按编号快速切换到对应内置模板/自定义布局
    if (key_digit >= 1 && key_digit <= FZ_TEMPLATE_COUNT) {
        fz_apply_template_to_monitor(mon_idx, key_digit - 1, 1);
    } else if (key_digit > FZ_TEMPLATE_COUNT && key_digit - 1 - FZ_TEMPLATE_COUNT < g_fz.custom_count) {
        fz_apply_custom_to_monitor(mon_idx, g_fz.custom_layouts[key_digit - 1 - FZ_TEMPLATE_COUNT].uuid, 1);
    } else {
        return;
    }
    FzAppliedEntry app;
    fz_get_monitor_applied(&g_fz.monitors[mon_idx], &app);
    WCHAR name[128];
    fz_get_layout_display_name(&app, name, 128);
    if (g_fz.settings.flash_zones_on_quick_switch) fz_overlay_flash_monitor(mon_idx, 600);
    fz_label_show(mon_idx, name);
    fz_editor_refresh();
}

void fz_rotate_monitor_layouts(void) {
    if (g_fz.monitor_count < 2) return;
    FzAppliedEntry saved[FZ_MAX_MONITORS];
    for (int i = 0; i < g_fz.monitor_count; i++) {
        fz_get_monitor_applied(&g_fz.monitors[i], &saved[i]);
    }
    for (int i = 0; i < g_fz.monitor_count; i++) {
        int src = (i + g_fz.monitor_count - 1) % g_fz.monitor_count;
        FzAppliedEntry* dst = ensure_applied_slot(&g_fz.monitors[i]);
        strcpy_s(dst->uuid, sizeof(dst->uuid), saved[src].uuid);
        strcpy_s(dst->layout_type, sizeof(dst->layout_type), saved[src].layout_type);
        dst->show_spacing = saved[src].show_spacing;
        dst->spacing = saved[src].spacing;
        dst->zone_count = saved[src].zone_count;
        dst->sensitivity_radius = saved[src].sensitivity_radius;
    }
    fz_save_config();
    fz_editor_refresh();
}

static void cycle_monitor_layout_wheel(int delta) {
    POINT pt;
    GetCursorPos(&pt);
    int mon_idx = fz_find_monitor_for_point(pt);
    int total = FZ_TEMPLATE_COUNT + g_fz.custom_count;
    FzAppliedEntry cur;
    fz_get_monitor_applied(&g_fz.monitors[mon_idx], &cur);
    int cur_idx = 0;
    if (strcmp(cur.layout_type, "custom") == 0) {
        for (int i = 0; i < g_fz.custom_count; i++) {
            if (_stricmp(g_fz.custom_layouts[i].uuid, cur.uuid) == 0) { cur_idx = FZ_TEMPLATE_COUNT + i; break; }
        }
    } else {
        cur_idx = kind_from_type(cur.layout_type);
    }
    int next = (cur_idx + (delta > 0 ? -1 : 1) + total) % total;
    if (next < FZ_TEMPLATE_COUNT) fz_apply_template_to_monitor(mon_idx, next, 0);
    else fz_apply_custom_to_monitor(mon_idx, g_fz.custom_layouts[next - FZ_TEMPLATE_COUNT].uuid, 0);
    FzAppliedEntry napp;
    fz_get_monitor_applied(&g_fz.monitors[mon_idx], &napp);
    WCHAR name[128];
    fz_get_layout_display_name(&napp, name, 128);
    fz_label_show(mon_idx, name);
    compute_active_zones_for_drag(mon_idx);
    fz_overlay_show_active(mon_idx, 0);
}

// ---------------- 系统钩子 ----------------

static LRESULT CALLBACK low_level_mouse_proc(int code, WPARAM wp, LPARAM lp) {
    if (code == HC_ACTION && g_fz.is_dragging && !g_fz.paused) {
        MSLLHOOKSTRUCT* ms = (MSLLHOOKSTRUCT*)lp;
        if (wp == WM_RBUTTONDOWN && g_fz.settings.mouse_switch) {
            g_right_btn_toggled = !g_right_btn_toggled;
            PostMessageW(g_fz.hwnd_host, FZ_WM_MOD_CHANGED, 0, 0);
        } else if (wp == WM_MBUTTONDOWN && g_fz.settings.mouse_middle_span) {
            PostMessageW(g_fz.hwnd_host, FZ_WM_MIDDLE_TOGGLE, ms->pt.x, ms->pt.y);
        } else if (wp == WM_MOUSEWHEEL && g_fz.settings.mouse_wheel_layout_switch && g_fz.zones_visible) {
            short delta = (short)HIWORD(ms->mouseData);
            PostMessageW(g_fz.hwnd_host, FZ_WM_WHEEL_SWITCH, (WPARAM)(int)delta, 0);
            return 1;
        }
    }
    return CallNextHookEx(g_fz.mouse_hook, code, wp, lp);
}

static void CALLBACK win_event_proc(HWINEVENTHOOK hook, DWORD event, HWND hwnd, LONG idObject, LONG idChild, DWORD dwThread, DWORD dwTime) {
    (void)hook; (void)dwThread; (void)dwTime;
    if (g_fz.paused || idObject != OBJID_WINDOW || idChild != CHILDID_SELF) return;
    if (event == EVENT_SYSTEM_MOVESIZESTART) {
        if (!is_window_snappable(hwnd)) return;
        g_fz.dragged_hwnd = hwnd;
        g_fz.is_dragging = 1;
        g_fz.span_mode = 0;
        g_fz.middle_span_active = 0;
        g_right_btn_toggled = 0;
        g_prev_shift_down = (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;
        POINT pt; GetCursorPos(&pt);
        g_fz.last_cursor = pt;
        if ((g_fz.settings.shift_drag && g_prev_shift_down)) {
            int mon_idx = fz_find_monitor_for_point(pt);
            compute_active_zones_for_drag(mon_idx);
            fz_overlay_show_active(mon_idx, 0);
            apply_dragged_transparency(hwnd);
            update_drag_selection(pt);
        }
    } else if (event == EVENT_SYSTEM_MOVESIZEEND) {
        if (g_fz.is_dragging) {
            PostMessageW(g_fz.hwnd_host, FZ_WM_DRAG_END, 0, 0);
        }
    } else if (event == EVENT_OBJECT_LOCATIONCHANGE && g_fz.is_dragging && hwnd == g_fz.dragged_hwnd) {
        POINT pt; GetCursorPos(&pt);
        PostMessageW(g_fz.hwnd_host, FZ_WM_MOUSE_UPDATE, pt.x, pt.y);
    }
}

// ---------------- 全局热键 ----------------

static UINT hk_mods(const FzHotkey* hk) {
    UINT m = 0;
    if (hk->win) m |= MOD_WIN;
    if (hk->ctrl) m |= MOD_CONTROL;
    if (hk->alt) m |= MOD_ALT;
    if (hk->shift) m |= MOD_SHIFT;
    return m | MOD_NOREPEAT;
}

void fz_unregister_all_hotkeys(void) {
    if (!g_fz.hwnd_host) return;
    UnregisterHotKey(g_fz.hwnd_host, FZ_HK_EDITOR);
    UnregisterHotKey(g_fz.hwnd_host, FZ_HK_SNAP_LEFT);
    UnregisterHotKey(g_fz.hwnd_host, FZ_HK_SNAP_RIGHT);
    UnregisterHotKey(g_fz.hwnd_host, FZ_HK_SNAP_UP);
    UnregisterHotKey(g_fz.hwnd_host, FZ_HK_SNAP_DOWN);
    UnregisterHotKey(g_fz.hwnd_host, FZ_HK_NEXT_TAB);
    UnregisterHotKey(g_fz.hwnd_host, FZ_HK_PREV_TAB);
    UnregisterHotKey(g_fz.hwnd_host, FZ_HK_ROTATE);
    for (int d = 0; d < 10; d++) UnregisterHotKey(g_fz.hwnd_host, FZ_HK_QUICK_BASE + d);
}

void fz_register_all_hotkeys(void) {
    if (!g_fz.hwnd_host) return;
    fz_unregister_all_hotkeys();
    if (g_fz.settings.editor_hotkey.code > 0) {
        RegisterHotKey(g_fz.hwnd_host, FZ_HK_EDITOR, hk_mods(&g_fz.settings.editor_hotkey), (UINT)g_fz.settings.editor_hotkey.code);
    }
    if (g_fz.settings.override_snap_hotkeys) {
        RegisterHotKey(g_fz.hwnd_host, FZ_HK_SNAP_LEFT,  MOD_WIN | MOD_NOREPEAT, VK_LEFT);
        RegisterHotKey(g_fz.hwnd_host, FZ_HK_SNAP_RIGHT, MOD_WIN | MOD_NOREPEAT, VK_RIGHT);
        RegisterHotKey(g_fz.hwnd_host, FZ_HK_SNAP_UP,    MOD_WIN | MOD_NOREPEAT, VK_UP);
        RegisterHotKey(g_fz.hwnd_host, FZ_HK_SNAP_DOWN,  MOD_WIN | MOD_NOREPEAT, VK_DOWN);
    }
    if (g_fz.settings.window_switching) {
        RegisterHotKey(g_fz.hwnd_host, FZ_HK_NEXT_TAB, hk_mods(&g_fz.settings.next_tab_hotkey), (UINT)g_fz.settings.next_tab_hotkey.code);
        RegisterHotKey(g_fz.hwnd_host, FZ_HK_PREV_TAB, hk_mods(&g_fz.settings.prev_tab_hotkey), (UINT)g_fz.settings.prev_tab_hotkey.code);
    }
    if (g_fz.settings.monitor_rotation && g_fz.settings.monitor_rotation_hotkey.code > 0) {
        RegisterHotKey(g_fz.hwnd_host, FZ_HK_ROTATE, hk_mods(&g_fz.settings.monitor_rotation_hotkey), (UINT)g_fz.settings.monitor_rotation_hotkey.code);
    }
    if (g_fz.settings.quick_layout_switch) {
        for (int d = 0; d < 10; d++) {
            RegisterHotKey(g_fz.hwnd_host, FZ_HK_QUICK_BASE + d, MOD_WIN | MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, (UINT)('0' + d));
        }
    }
}

// ---------------- 系统托盘 ----------------

static void tray_add(void) {
    memset(&g_nid, 0, sizeof(g_nid));
    g_nid.cbSize = sizeof(g_nid);
    g_nid.hWnd = g_fz.hwnd_host;
    g_nid.uID = 1;
    g_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    g_nid.uCallbackMessage = FZ_WM_TRAY;
    g_nid.hIcon = LoadIconW(g_fz.hinst, MAKEINTRESOURCEW(1));
    if (!g_nid.hIcon) g_nid.hIcon = LoadIconW(NULL, IDI_APPLICATION);
    wcscpy_s(g_nid.szTip, 128, fz_tr(S_TRAY_TIP));
    g_tray_added = Shell_NotifyIconW(NIM_ADD, &g_nid) ? 1 : 0;
}

static void tray_remove(void) {
    if (g_tray_added) {
        Shell_NotifyIconW(NIM_DELETE, &g_nid);
        g_tray_added = 0;
    }
}

static void show_tray_menu(HWND hwnd) {
    HMENU menu = CreatePopupMenu();
    HMENU sub = CreatePopupMenu();
    POINT pt; GetCursorPos(&pt);
    int mon_idx = fz_find_monitor_for_point(pt);
    FzAppliedEntry cur;
    fz_get_monitor_applied(&g_fz.monitors[mon_idx], &cur);

    for (int i = 0; i < FZ_TEMPLATE_COUNT; i++) {
        UINT flags = MF_STRING;
        if (strcmp(cur.layout_type, type_from_kind(i)) == 0) flags |= MF_CHECKED;
        AppendMenuW(sub, flags, FZ_IDM_QUICK_BASE + i, fz_template_name(i));
    }
    if (g_fz.custom_count > 0) AppendMenuW(sub, MF_SEPARATOR, 0, NULL);
    for (int i = 0; i < g_fz.custom_count; i++) {
        WCHAR cname[128];
        fz_utf8_to_wide(g_fz.custom_layouts[i].name, cname, 128);
        UINT flags = MF_STRING;
        if (strcmp(cur.layout_type, "custom") == 0 && _stricmp(cur.uuid, g_fz.custom_layouts[i].uuid) == 0) flags |= MF_CHECKED;
        AppendMenuW(sub, flags, FZ_IDM_QUICK_BASE + 16 + i, cname);
    }

    AppendMenuW(menu, MF_STRING, FZ_IDM_OPEN_EDITOR, fz_tr(S_TRAY_OPEN_EDITOR));
    SetMenuDefaultItem(menu, FZ_IDM_OPEN_EDITOR, FALSE);
    AppendMenuW(menu, MF_POPUP, (UINT_PTR)sub, fz_tr(S_TRAY_MONITOR_LAYOUT));
    AppendMenuW(menu, MF_STRING, FZ_IDM_OPEN_SETTINGS, fz_tr(S_TRAY_SETTINGS));
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING, FZ_IDM_IMPORT_PT, fz_tr(S_TRAY_IMPORT_PT));
    AppendMenuW(menu, MF_STRING, FZ_IDM_OPEN_CONFIG, fz_tr(S_TRAY_OPEN_CONFIG));
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING | (g_fz.paused ? MF_CHECKED : 0), FZ_IDM_TOGGLE_PAUSE, fz_tr(S_TRAY_PAUSE));
    AppendMenuW(menu, MF_STRING | (fz_get_autostart() ? MF_CHECKED : 0), FZ_IDM_AUTOSTART, fz_tr(S_TRAY_AUTOSTART));
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING, FZ_IDM_EXIT, fz_tr(S_TRAY_EXIT));

    SetForegroundWindow(hwnd);
    TrackPopupMenu(menu, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN, pt.x, pt.y, 0, hwnd, NULL);
    DestroyMenu(menu);
}

// ---------------- 主隐藏宿主消息窗口 ----------------

static LRESULT CALLBACK host_wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == g_wm_taskbar_created && g_wm_taskbar_created != 0) {
        tray_add();
        return 0;
    }
    switch (msg) {
        case WM_HOTKEY: {
            int id = (int)wp;
            if (id == FZ_HK_EDITOR) {
                fz_editor_open();
            } else if (id == FZ_HK_SNAP_LEFT) {
                fz_snap_foreground_direction(0);
            } else if (id == FZ_HK_SNAP_RIGHT) {
                fz_snap_foreground_direction(1);
            } else if (id == FZ_HK_SNAP_UP) {
                fz_snap_foreground_direction(2);
            } else if (id == FZ_HK_SNAP_DOWN) {
                fz_snap_foreground_direction(3);
            } else if (id == FZ_HK_NEXT_TAB) {
                fz_cycle_windows_in_zone(1);
            } else if (id == FZ_HK_PREV_TAB) {
                fz_cycle_windows_in_zone(0);
            } else if (id == FZ_HK_ROTATE) {
                fz_rotate_monitor_layouts();
            } else if (id >= FZ_HK_QUICK_BASE && id < FZ_HK_QUICK_BASE + 10) {
                fz_quick_switch_layout(id - FZ_HK_QUICK_BASE);
            }
            return 0;
        }
        case FZ_WM_TRAY: {
            if (lp == WM_LBUTTONUP || lp == WM_LBUTTONDBLCLK) fz_editor_open();
            else if (lp == WM_RBUTTONUP || lp == WM_CONTEXTMENU) show_tray_menu(hwnd);
            return 0;
        }
        case FZ_WM_OPEN_EDITOR:
            fz_editor_open();
            return 0;
        case FZ_WM_OPEN_SETTINGS:
            fz_settings_open();
            return 0;
        case FZ_WM_MOD_CHANGED:
        case FZ_WM_MOUSE_UPDATE: {
            if (!g_fz.is_dragging) return 0;
            POINT pt;
            if (msg == FZ_WM_MOUSE_UPDATE) { pt.x = (LONG)wp; pt.y = (LONG)lp; }
            else GetCursorPos(&pt);
            int shift_down = (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;
            int active = (g_fz.settings.shift_drag && shift_down) || g_right_btn_toggled || g_fz.middle_span_active;
            if (active && !g_fz.zones_visible) {
                int mon_idx = fz_find_monitor_for_point(pt);
                compute_active_zones_for_drag(mon_idx);
                fz_overlay_show_active(mon_idx, 0);
                apply_dragged_transparency(g_fz.dragged_hwnd);
            } else if (!active && g_fz.zones_visible) {
                fz_overlay_hide();
                restore_dragged_transparency();
            }
            if (active) update_drag_selection(pt);
            return 0;
        }
        case FZ_WM_MIDDLE_TOGGLE: {
            if (!g_fz.is_dragging) return 0;
            POINT pt = { (LONG)wp, (LONG)lp };
            g_fz.middle_span_active = !g_fz.middle_span_active;
            if (g_fz.middle_span_active) {
                g_fz.span_anchor = pt;
                if (!g_fz.zones_visible) {
                    int mon_idx = fz_find_monitor_for_point(pt);
                    compute_active_zones_for_drag(mon_idx);
                    fz_overlay_show_active(mon_idx, 0);
                }
            }
            update_drag_selection(pt);
            return 0;
        }
        case FZ_WM_WHEEL_SWITCH: {
            cycle_monitor_layout_wheel((int)wp);
            return 0;
        }
        case FZ_WM_DRAG_END: {
            if (!g_fz.is_dragging) return 0;
            HWND target = g_fz.dragged_hwnd;
            int do_snap = g_fz.zones_visible && g_fz.selected_zone_count > 0 && target && IsWindow(target);
            FzRect snap_rc = { 0, 0, 0, 0 };
            int mon_idx = g_fz.active_mon_idx;
            int sel_copy[FZ_MAX_ZONES];
            int sel_n = g_fz.selected_zone_count;
            if (do_snap) {
                memcpy(sel_copy, g_fz.selected_zones, (size_t)sel_n * sizeof(int));
                snap_rc = fz_union_zones(g_fz.active_zones, g_fz.active_zone_count, sel_copy, sel_n);
            }
            fz_overlay_hide();
            restore_dragged_transparency();
            g_fz.is_dragging = 0;
            g_fz.span_mode = 0;
            g_fz.middle_span_active = 0;
            g_right_btn_toggled = 0;
            g_fz.dragged_hwnd = NULL;

            if (do_snap) {
                fz_snap_window_to_rect(target, snap_rc);
                fz_record_app_zone(target, mon_idx, sel_copy, sel_n);
            } else if (target) {
                fz_restore_window_if_needed(target);
            }
            return 0;
        }
        case WM_TIMER: {
            if (wp == 9001) {
                KillTimer(hwnd, 9001);
                g_fz.flash_timer_active = 0;
                if (!g_fz.is_dragging) fz_overlay_hide();
            } else if (wp == 9002 && g_fz.is_dragging) {
                // 实时轮询 Shift / Ctrl 变化（确保即使鼠标静止时按下或松开 Shift 也会立即显隐区域）
                int sh = (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;
                int ct = (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;
                if (sh != g_prev_shift_down || ct != g_prev_ctrl_down) {
                    g_prev_shift_down = sh;
                    g_prev_ctrl_down = ct;
                    PostMessageW(hwnd, FZ_WM_MOD_CHANGED, 0, 0);
                }
            }
            return 0;
        }
        case WM_DISPLAYCHANGE: {
            fz_refresh_monitors();
            if (g_fz.settings.display_or_workarea_change_move) {
                for (int i = 0; i < g_fz.monitor_count; i++) fz_move_windows_on_layout_change(i);
            }
            fz_editor_refresh();
            return 0;
        }
        case WM_SETTINGCHANGE: {
            if (g_fz.settings.system_theme) {
                fz_refresh_theme();
                fz_editor_refresh();
            }
            return 0;
        }
        case WM_COMMAND: {
            int id = LOWORD(wp);
            if (id == FZ_IDM_OPEN_EDITOR) fz_editor_open();
            else if (id == FZ_IDM_OPEN_SETTINGS) fz_settings_open();
            else if (id == FZ_IDM_IMPORT_PT) fz_import_powertoys_config(g_fz.hwnd_editor ? g_fz.hwnd_editor : hwnd);
            else if (id == FZ_IDM_OPEN_CONFIG) {
                WCHAR wdir[MAX_PATH];
                fz_utf8_to_wide(g_fz.config_dir, wdir, MAX_PATH);
                ShellExecuteW(NULL, L"open", wdir, NULL, NULL, SW_SHOW);
            } else if (id == FZ_IDM_TOGGLE_PAUSE) {
                g_fz.paused = !g_fz.paused;
                if (g_fz.paused) fz_overlay_hide();
            } else if (id == FZ_IDM_AUTOSTART) {
                fz_set_autostart(!fz_get_autostart());
            } else if (id == FZ_IDM_EXIT) {
                PostQuitMessage(0);
            } else if (id >= FZ_IDM_QUICK_BASE && id < FZ_IDM_QUICK_BASE + 100) {
                POINT pt; GetCursorPos(&pt);
                int mon_idx = fz_find_monitor_for_point(pt);
                int off = id - FZ_IDM_QUICK_BASE;
                if (off < FZ_TEMPLATE_COUNT) fz_apply_template_to_monitor(mon_idx, off, 0);
                else if (off >= 16 && off - 16 < g_fz.custom_count)
                    fz_apply_custom_to_monitor(mon_idx, g_fz.custom_layouts[off - 16].uuid, 0);
                fz_editor_refresh();
            }
            return 0;
        }
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

// ---------------- 程序总入口（由 Blood main() 调用） ----------------

int32_t fz_native_run(int32_t start_open_editor) {
    // 启用 Per-Monitor V2 DPI 感知
    HMODULE u32 = GetModuleHandleW(L"user32.dll");
    if (u32) {
        SetProcessDpiAwarenessContextFn fn = (SetProcessDpiAwarenessContextFn)GetProcAddress(u32, "SetProcessDpiAwarenessContext");
        if (fn) fn(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    }

    // 单实例检查：如果已有实例在运行，直接唤醒打开其编辑器
    HANDLE mutex = CreateMutexW(NULL, TRUE, L"Local\\BloodFancyZones_SingleInstance");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND existing = FindWindowW(L"BloodFancyZones_Host", NULL);
        if (existing) PostMessageW(existing, FZ_WM_OPEN_EDITOR, 0, 0);
        if (mutex) CloseHandle(mutex);
        return 0;
    }

    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    memset(&g_fz, 0, sizeof(g_fz));
    g_fz.hinst = GetModuleHandleW(NULL);

    GdiplusStartupInputC gsi = { 1, NULL, FALSE, FALSE };
    GdiplusStartup(&g_fz.gdiplus_token, &gsi, NULL);

    fz_get_app_config_dir(g_fz.config_dir, sizeof(g_fz.config_dir));
    fz_get_powertoys_dir(g_fz.powertoys_dir, sizeof(g_fz.powertoys_dir));
    fz_ensure_dir_utf8(g_fz.config_dir);

    fz_init_default_state();
    // 首次启动使用干净的默认配置（8 个内置模板，自定义布局为空）；如需从 PowerToys 导入可点击设置或托盘菜单
    char self_settings[MAX_PATH];
    snprintf(self_settings, MAX_PATH, "%s\\settings.json", g_fz.config_dir);
    WCHAR wself[MAX_PATH]; fz_utf8_to_wide(self_settings, wself, MAX_PATH);
    if (GetFileAttributesW(wself) == INVALID_FILE_ATTRIBUTES) {
        fz_refresh_theme();
        fz_refresh_language();
        fz_save_config();
    } else {
        fz_load_config(g_fz.config_dir);
    }

    fz_refresh_monitors();
    g_wm_taskbar_created = RegisterWindowMessageW(L"TaskbarCreated");

    WNDCLASSEXW wc = {0};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = host_wndproc;
    wc.hInstance = g_fz.hinst;
    wc.lpszClassName = L"BloodFancyZones_Host";
    RegisterClassExW(&wc);

    g_fz.hwnd_host = CreateWindowExW(0, L"BloodFancyZones_Host", L"BloodFancyZones",
        WS_OVERLAPPEDWINDOW, 0, 0, 0, 0, NULL, NULL, g_fz.hinst, NULL);

    fz_overlay_init();
    tray_add();
    fz_register_all_hotkeys();

    g_fz.mouse_hook = SetWindowsHookExW(WH_MOUSE_LL, low_level_mouse_proc, g_fz.hinst, 0);
    g_fz.win_event_move_start = SetWinEventHook(EVENT_SYSTEM_MOVESIZESTART, EVENT_SYSTEM_MOVESIZESTART,
        NULL, win_event_proc, 0, 0, WINEVENT_OUTOFCONTEXT);
    g_fz.win_event_move_end = SetWinEventHook(EVENT_SYSTEM_MOVESIZEEND, EVENT_SYSTEM_MOVESIZEEND,
        NULL, win_event_proc, 0, 0, WINEVENT_OUTOFCONTEXT);
    g_fz.win_event_location = SetWinEventHook(EVENT_OBJECT_LOCATIONCHANGE, EVENT_OBJECT_LOCATIONCHANGE,
        NULL, win_event_proc, 0, 0, WINEVENT_OUTOFCONTEXT);

    SetTimer(g_fz.hwnd_host, 9002, 40, NULL);

    // 默认启动直接弹出 FancyZones 编辑器窗口（用户双击安装后的图标即看到完全一致的界面）
    (void)start_open_editor;
    fz_editor_open();

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    KillTimer(g_fz.hwnd_host, 9002);
    if (g_fz.mouse_hook) UnhookWindowsHookEx(g_fz.mouse_hook);
    if (g_fz.win_event_move_start) UnhookWinEvent(g_fz.win_event_move_start);
    if (g_fz.win_event_move_end) UnhookWinEvent(g_fz.win_event_move_end);
    if (g_fz.win_event_location) UnhookWinEvent(g_fz.win_event_location);
    fz_unregister_all_hotkeys();
    fz_overlay_destroy();
    tray_remove();
    GdiplusShutdown(g_fz.gdiplus_token);
    CoUninitialize();
    if (mutex) CloseHandle(mutex);
    return 0;
}
