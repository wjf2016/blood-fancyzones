#ifndef FZ_NATIVE_H
#define FZ_NATIVE_H

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define FZ_MAX_MONITORS 16
#define FZ_MAX_ZONES 128
#define FZ_MAX_CUSTOM_LAYOUTS 64
#define FZ_MAX_GRID_DIM 32
#define FZ_MAX_GRID_CELLS (FZ_MAX_GRID_DIM * FZ_MAX_GRID_DIM)
#define FZ_MAX_APPLIED 64
#define FZ_MAX_UNDO 32
#define FZ_MAX_HOTKEYS 16

#define FZ_TEMPLATE_COUNT 8
#define FZ_KIND_BLANK 0
#define FZ_KIND_FOCUS 1
#define FZ_KIND_COLUMNS 2
#define FZ_KIND_ROWS 3
#define FZ_KIND_GRID 4
#define FZ_KIND_PRIORITY_GRID 5
#define FZ_KIND_VERTICAL_HALVES 6
#define FZ_KIND_HORIZONTAL_HALVES 7
#define FZ_KIND_CUSTOM_GRID 8
#define FZ_KIND_CUSTOM_CANVAS 9

#define FZ_WM_TRAY (WM_APP + 101)
#define FZ_WM_OPEN_EDITOR (WM_APP + 102)
#define FZ_WM_OPEN_SETTINGS (WM_APP + 103)
#define FZ_WM_MOD_CHANGED (WM_APP + 104)
#define FZ_WM_MOUSE_UPDATE (WM_APP + 105)
#define FZ_WM_DRAG_END (WM_APP + 106)
#define FZ_WM_SHOW_LABEL (WM_APP + 107)
#define FZ_WM_WHEEL_SWITCH (WM_APP + 108)
#define FZ_WM_MIDDLE_TOGGLE (WM_APP + 109)

#define FZ_IDM_OPEN_EDITOR 1001
#define FZ_IDM_OPEN_SETTINGS 1002
#define FZ_IDM_IMPORT_PT 1003
#define FZ_IDM_OPEN_CONFIG 1004
#define FZ_IDM_TOGGLE_PAUSE 1005
#define FZ_IDM_AUTOSTART 1006
#define FZ_IDM_EXIT 1007
#define FZ_IDM_QUICK_BASE 1100

#define FZ_HK_EDITOR 1
#define FZ_HK_SNAP_LEFT 2
#define FZ_HK_SNAP_RIGHT 3
#define FZ_HK_SNAP_UP 4
#define FZ_HK_SNAP_DOWN 5
#define FZ_HK_NEXT_TAB 6
#define FZ_HK_PREV_TAB 7
#define FZ_HK_ROTATE 8
#define FZ_HK_QUICK_BASE 20 // 20..29 对应数字 0..9

typedef struct {
    int32_t left;
    int32_t top;
    int32_t right;
    int32_t bottom;
} FzRect;

typedef struct {
    int32_t win;
    int32_t ctrl;
    int32_t alt;
    int32_t shift;
    int32_t code;
} FzHotkey;

typedef struct {
    char monitor[128];
    char monitor_instance[256];
    char serial_number[128];
    char virtual_desktop[64];
    int32_t monitor_number;
    int32_t dpi;
    int32_t scale_pct;
    int32_t is_primary;
    FzRect work;
    FzRect mon;
    HMONITOR hmon;
} FzMonitor;

typedef struct {
    int32_t kind;
    int32_t show_spacing;
    int32_t spacing;
    int32_t zone_count;
    int32_t sensitivity_radius;
    int32_t hotkey_index;
} FzTemplate;

typedef struct {
    int32_t x;
    int32_t y;
    int32_t width;
    int32_t height;
} FzCanvasZone;

typedef struct {
    char uuid[64];
    char name[128];
    int32_t is_canvas;
    int32_t hotkey_index;
    // Grid 数据
    int32_t rows;
    int32_t cols;
    int32_t rows_pct[FZ_MAX_GRID_DIM];
    int32_t cols_pct[FZ_MAX_GRID_DIM];
    int32_t cell_map[FZ_MAX_GRID_CELLS];
    int32_t show_spacing;
    int32_t spacing;
    int32_t sensitivity_radius;
    // Canvas 数据
    int32_t ref_width;
    int32_t ref_height;
    int32_t canvas_zone_count;
    FzCanvasZone canvas_zones[FZ_MAX_ZONES];
} FzCustomLayout;

typedef struct {
    char monitor[128];
    char monitor_instance[256];
    char serial_number[128];
    int32_t monitor_number;
    char virtual_desktop[64];
    char uuid[64];
    char layout_type[32];
    int32_t show_spacing;
    int32_t spacing;
    int32_t zone_count;
    int32_t sensitivity_radius;
} FzAppliedEntry;

typedef struct {
    char app_path[512];
    char zoneset_uuid[64];
    char monitor_instance[256];
    char serial_number[128];
    int32_t monitor_number;
    int32_t zone_count;
    int32_t zone_indices[8];
} FzAppZoneHistory;

typedef struct {
    int32_t shift_drag;
    int32_t mouse_switch;
    int32_t mouse_middle_span;
    int32_t mouse_wheel_layout_switch;
    int32_t override_snap_hotkeys;
    int32_t move_window_across_monitors;
    int32_t move_windows_based_on_position;
    int32_t overlapping_zones_algorithm; // 0=最小 1=最大 2=中心最近 3=循环
    int32_t display_or_workarea_change_move;
    int32_t zone_set_change_move;
    int32_t app_last_zone_move;
    int32_t open_window_on_active_monitor;
    int32_t restore_size;
    int32_t quick_layout_switch;
    int32_t flash_zones_on_quick_switch;
    int32_t use_cursorpos_editor_screen;
    int32_t show_on_all_monitors;
    int32_t span_zones_across_monitors;
    int32_t make_dragged_window_transparent;
    int32_t allow_popup_window_snap;
    int32_t allow_child_window_snap;
    int32_t disable_round_corners_on_snap;
    uint32_t zone_highlight_color;
    uint32_t zone_border_color;
    uint32_t zone_color;
    uint32_t zone_number_color;
    int32_t highlight_opacity;
    int32_t system_theme;
    int32_t dark_theme;
    int32_t language; // 0=自动跟随系统, 1=简体中文, 2=English
    int32_t show_zone_number;
    int32_t layout_name_label_enabled;
    int32_t layout_name_label_placement; // 0=顶部居中 1=屏幕居中 2=底部居中
    uint32_t layout_name_label_text_color;
    uint32_t layout_name_label_bg_color;
    int32_t layout_name_label_font_size;
    int32_t layout_name_label_padding;
    int32_t layout_name_label_duration;
    FzHotkey editor_hotkey;
    int32_t window_switching;
    FzHotkey next_tab_hotkey;
    FzHotkey prev_tab_hotkey;
    int32_t monitor_rotation;
    FzHotkey monitor_rotation_hotkey;
    char excluded_apps[2048];
} FzSettings;

typedef struct {
    HWND hwnd;
    RECT orig_rect;
    int32_t valid;
} FzRestoreEntry;

#define FZ_MAX_RESTORE 64

typedef struct {
    HINSTANCE hinst;
    ULONG_PTR gdiplus_token;
    int32_t paused;
    int32_t is_dark;
    int32_t active_lang; // 1=zh-CN, 2=en

    // 监视器
    int32_t monitor_count;
    FzMonitor monitors[FZ_MAX_MONITORS];
    int32_t selected_monitor;

    // 数据模型（与 PowerToys FancyZones JSON 完全兼容）
    FzSettings settings;
    FzTemplate templates[FZ_TEMPLATE_COUNT];
    int32_t custom_count;
    FzCustomLayout custom_layouts[FZ_MAX_CUSTOM_LAYOUTS];
    int32_t applied_count;
    FzAppliedEntry applied[FZ_MAX_APPLIED];
    int32_t history_count;
    FzAppZoneHistory history[64];

    // 窗口原始尺寸恢复记录
    int32_t restore_count;
    FzRestoreEntry restores[FZ_MAX_RESTORE];

    // 窗口句柄
    HWND hwnd_host;
    HWND hwnd_editor;
    HWND hwnd_settings;
    HWND hwnd_canvas_editor;
    HWND hwnd_label;
    HWND hwnd_mon_highlight;
    HWND hwnd_editor_preview;
    HWND hwnd_overlays[FZ_MAX_MONITORS];

    // 钩子与状态
    HHOOK mouse_hook;
    HWINEVENTHOOK win_event_move_start;
    HWINEVENTHOOK win_event_move_end;
    HWINEVENTHOOK win_event_location;
    HWINEVENTHOOK win_event_foreground;

    HWND dragged_hwnd;
    BYTE dragged_orig_alpha;
    LONG_PTR dragged_orig_exstyle;
    int32_t dragged_made_transparent;
    int32_t is_dragging;
    int32_t zones_visible;
    int32_t span_mode;
    int32_t middle_span_active;
    POINT span_anchor;
    int32_t cycle_idx;
    POINT last_cursor;
    int32_t flash_timer_active;

    // 当前活动显示器计算出的区域缓存（用于热拖动 0 延迟渲染）
    int32_t active_mon_idx;
    int32_t active_zone_count;
    FzRect active_zones[FZ_MAX_ZONES];
    int32_t active_sensitivity;
    int32_t selected_zone_count;
    int32_t selected_zones[FZ_MAX_ZONES];

    // 跨显示器共享虚拟矩形缓存
    int32_t span_zone_count;
    FzRect span_zones[FZ_MAX_ZONES];

    // 目录路径（UTF-8）
    char config_dir[MAX_PATH];
    char powertoys_dir[MAX_PATH];
} FzHost;

extern FzHost g_fz;

// fz_util.c
void fz_utf8_to_wide(const char* utf8, WCHAR* out, int out_cap);
void fz_wide_to_utf8(const WCHAR* wide, char* out, int out_cap);
void fz_gen_uuid(char* out, int cap);
void fz_get_app_config_dir(char* out, int cap);
void fz_get_powertoys_dir(char* out, int cap);
int fz_ensure_dir_utf8(const char* path);
char* fz_read_file_utf8(const char* path, size_t* out_len);
int fz_write_file_utf8(const char* path, const char* content, size_t len);
int fz_detect_system_dark_mode(void);
void fz_refresh_theme(void);
void fz_set_dwm_immersive_dark(HWND hwnd, int dark);
void fz_set_dwm_round_corners(HWND hwnd, int disable_round);
int fz_get_autostart(void);
int fz_set_autostart(int enable);
void fz_format_hotkey_text(const FzHotkey* hk, WCHAR* out, int cap);
void fz_hex_to_str(uint32_t rgb, char* out, int cap);
uint32_t fz_parse_hex_str(const char* s, uint32_t fallback);
int fz_is_app_excluded_hwnd(HWND hwnd);
void fz_get_process_path_utf8(HWND hwnd, char* out, int cap);

// 布局计算与配置持久化（在 fz_platform.c / fz_util.c，与 Blood 核心格式 100% 互通）
void fz_init_default_state(void);
void fz_load_config(const char* dir);
void fz_save_config(void);
int fz_import_powertoys_config(HWND owner);
void fz_refresh_monitors(void);
int fz_find_monitor_for_point(POINT pt);
int fz_find_applied_index(const FzMonitor* m);
void fz_get_monitor_applied(const FzMonitor* m, FzAppliedEntry* out);
void fz_apply_template_to_monitor(int mon_idx, int kind, int move_windows);
void fz_apply_custom_to_monitor(int mon_idx, const char* uuid, int move_windows);
void fz_get_layout_display_name(const FzAppliedEntry* app, WCHAR* out, int cap);
int fz_compute_zones_for_applied(const FzAppliedEntry* app, FzRect work, FzRect* out, int max_out, int32_t* out_sens);
int fz_compute_template_zones(const FzTemplate* tpl, FzRect work, FzRect* out, int max_out);
int fz_compute_grid_zones(const FzCustomLayout* cl, FzRect work, FzRect* out, int max_out);
int fz_compute_canvas_zones(const FzCustomLayout* cl, FzRect work, FzRect* out, int max_out);
int fz_grid_zone_count(const FzCustomLayout* cl);
void fz_grid_reindex(FzCustomLayout* cl);
void fz_grid_compact(FzCustomLayout* cl);
int fz_grid_split(FzCustomLayout* cl, int zone_id, int vertical, int ratio_pct);
int fz_grid_merge(FzCustomLayout* cl, const int* ids, int id_count);
int fz_grid_delete(FzCustomLayout* cl, int zone_id);
void fz_grid_resize_splitter(FzCustomLayout* cl, int is_vertical, int splitter_idx, int delta_pct);
void fz_build_template_grid(int kind, int zone_count, int show_spacing, int spacing, int sens, FzCustomLayout* out);
int fz_hit_test_zones(const FzRect* zones, int count, int x, int y, int sens, int algo, int cycle_idx);
FzRect fz_union_zones(const FzRect* zones, int zone_count, const int* indices, int idx_count);
void fz_snap_window_to_rect(HWND hwnd, FzRect target);
void fz_restore_window_if_needed(HWND hwnd);
void fz_record_app_zone(HWND hwnd, int mon_idx, const int* zones, int zc);
void fz_move_windows_on_layout_change(int mon_idx);
void fz_snap_foreground_direction(int dir);
void fz_cycle_windows_in_zone(int forward);
void fz_quick_switch_layout(int key_digit);
void fz_rotate_monitor_layouts(void);
void fz_register_all_hotkeys(void);
void fz_unregister_all_hotkeys(void);

// fz_overlay.c
void fz_overlay_init(void);
void fz_overlay_destroy(void);
void fz_overlay_show_active(int mon_idx, int show_all);
void fz_overlay_update_selection(void);
void fz_overlay_hide(void);
void fz_overlay_flash_monitor(int mon_idx, int duration_ms);
void fz_label_show(int mon_idx, const WCHAR* text);
void fz_label_hide(void);
void fz_overlay_show_monitor_highlight(int mon_idx);
void fz_overlay_hide_monitor_highlight(void);
void fz_overlay_show_editor_preview(int mon_idx);
void fz_overlay_hide_editor_preview(void);

// fz_editor.c
void fz_editor_open(void);
void fz_editor_refresh(void);
void fz_editor_open_template_dialog(HWND owner, int kind);
void fz_editor_open_new_layout_dialog(HWND owner);

// fz_canvas_editor.c
void fz_canvas_editor_open(int custom_idx, int mon_idx);

// fz_settings.c
void fz_settings_open(void);

// fz_platform.c (entry called from Blood)
int32_t fz_native_run(int32_t start_open_editor);

#ifdef __cplusplus
}
#endif

#endif // FZ_NATIVE_H
