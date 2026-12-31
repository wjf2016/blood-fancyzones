#include "fz_native.h"
#include "fz_i18n.h"
#include "fz_blood_abi.h"
#include <shlobj.h>
#include <dwmapi.h>
#include <objbase.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif
#ifndef DWMWA_WINDOW_CORNER_PREFERENCE
#define DWMWA_WINDOW_CORNER_PREFERENCE 33
#endif

void fz_utf8_to_wide(const char* utf8, WCHAR* out, int out_cap) {
    if (!out || out_cap <= 0) return;
    out[0] = 0;
    if (!utf8 || !utf8[0]) return;
    MultiByteToWideChar(CP_UTF8, 0, utf8, -1, out, out_cap);
}

void fz_wide_to_utf8(const WCHAR* wide, char* out, int out_cap) {
    if (!out || out_cap <= 0) return;
    out[0] = 0;
    if (!wide || !wide[0]) return;
    WideCharToMultiByte(CP_UTF8, 0, wide, -1, out, out_cap, NULL, NULL);
}

void fz_gen_uuid(char* out, int cap) {
    GUID g;
    if (CoCreateGuid(&g) == S_OK) {
        snprintf(out, cap, "{%08lX-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X}",
            (unsigned long)g.Data1, g.Data2, g.Data3,
            g.Data4[0], g.Data4[1], g.Data4[2], g.Data4[3],
            g.Data4[4], g.Data4[5], g.Data4[6], g.Data4[7]);
    } else {
        snprintf(out, cap, "{%08lX-0000-4000-8000-%012llX}",
            (unsigned long)GetTickCount(), (unsigned long long)GetTickCount64());
    }
}

void fz_get_app_config_dir(char* out, int cap) {
    WCHAR base[MAX_PATH] = {0};
    if (SUCCEEDED(SHGetFolderPathW(NULL, CSIDL_LOCAL_APPDATA, NULL, 0, base))) {
        WCHAR full[MAX_PATH];
        _snwprintf_s(full, MAX_PATH, _TRUNCATE, L"%s\\BloodFancyZones", base);
        fz_wide_to_utf8(full, out, cap);
    } else {
        snprintf(out, cap, ".");
    }
}

void fz_get_powertoys_dir(char* out, int cap) {
    WCHAR base[MAX_PATH] = {0};
    if (SUCCEEDED(SHGetFolderPathW(NULL, CSIDL_LOCAL_APPDATA, NULL, 0, base))) {
        WCHAR full[MAX_PATH];
        _snwprintf_s(full, MAX_PATH, _TRUNCATE, L"%s\\Microsoft\\PowerToys\\FancyZones", base);
        fz_wide_to_utf8(full, out, cap);
    } else {
        out[0] = 0;
    }
}

int fz_ensure_dir_utf8(const char* path) {
    WCHAR wpath[MAX_PATH];
    fz_utf8_to_wide(path, wpath, MAX_PATH);
    int rc = SHCreateDirectoryExW(NULL, wpath, NULL);
    return (rc == ERROR_SUCCESS || rc == ERROR_ALREADY_EXISTS || rc == ERROR_FILE_EXISTS) ? 1 : 0;
}

char* fz_read_file_utf8(const char* path, size_t* out_len) {
    if (out_len) *out_len = 0;
    WCHAR wpath[MAX_PATH];
    fz_utf8_to_wide(path, wpath, MAX_PATH);
    HANDLE hf = CreateFileW(wpath, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hf == INVALID_HANDLE_VALUE) return NULL;
    LARGE_INTEGER sz;
    if (!GetFileSizeEx(hf, &sz) || sz.QuadPart < 0 || sz.QuadPart > 8 * 1024 * 1024) {
        CloseHandle(hf);
        return NULL;
    }
    size_t len = (size_t)sz.QuadPart;
    char* buf = (char*)malloc(len + 1);
    if (!buf) { CloseHandle(hf); return NULL; }
    DWORD got = 0;
    if (len > 0) ReadFile(hf, buf, (DWORD)len, &got, NULL);
    CloseHandle(hf);
    buf[got] = 0;
    if (out_len) *out_len = got;
    return buf;
}

int fz_write_file_utf8(const char* path, const char* content, size_t len) {
    WCHAR wpath[MAX_PATH];
    fz_utf8_to_wide(path, wpath, MAX_PATH);
    HANDLE hf = CreateFileW(wpath, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hf == INVALID_HANDLE_VALUE) return 0;
    DWORD written = 0;
    BOOL ok = WriteFile(hf, content, (DWORD)len, &written, NULL);
    CloseHandle(hf);
    return ok && written == (DWORD)len;
}

int fz_detect_system_dark_mode(void) {
    DWORD val = 1;
    DWORD sz = sizeof(val);
    HKEY hk = NULL;
    if (RegOpenKeyExW(HKEY_CURRENT_USER,
            L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
            0, KEY_READ, &hk) == ERROR_SUCCESS) {
        RegQueryValueExW(hk, L"AppsUseLightTheme", NULL, NULL, (LPBYTE)&val, &sz);
        RegCloseKey(hk);
    }
    return val == 0 ? 1 : 0;
}

void fz_refresh_theme(void) {
    if (g_fz.settings.system_theme) {
        g_fz.is_dark = fz_detect_system_dark_mode();
    } else {
        g_fz.is_dark = g_fz.settings.dark_theme ? 1 : 0;
    }
}

void fz_set_dwm_immersive_dark(HWND hwnd, int dark) {
    if (!hwnd) return;
    BOOL d = dark ? TRUE : FALSE;
    DwmSetWindowAttribute(hwnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &d, sizeof(d));
}

void fz_set_dwm_round_corners(HWND hwnd, int disable_round) {
    if (!hwnd) return;
    // 1 = DWMWCP_DONOTROUND, 0 = DWMWCP_DEFAULT
    int pref = disable_round ? 1 : 0;
    DwmSetWindowAttribute(hwnd, DWMWA_WINDOW_CORNER_PREFERENCE, &pref, sizeof(pref));
}

int fz_get_autostart(void) {
    HKEY hk = NULL;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_READ, &hk) != ERROR_SUCCESS)
        return 0;
    DWORD type = 0, sz = 0;
    LONG rc = RegQueryValueExW(hk, L"BloodFancyZones", NULL, &type, NULL, &sz);
    RegCloseKey(hk);
    return (rc == ERROR_SUCCESS && sz > 0) ? 1 : 0;
}

int fz_set_autostart(int enable) {
    HKEY hk = NULL;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run", 0, KEY_SET_VALUE, &hk) != ERROR_SUCCESS)
        return 0;
    LONG rc;
    if (enable) {
        WCHAR exe[MAX_PATH] = {0};
        GetModuleFileNameW(NULL, exe, MAX_PATH);
        WCHAR val[MAX_PATH + 8];
        _snwprintf_s(val, MAX_PATH + 8, _TRUNCATE, L"\"%s\"", exe);
        rc = RegSetValueExW(hk, L"BloodFancyZones", 0, REG_SZ, (const BYTE*)val, (DWORD)((wcslen(val) + 1) * sizeof(WCHAR)));
    } else {
        rc = RegDeleteValueW(hk, L"BloodFancyZones");
        if (rc == ERROR_FILE_NOT_FOUND) rc = ERROR_SUCCESS;
    }
    RegCloseKey(hk);
    return rc == ERROR_SUCCESS ? 1 : 0;
}

void fz_hex_to_str(uint32_t rgb, char* out, int cap) {
    snprintf(out, cap, "#%06X", (unsigned int)(rgb & 0xFFFFFFu));
}

uint32_t fz_parse_hex_str(const char* s, uint32_t fallback) {
    if (!s) return fallback;
    while (*s == ' ' || *s == '\t') s++;
    if (*s == '#') s++;
    unsigned int val = 0;
    for (int i = 0; i < 6; i++) {
        char c = s[i];
        unsigned int d;
        if (c >= '0' && c <= '9') d = (unsigned int)(c - '0');
        else if (c >= 'a' && c <= 'f') d = (unsigned int)(c - 'a' + 10);
        else if (c >= 'A' && c <= 'F') d = (unsigned int)(c - 'A' + 10);
        else return fallback;
        val = (val << 4) | d;
    }
    return (uint32_t)val;
}

void fz_format_hotkey_text(const FzHotkey* hk, WCHAR* out, int cap) {
    out[0] = 0;
    if (!hk || hk->code <= 0) {
        wcsncpy_s(out, cap, fz_tr(S_NOT_SET), _TRUNCATE);
        return;
    }
    if (hk->win) wcsncat_s(out, cap, L"Win + ", _TRUNCATE);
    if (hk->ctrl) wcsncat_s(out, cap, L"Ctrl + ", _TRUNCATE);
    if (hk->alt) wcsncat_s(out, cap, L"Alt + ", _TRUNCATE);
    if (hk->shift) wcsncat_s(out, cap, L"Shift + ", _TRUNCATE);
    WCHAR kname[64] = {0};
    switch (hk->code) {
        case VK_OEM_3: wcscpy_s(kname, 64, L"`"); break;
        case VK_PRIOR: wcscpy_s(kname, 64, L"PgUp"); break;
        case VK_NEXT:  wcscpy_s(kname, 64, L"PgDn"); break;
        case VK_LEFT:  wcscpy_s(kname, 64, L"Left"); break;
        case VK_RIGHT: wcscpy_s(kname, 64, L"Right"); break;
        case VK_UP:    wcscpy_s(kname, 64, L"Up"); break;
        case VK_DOWN:  wcscpy_s(kname, 64, L"Down"); break;
        default: {
            UINT scan = MapVirtualKeyW((UINT)hk->code, MAPVK_VK_TO_VSC);
            if (GetKeyNameTextW((LONG)(scan << 16), kname, 64) <= 0) {
                if (hk->code >= '0' && hk->code <= 'Z') _snwprintf_s(kname, 64, _TRUNCATE, L"%c", (WCHAR)hk->code);
                else _snwprintf_s(kname, 64, _TRUNCATE, L"VK_%d", hk->code);
            }
            break;
        }
    }
    wcsncat_s(out, cap, kname, _TRUNCATE);
}

void fz_get_process_path_utf8(HWND hwnd, char* out, int cap) {
    out[0] = 0;
    if (!hwnd) return;
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (!pid) return;
    HANDLE hp = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!hp) return;
    WCHAR wpath[MAX_PATH] = {0};
    DWORD len = MAX_PATH;
    if (QueryFullProcessImageNameW(hp, 0, wpath, &len)) {
        fz_wide_to_utf8(wpath, out, cap);
    }
    CloseHandle(hp);
}

int fz_is_app_excluded_hwnd(HWND hwnd) {
    if (!g_fz.settings.excluded_apps[0]) return 0;
    char path[MAX_PATH] = {0};
    fz_get_process_path_utf8(hwnd, path, sizeof(path));
    if (!path[0]) return 0;
    const char* base = strrchr(path, '\\');
    const char* pname = base ? base + 1 : path;
    // 直接调用 Blood 核心导出的排除匹配函数
    return fz_blood_is_excluded(
        (const uint8_t*)g_fz.settings.excluded_apps, strlen(g_fz.settings.excluded_apps),
        (const uint8_t*)pname, strlen(pname));
}

// ---------- 轻量 JSON 扫描辅助（字符串解码直接调用 Blood std.json） ----------

static const char* skip_ws(const char* p) {
    while (*p && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) p++;
    return p;
}

static const char* find_key_value(const char* obj_start, const char* obj_end, const char* key) {
    size_t klen = strlen(key);
    const char* p = obj_start;
    int depth = 0;
    while (p < obj_end && *p) {
        if (*p == '"') {
            const char* s = p + 1;
            const char* e = s;
            while (e < obj_end && *e) {
                if (*e == '\\' && e + 1 < obj_end) { e += 2; continue; }
                if (*e == '"') break;
                e++;
            }
            if (depth == 1 && (size_t)(e - s) == klen && memcmp(s, key, klen) == 0) {
                const char* after = skip_ws(e + 1);
                if (after < obj_end && *after == ':') return skip_ws(after + 1);
            }
            p = (e < obj_end) ? e + 1 : obj_end;
            continue;
        }
        if (*p == '{' || *p == '[') depth++;
        else if (*p == '}' || *p == ']') { depth--; if (depth <= 0 && p > obj_start) break; }
        p++;
    }
    return NULL;
}

static const char* match_brace(const char* p, const char* limit) {
    if (!p || p >= limit) return limit;
    char open = *p, close = (open == '{') ? '}' : ']';
    int depth = 0;
    int in_str = 0;
    while (p < limit && *p) {
        if (in_str) {
            if (*p == '\\' && p + 1 < limit) { p += 2; continue; }
            if (*p == '"') in_str = 0;
        } else {
            if (*p == '"') in_str = 1;
            else if (*p == open) depth++;
            else if (*p == close) { depth--; if (depth == 0) return p + 1; }
        }
        p++;
    }
    return limit;
}

static int parse_json_str_at(const char* p, char* out, int cap) {
    if (!p || *p != '"') return 0;
    const char* e = p + 1;
    while (*e) {
        if (*e == '\\' && e[1]) { e += 2; continue; }
        if (*e == '"') { e++; break; }
        e++;
    }
    size_t raw_len = (size_t)(e - p);
    // 调用 Blood std.json.Cursor 解码（完整支持 \uXXXX 中文 Unicode 转义）
    int32_t n = fz_blood_json_unescape_str((const uint8_t*)p, raw_len, (uint8_t*)out, (size_t)(cap - 1));
    if (n >= 0) {
        out[n] = 0;
        return 1;
    }
    return 0;
}

static int parse_json_bool_at(const char* p, int fallback) {
    if (!p) return fallback;
    if (strncmp(p, "true", 4) == 0) return 1;
    if (strncmp(p, "false", 5) == 0) return 0;
    return fallback;
}

static int32_t parse_json_int_at(const char* p, int32_t fallback) {
    if (!p) return fallback;
    char* end = NULL;
    long v = strtol(p, &end, 10);
    return (end != p) ? (int32_t)v : fallback;
}

static void parse_prop_bool(const char* ps, const char* pe, const char* key, int32_t* dst) {
    const char* w = find_key_value(ps, pe, key);
    if (!w || *w != '{') return;
    const char* we = match_brace(w, pe);
    const char* v = find_key_value(w, we, "value");
    if (v) *dst = parse_json_bool_at(v, *dst);
}

static void parse_prop_int(const char* ps, const char* pe, const char* key, int32_t* dst) {
    const char* w = find_key_value(ps, pe, key);
    if (!w || *w != '{') return;
    const char* we = match_brace(w, pe);
    const char* v = find_key_value(w, we, "value");
    if (v) *dst = parse_json_int_at(v, *dst);
}

static void parse_prop_color(const char* ps, const char* pe, const char* key, uint32_t* dst) {
    const char* w = find_key_value(ps, pe, key);
    if (!w || *w != '{') return;
    const char* we = match_brace(w, pe);
    const char* v = find_key_value(w, we, "value");
    char tmp[32] = {0};
    if (v && parse_json_str_at(v, tmp, sizeof(tmp))) *dst = fz_parse_hex_str(tmp, *dst);
}

static void parse_prop_str(const char* ps, const char* pe, const char* key, char* dst, int cap) {
    const char* w = find_key_value(ps, pe, key);
    if (!w || *w != '{') return;
    const char* we = match_brace(w, pe);
    const char* v = find_key_value(w, we, "value");
    if (v) parse_json_str_at(v, dst, cap);
}

static void parse_prop_hotkey(const char* ps, const char* pe, const char* key, FzHotkey* dst) {
    const char* w = find_key_value(ps, pe, key);
    if (!w || *w != '{') return;
    const char* we = match_brace(w, pe);
    const char* v = find_key_value(w, we, "value");
    if (!v || *v != '{') return;
    const char* ve = match_brace(v, we);
    const char* f;
    if ((f = find_key_value(v, ve, "win"))) dst->win = parse_json_bool_at(f, dst->win);
    if ((f = find_key_value(v, ve, "ctrl"))) dst->ctrl = parse_json_bool_at(f, dst->ctrl);
    if ((f = find_key_value(v, ve, "alt"))) dst->alt = parse_json_bool_at(f, dst->alt);
    if ((f = find_key_value(v, ve, "shift"))) dst->shift = parse_json_bool_at(f, dst->shift);
    if ((f = find_key_value(v, ve, "code"))) dst->code = parse_json_int_at(f, dst->code);
}

static void write_json_str_escaped(FILE* fp, const char* s) {
    fputc('"', fp);
    for (const unsigned char* p = (const unsigned char*)s; p && *p; p++) {
        if (*p == '"') fputs("\\\"", fp);
        else if (*p == '\\') fputs("\\\\", fp);
        else if (*p == '\n') fputs("\\n", fp);
        else if (*p == '\r') fputs("\\r", fp);
        else if (*p == '\t') fputs("\\t", fp);
        else if (*p < 32) fputc(' ', fp);
        else fputc(*p, fp);
    }
    fputc('"', fp);
}

static const char* kind_to_type_str(int kind) {
    switch (kind) {
        case FZ_KIND_BLANK: return "blank";
        case FZ_KIND_FOCUS: return "focus";
        case FZ_KIND_COLUMNS: return "columns";
        case FZ_KIND_ROWS: return "rows";
        case FZ_KIND_GRID: return "grid";
        case FZ_KIND_PRIORITY_GRID: return "priority-grid";
        case FZ_KIND_VERTICAL_HALVES: return "vertical-halves";
        case FZ_KIND_HORIZONTAL_HALVES: return "horizontal-halves";
        default: return "blank";
    }
}

static int type_str_to_kind(const char* s) {
    if (strcmp(s, "blank") == 0) return FZ_KIND_BLANK;
    if (strcmp(s, "focus") == 0) return FZ_KIND_FOCUS;
    if (strcmp(s, "columns") == 0) return FZ_KIND_COLUMNS;
    if (strcmp(s, "rows") == 0) return FZ_KIND_ROWS;
    if (strcmp(s, "grid") == 0) return FZ_KIND_GRID;
    if (strcmp(s, "priority-grid") == 0) return FZ_KIND_PRIORITY_GRID;
    if (strcmp(s, "vertical-halves") == 0) return FZ_KIND_VERTICAL_HALVES;
    if (strcmp(s, "horizontal-halves") == 0) return FZ_KIND_HORIZONTAL_HALVES;
    return -1;
}

void fz_init_default_state(void) {
    memset(&g_fz.settings, 0, sizeof(g_fz.settings));
    g_fz.settings.shift_drag = 1;
    g_fz.settings.overlapping_zones_algorithm = 2;
    g_fz.settings.display_or_workarea_change_move = 1;
    g_fz.settings.zone_set_change_move = 1;
    g_fz.settings.quick_layout_switch = 1;
    g_fz.settings.flash_zones_on_quick_switch = 1;
    g_fz.settings.use_cursorpos_editor_screen = 1;
    g_fz.settings.zone_highlight_color = 0x0078D7;
    g_fz.settings.zone_border_color = 0xFFFFFF;
    g_fz.settings.zone_color = 0xF5FCFF;
    g_fz.settings.zone_number_color = 0x000000;
    g_fz.settings.highlight_opacity = 50;
    g_fz.settings.system_theme = 1;
    g_fz.settings.dark_theme = 0;
    g_fz.settings.language = FZ_LANG_AUTO;
    g_fz.settings.show_zone_number = 1;
    g_fz.settings.layout_name_label_enabled = 1;
    g_fz.settings.layout_name_label_placement = 1;
    g_fz.settings.layout_name_label_text_color = 0xFFFFFF;
    g_fz.settings.layout_name_label_bg_color = 0x262626;
    g_fz.settings.layout_name_label_font_size = 36;
    g_fz.settings.layout_name_label_padding = 12;
    g_fz.settings.layout_name_label_duration = 1500;
    g_fz.settings.editor_hotkey = (FzHotkey){ 1, 0, 0, 0, VK_OEM_3 };
    g_fz.settings.window_switching = 1;
    g_fz.settings.next_tab_hotkey = (FzHotkey){ 1, 0, 0, 0, VK_NEXT };
    g_fz.settings.prev_tab_hotkey = (FzHotkey){ 1, 0, 0, 0, VK_PRIOR };
    g_fz.settings.monitor_rotation = 0;
    g_fz.settings.monitor_rotation_hotkey = (FzHotkey){ 0, 0, 1, 0, 'X' };

    // 8 大默认内置模板（包含垂直二等分、水平二等分；默认内部间距 4px，屏幕外边距 0px）
    g_fz.templates[0] = (FzTemplate){ FZ_KIND_BLANK, 0, 0, 0, 0, -1 };
    g_fz.templates[1] = (FzTemplate){ FZ_KIND_FOCUS, 0, 0, 3, 20, -1 };
    g_fz.templates[2] = (FzTemplate){ FZ_KIND_COLUMNS, 1, 4, 3, 20, -1 };
    g_fz.templates[3] = (FzTemplate){ FZ_KIND_ROWS, 1, 4, 3, 20, -1 };
    g_fz.templates[4] = (FzTemplate){ FZ_KIND_GRID, 1, 4, 3, 20, -1 };
    g_fz.templates[5] = (FzTemplate){ FZ_KIND_PRIORITY_GRID, 1, 4, 3, 20, -1 };
    g_fz.templates[6] = (FzTemplate){ FZ_KIND_VERTICAL_HALVES, 1, 4, 2, 10, -1 };
    g_fz.templates[7] = (FzTemplate){ FZ_KIND_HORIZONTAL_HALVES, 1, 4, 2, 10, -1 };
    g_fz.custom_count = 0;
    g_fz.applied_count = 0;
    g_fz.history_count = 0;
}

static void load_settings_file(const char* dir) {
    char path[MAX_PATH];
    snprintf(path, MAX_PATH, "%s\\settings.json", dir);
    size_t len = 0;
    char* raw = fz_read_file_utf8(path, &len);
    if (!raw) return;
    const char* end = raw + len;
    const char* props = find_key_value(skip_ws(raw), end, "properties");
    if (props && *props == '{') {
        const char* pe = match_brace(props, end);
        parse_prop_bool(props, pe, "fancyzones_shiftDrag", &g_fz.settings.shift_drag);
        parse_prop_bool(props, pe, "fancyzones_mouseSwitch", &g_fz.settings.mouse_switch);
        parse_prop_bool(props, pe, "fancyzones_mouseMiddleClickSpanningMultipleZones", &g_fz.settings.mouse_middle_span);
        parse_prop_bool(props, pe, "fancyzones_mouseWheelLayoutSwitch", &g_fz.settings.mouse_wheel_layout_switch);
        parse_prop_bool(props, pe, "fancyzones_overrideSnapHotkeys", &g_fz.settings.override_snap_hotkeys);
        parse_prop_bool(props, pe, "fancyzones_moveWindowAcrossMonitors", &g_fz.settings.move_window_across_monitors);
        parse_prop_bool(props, pe, "fancyzones_moveWindowsBasedOnPosition", &g_fz.settings.move_windows_based_on_position);
        parse_prop_int(props, pe, "fancyzones_overlappingZonesAlgorithm", &g_fz.settings.overlapping_zones_algorithm);
        parse_prop_bool(props, pe, "fancyzones_displayOrWorkAreaChange_moveWindows", &g_fz.settings.display_or_workarea_change_move);
        parse_prop_bool(props, pe, "fancyzones_zoneSetChange_moveWindows", &g_fz.settings.zone_set_change_move);
        parse_prop_bool(props, pe, "fancyzones_appLastZone_moveWindows", &g_fz.settings.app_last_zone_move);
        parse_prop_bool(props, pe, "fancyzones_openWindowOnActiveMonitor", &g_fz.settings.open_window_on_active_monitor);
        parse_prop_bool(props, pe, "fancyzones_restoreSize", &g_fz.settings.restore_size);
        parse_prop_bool(props, pe, "fancyzones_quickLayoutSwitch", &g_fz.settings.quick_layout_switch);
        parse_prop_bool(props, pe, "fancyzones_flashZonesOnQuickSwitch", &g_fz.settings.flash_zones_on_quick_switch);
        parse_prop_bool(props, pe, "use_cursorpos_editor_startupscreen", &g_fz.settings.use_cursorpos_editor_screen);
        parse_prop_bool(props, pe, "fancyzones_show_on_all_monitors", &g_fz.settings.show_on_all_monitors);
        parse_prop_bool(props, pe, "fancyzones_span_zones_across_monitors", &g_fz.settings.span_zones_across_monitors);
        parse_prop_bool(props, pe, "fancyzones_makeDraggedWindowTransparent", &g_fz.settings.make_dragged_window_transparent);
        parse_prop_bool(props, pe, "fancyzones_allowPopupWindowSnap", &g_fz.settings.allow_popup_window_snap);
        parse_prop_bool(props, pe, "fancyzones_allowChildWindowSnap", &g_fz.settings.allow_child_window_snap);
        parse_prop_bool(props, pe, "fancyzones_disableRoundCornersOnSnap", &g_fz.settings.disable_round_corners_on_snap);
        parse_prop_color(props, pe, "fancyzones_zoneHighlightColor", &g_fz.settings.zone_highlight_color);
        parse_prop_color(props, pe, "fancyzones_zoneBorderColor", &g_fz.settings.zone_border_color);
        parse_prop_color(props, pe, "fancyzones_zoneColor", &g_fz.settings.zone_color);
        parse_prop_color(props, pe, "fancyzones_zoneNumberColor", &g_fz.settings.zone_number_color);
        parse_prop_int(props, pe, "fancyzones_highlight_opacity", &g_fz.settings.highlight_opacity);
        parse_prop_bool(props, pe, "fancyzones_systemTheme", &g_fz.settings.system_theme);
        parse_prop_bool(props, pe, "blood_darkTheme", &g_fz.settings.dark_theme);
        parse_prop_int(props, pe, "blood_language", &g_fz.settings.language);
        parse_prop_bool(props, pe, "fancyzones_showZoneNumber", &g_fz.settings.show_zone_number);
        parse_prop_bool(props, pe, "fancyzones_layoutNameLabelEnabled", &g_fz.settings.layout_name_label_enabled);
        parse_prop_int(props, pe, "fancyzones_layoutNameLabelPlacement", &g_fz.settings.layout_name_label_placement);
        parse_prop_color(props, pe, "fancyzones_layoutNameLabelTextColor", &g_fz.settings.layout_name_label_text_color);
        parse_prop_color(props, pe, "fancyzones_layoutNameLabelBackgroundColor", &g_fz.settings.layout_name_label_bg_color);
        parse_prop_int(props, pe, "fancyzones_layoutNameLabelFontSize", &g_fz.settings.layout_name_label_font_size);
        parse_prop_int(props, pe, "fancyzones_layoutNameLabelPadding", &g_fz.settings.layout_name_label_padding);
        parse_prop_int(props, pe, "fancyzones_layoutNameLabelDuration", &g_fz.settings.layout_name_label_duration);
        parse_prop_hotkey(props, pe, "fancyzones_editor_hotkey", &g_fz.settings.editor_hotkey);
        parse_prop_bool(props, pe, "fancyzones_windowSwitching", &g_fz.settings.window_switching);
        parse_prop_hotkey(props, pe, "fancyzones_nextTab_hotkey", &g_fz.settings.next_tab_hotkey);
        parse_prop_hotkey(props, pe, "fancyzones_prevTab_hotkey", &g_fz.settings.prev_tab_hotkey);
        parse_prop_bool(props, pe, "fancyzones_monitorRotation", &g_fz.settings.monitor_rotation);
        parse_prop_hotkey(props, pe, "fancyzones_monitorRotation_hotkey", &g_fz.settings.monitor_rotation_hotkey);
        parse_prop_str(props, pe, "fancyzones_excluded_apps", g_fz.settings.excluded_apps, sizeof(g_fz.settings.excluded_apps));
    }
    free(raw);
}

static void load_templates_file(const char* dir) {
    char path[MAX_PATH];
    snprintf(path, MAX_PATH, "%s\\layout-templates.json", dir);
    size_t len = 0;
    char* raw = fz_read_file_utf8(path, &len);
    if (!raw) return;
    const char* end = raw + len;
    const char* arr = find_key_value(skip_ws(raw), end, "layout-templates");
    if (arr && *arr == '[') {
        const char* ae = match_brace(arr, end);
        const char* p = skip_ws(arr + 1);
        while (p < ae && *p == '{') {
            const char* oe = match_brace(p, ae);
            char typ[32] = {0};
            const char* v = find_key_value(p, oe, "type");
            if (v && parse_json_str_at(v, typ, sizeof(typ))) {
                int k = type_str_to_kind(typ);
                if (k >= 0 && k < FZ_TEMPLATE_COUNT) {
                    FzTemplate* t = &g_fz.templates[k];
                    t->kind = k;
                    if ((v = find_key_value(p, oe, "show-spacing"))) t->show_spacing = parse_json_bool_at(v, t->show_spacing);
                    if ((v = find_key_value(p, oe, "spacing"))) t->spacing = parse_json_int_at(v, t->spacing);
                    if ((v = find_key_value(p, oe, "zone-count"))) t->zone_count = parse_json_int_at(v, t->zone_count);
                    if ((v = find_key_value(p, oe, "sensitivity-radius"))) t->sensitivity_radius = parse_json_int_at(v, t->sensitivity_radius);
                }
            }
            p = skip_ws(oe);
            if (p < ae && *p == ',') p = skip_ws(p + 1);
        }
    }
    free(raw);
}

static void load_custom_layouts_file(const char* dir) {
    char path[MAX_PATH];
    snprintf(path, MAX_PATH, "%s\\custom-layouts.json", dir);
    size_t len = 0;
    char* raw = fz_read_file_utf8(path, &len);
    if (!raw) return;
    g_fz.custom_count = 0;
    const char* end = raw + len;
    const char* arr = find_key_value(skip_ws(raw), end, "custom-layouts");
    if (arr && *arr == '[') {
        const char* ae = match_brace(arr, end);
        const char* p = skip_ws(arr + 1);
        while (p < ae && *p == '{' && g_fz.custom_count < FZ_MAX_CUSTOM_LAYOUTS) {
            const char* oe = match_brace(p, ae);
            FzCustomLayout* cl = &g_fz.custom_layouts[g_fz.custom_count];
            memset(cl, 0, sizeof(*cl));
            cl->hotkey_index = -1;
            const char* v;
            if ((v = find_key_value(p, oe, "uuid"))) parse_json_str_at(v, cl->uuid, sizeof(cl->uuid));
            if ((v = find_key_value(p, oe, "name"))) parse_json_str_at(v, cl->name, sizeof(cl->name));
            char typ[32] = "grid";
            if ((v = find_key_value(p, oe, "type"))) parse_json_str_at(v, typ, sizeof(typ));
            const char* info = find_key_value(p, oe, "info");
            if (info && *info == '{') {
                const char* ie = match_brace(info, oe);
                if (strcmp(typ, "canvas") == 0) {
                    cl->is_canvas = 1;
                    cl->ref_width = 1920;
                    cl->ref_height = 1080;
                    cl->sensitivity_radius = 20;
                    if ((v = find_key_value(info, ie, "ref-width"))) cl->ref_width = parse_json_int_at(v, 1920);
                    if ((v = find_key_value(info, ie, "ref-height"))) cl->ref_height = parse_json_int_at(v, 1080);
                    if ((v = find_key_value(info, ie, "sensitivity-radius"))) cl->sensitivity_radius = parse_json_int_at(v, 20);
                    const char* za = find_key_value(info, ie, "zones");
                    if (za && *za == '[') {
                        const char* ze = match_brace(za, ie);
                        const char* zp = skip_ws(za + 1);
                        while (zp < ze && *zp == '{' && cl->canvas_zone_count < FZ_MAX_ZONES) {
                            const char* zoe = match_brace(zp, ze);
                            FzCanvasZone* cz = &cl->canvas_zones[cl->canvas_zone_count++];
                            cz->x = 0; cz->y = 0; cz->width = 640; cz->height = 480;
                            if ((v = find_key_value(zp, zoe, "X"))) cz->x = parse_json_int_at(v, 0);
                            if ((v = find_key_value(zp, zoe, "Y"))) cz->y = parse_json_int_at(v, 0);
                            if ((v = find_key_value(zp, zoe, "width"))) cz->width = parse_json_int_at(v, 640);
                            if ((v = find_key_value(zp, zoe, "height"))) cz->height = parse_json_int_at(v, 480);
                            zp = skip_ws(zoe);
                            if (zp < ze && *zp == ',') zp = skip_ws(zp + 1);
                        }
                    }
                    g_fz.custom_count++;
                } else {
                    cl->is_canvas = 0;
                    cl->rows = 1; cl->cols = 1; cl->show_spacing = 1; cl->spacing = 4; cl->sensitivity_radius = 20;
                    if ((v = find_key_value(info, ie, "rows"))) cl->rows = parse_json_int_at(v, 1);
                    if ((v = find_key_value(info, ie, "columns"))) cl->cols = parse_json_int_at(v, 1);
                    if ((v = find_key_value(info, ie, "show-spacing"))) cl->show_spacing = parse_json_bool_at(v, 1);
                    if ((v = find_key_value(info, ie, "spacing"))) cl->spacing = parse_json_int_at(v, 4);
                    if ((v = find_key_value(info, ie, "sensitivity-radius"))) cl->sensitivity_radius = parse_json_int_at(v, 20);
                    if (cl->rows >= 1 && cl->rows <= FZ_MAX_GRID_DIM && cl->cols >= 1 && cl->cols <= FZ_MAX_GRID_DIM) {
                        const char* rp = find_key_value(info, ie, "rows-percentage");
                        if (rp && *rp == '[') {
                            const char* rpe = match_brace(rp, ie);
                            const char* q = skip_ws(rp + 1);
                            for (int r = 0; r < cl->rows && q < rpe; r++) {
                                cl->rows_pct[r] = parse_json_int_at(q, 10000 / cl->rows);
                                while (q < rpe && *q != ',' && *q != ']') q++;
                                if (q < rpe && *q == ',') q = skip_ws(q + 1);
                            }
                        }
                        const char* cp = find_key_value(info, ie, "columns-percentage");
                        if (cp && *cp == '[') {
                            const char* cpe = match_brace(cp, ie);
                            const char* q = skip_ws(cp + 1);
                            for (int c = 0; c < cl->cols && q < cpe; c++) {
                                cl->cols_pct[c] = parse_json_int_at(q, 10000 / cl->cols);
                                while (q < cpe && *q != ',' && *q != ']') q++;
                                if (q < cpe && *q == ',') q = skip_ws(q + 1);
                            }
                        }
                        const char* cm = find_key_value(info, ie, "cell-child-map");
                        if (cm && *cm == '[') {
                            const char* cme = match_brace(cm, ie);
                            const char* q = skip_ws(cm + 1);
                            for (int r = 0; r < cl->rows && q < cme && *q == '['; r++) {
                                const char* re = match_brace(q, cme);
                                const char* rq = skip_ws(q + 1);
                                for (int c = 0; c < cl->cols && rq < re; c++) {
                                    cl->cell_map[r * cl->cols + c] = parse_json_int_at(rq, 0);
                                    while (rq < re && *rq != ',' && *rq != ']') rq++;
                                    if (rq < re && *rq == ',') rq = skip_ws(rq + 1);
                                }
                                q = skip_ws(re);
                                if (q < cme && *q == ',') q = skip_ws(q + 1);
                            }
                        }
                        g_fz.custom_count++;
                    }
                }
            }
            p = skip_ws(oe);
            if (p < ae && *p == ',') p = skip_ws(p + 1);
        }
    }
    free(raw);
}

static void load_applied_layouts_file(const char* dir) {
    char path[MAX_PATH];
    snprintf(path, MAX_PATH, "%s\\applied-layouts.json", dir);
    size_t len = 0;
    char* raw = fz_read_file_utf8(path, &len);
    if (!raw) return;
    g_fz.applied_count = 0;
    const char* end = raw + len;
    const char* arr = find_key_value(skip_ws(raw), end, "applied-layouts");
    if (arr && *arr == '[') {
        const char* ae = match_brace(arr, end);
        const char* p = skip_ws(arr + 1);
        while (p < ae && *p == '{' && g_fz.applied_count < FZ_MAX_APPLIED) {
            const char* oe = match_brace(p, ae);
            const char* dev = find_key_value(p, oe, "device");
            const char* app = find_key_value(p, oe, "applied-layout");
            if (dev && *dev == '{' && app && *app == '{') {
                const char* de = match_brace(dev, oe);
                const char* appe = match_brace(app, oe);
                FzAppliedEntry* e = &g_fz.applied[g_fz.applied_count++];
                memset(e, 0, sizeof(*e));
                strcpy_s(e->uuid, sizeof(e->uuid), "{00000000-0000-0000-0000-000000000000}");
                strcpy_s(e->layout_type, sizeof(e->layout_type), "priority-grid");
                e->show_spacing = 1; e->spacing = 4; e->zone_count = 3; e->sensitivity_radius = 20;
                const char* v;
                if ((v = find_key_value(dev, de, "monitor"))) parse_json_str_at(v, e->monitor, sizeof(e->monitor));
                if ((v = find_key_value(dev, de, "monitor-instance"))) parse_json_str_at(v, e->monitor_instance, sizeof(e->monitor_instance));
                if ((v = find_key_value(dev, de, "serial-number"))) parse_json_str_at(v, e->serial_number, sizeof(e->serial_number));
                if ((v = find_key_value(dev, de, "monitor-number"))) e->monitor_number = parse_json_int_at(v, 0);
                if ((v = find_key_value(dev, de, "virtual-desktop"))) parse_json_str_at(v, e->virtual_desktop, sizeof(e->virtual_desktop));
                if ((v = find_key_value(app, appe, "uuid"))) parse_json_str_at(v, e->uuid, sizeof(e->uuid));
                if ((v = find_key_value(app, appe, "type"))) parse_json_str_at(v, e->layout_type, sizeof(e->layout_type));
                if ((v = find_key_value(app, appe, "show-spacing"))) e->show_spacing = parse_json_bool_at(v, 1);
                if ((v = find_key_value(app, appe, "spacing"))) e->spacing = parse_json_int_at(v, 16);
                if ((v = find_key_value(app, appe, "zone-count"))) e->zone_count = parse_json_int_at(v, 3);
                if ((v = find_key_value(app, appe, "sensitivity-radius"))) e->sensitivity_radius = parse_json_int_at(v, 20);
            }
            p = skip_ws(oe);
            if (p < ae && *p == ',') p = skip_ws(p + 1);
        }
    }
    free(raw);
}

static void load_layout_hotkeys_file(const char* dir) {
    char path[MAX_PATH];
    snprintf(path, MAX_PATH, "%s\\layout-hotkeys.json", dir);
    size_t len = 0;
    char* raw = fz_read_file_utf8(path, &len);
    if (!raw) return;
    const char* end = raw + len;
    const char* arr = find_key_value(skip_ws(raw), end, "layout-hotkeys");
    if (arr && *arr == '[') {
        const char* ae = match_brace(arr, end);
        const char* p = skip_ws(arr + 1);
        while (p < ae && *p == '{') {
            const char* oe = match_brace(p, ae);
            char id[64] = {0};
            int32_t key = -1;
            const char* v;
            if ((v = find_key_value(p, oe, "layout-id"))) parse_json_str_at(v, id, sizeof(id));
            if ((v = find_key_value(p, oe, "key"))) key = parse_json_int_at(v, -1);
            if (id[0] && key >= 0 && key <= 9) {
                for (int i = 0; i < g_fz.custom_count; i++) {
                    if (_stricmp(g_fz.custom_layouts[i].uuid, id) == 0) g_fz.custom_layouts[i].hotkey_index = key;
                }
            }
            p = skip_ws(oe);
            if (p < ae && *p == ',') p = skip_ws(p + 1);
        }
    }
    free(raw);
}

void fz_load_config(const char* dir) {
    load_settings_file(dir);
    load_templates_file(dir);
    load_custom_layouts_file(dir);
    load_applied_layouts_file(dir);
    load_layout_hotkeys_file(dir);
    fz_refresh_theme();
    fz_refresh_language();
}

static void save_hotkey_json(FILE* fp, const FzHotkey* hk) {
    fprintf(fp, "{\"value\":{\"win\":%s,\"ctrl\":%s,\"alt\":%s,\"shift\":%s,\"code\":%d,\"key\":\"\"}}",
        hk->win ? "true" : "false", hk->ctrl ? "true" : "false",
        hk->alt ? "true" : "false", hk->shift ? "true" : "false", hk->code);
}

void fz_save_config(void) {
    fz_ensure_dir_utf8(g_fz.config_dir);
    char path[MAX_PATH];
    WCHAR wpath[MAX_PATH];
    FILE* fp;
    char c1[16], c2[16], c3[16], c4[16], c5[16], c6[16];
    fz_hex_to_str(g_fz.settings.zone_highlight_color, c1, sizeof(c1));
    fz_hex_to_str(g_fz.settings.zone_border_color, c2, sizeof(c2));
    fz_hex_to_str(g_fz.settings.zone_color, c3, sizeof(c3));
    fz_hex_to_str(g_fz.settings.zone_number_color, c4, sizeof(c4));
    fz_hex_to_str(g_fz.settings.layout_name_label_text_color, c5, sizeof(c5));
    fz_hex_to_str(g_fz.settings.layout_name_label_bg_color, c6, sizeof(c6));

    // 1. settings.json
    snprintf(path, MAX_PATH, "%s\\settings.json", g_fz.config_dir);
    fz_utf8_to_wide(path, wpath, MAX_PATH);
    fp = _wfopen(wpath, L"wb");
    if (fp) {
        FzSettings* s = &g_fz.settings;
        fputs("{\"properties\":{", fp);
        fprintf(fp, "\"fancyzones_shiftDrag\":{\"value\":%s},", s->shift_drag ? "true" : "false");
        fprintf(fp, "\"fancyzones_mouseSwitch\":{\"value\":%s},", s->mouse_switch ? "true" : "false");
        fprintf(fp, "\"fancyzones_mouseMiddleClickSpanningMultipleZones\":{\"value\":%s},", s->mouse_middle_span ? "true" : "false");
        fprintf(fp, "\"fancyzones_mouseWheelLayoutSwitch\":{\"value\":%s},", s->mouse_wheel_layout_switch ? "true" : "false");
        fprintf(fp, "\"fancyzones_overrideSnapHotkeys\":{\"value\":%s},", s->override_snap_hotkeys ? "true" : "false");
        fprintf(fp, "\"fancyzones_moveWindowAcrossMonitors\":{\"value\":%s},", s->move_window_across_monitors ? "true" : "false");
        fprintf(fp, "\"fancyzones_moveWindowsBasedOnPosition\":{\"value\":%s},", s->move_windows_based_on_position ? "true" : "false");
        fprintf(fp, "\"fancyzones_overlappingZonesAlgorithm\":{\"value\":%d},", s->overlapping_zones_algorithm);
        fprintf(fp, "\"fancyzones_displayOrWorkAreaChange_moveWindows\":{\"value\":%s},", s->display_or_workarea_change_move ? "true" : "false");
        fprintf(fp, "\"fancyzones_zoneSetChange_moveWindows\":{\"value\":%s},", s->zone_set_change_move ? "true" : "false");
        fprintf(fp, "\"fancyzones_appLastZone_moveWindows\":{\"value\":%s},", s->app_last_zone_move ? "true" : "false");
        fprintf(fp, "\"fancyzones_openWindowOnActiveMonitor\":{\"value\":%s},", s->open_window_on_active_monitor ? "true" : "false");
        fprintf(fp, "\"fancyzones_restoreSize\":{\"value\":%s},", s->restore_size ? "true" : "false");
        fprintf(fp, "\"fancyzones_quickLayoutSwitch\":{\"value\":%s},", s->quick_layout_switch ? "true" : "false");
        fprintf(fp, "\"fancyzones_flashZonesOnQuickSwitch\":{\"value\":%s},", s->flash_zones_on_quick_switch ? "true" : "false");
        fprintf(fp, "\"use_cursorpos_editor_startupscreen\":{\"value\":%s},", s->use_cursorpos_editor_screen ? "true" : "false");
        fprintf(fp, "\"fancyzones_show_on_all_monitors\":{\"value\":%s},", s->show_on_all_monitors ? "true" : "false");
        fprintf(fp, "\"fancyzones_span_zones_across_monitors\":{\"value\":%s},", s->span_zones_across_monitors ? "true" : "false");
        fprintf(fp, "\"fancyzones_makeDraggedWindowTransparent\":{\"value\":%s},", s->make_dragged_window_transparent ? "true" : "false");
        fprintf(fp, "\"fancyzones_allowPopupWindowSnap\":{\"value\":%s},", s->allow_popup_window_snap ? "true" : "false");
        fprintf(fp, "\"fancyzones_allowChildWindowSnap\":{\"value\":%s},", s->allow_child_window_snap ? "true" : "false");
        fprintf(fp, "\"fancyzones_disableRoundCornersOnSnap\":{\"value\":%s},", s->disable_round_corners_on_snap ? "true" : "false");
        fprintf(fp, "\"fancyzones_zoneHighlightColor\":{\"value\":\"%s\"},", c1);
        fprintf(fp, "\"fancyzones_highlight_opacity\":{\"value\":%d},", s->highlight_opacity);
        fprintf(fp, "\"fancyzones_zoneBorderColor\":{\"value\":\"%s\"},", c2);
        fprintf(fp, "\"fancyzones_zoneColor\":{\"value\":\"%s\"},", c3);
        fprintf(fp, "\"fancyzones_zoneNumberColor\":{\"value\":\"%s\"},", c4);
        fprintf(fp, "\"fancyzones_systemTheme\":{\"value\":%s},", s->system_theme ? "true" : "false");
        fprintf(fp, "\"blood_darkTheme\":{\"value\":%s},", s->dark_theme ? "true" : "false");
        fprintf(fp, "\"blood_language\":{\"value\":%d},", s->language);
        fprintf(fp, "\"fancyzones_showZoneNumber\":{\"value\":%s},", s->show_zone_number ? "true" : "false");
        fprintf(fp, "\"fancyzones_layoutNameLabelEnabled\":{\"value\":%s},", s->layout_name_label_enabled ? "true" : "false");
        fprintf(fp, "\"fancyzones_layoutNameLabelPlacement\":{\"value\":%d},", s->layout_name_label_placement);
        fprintf(fp, "\"fancyzones_layoutNameLabelTextColor\":{\"value\":\"%s\"},", c5);
        fprintf(fp, "\"fancyzones_layoutNameLabelBackgroundColor\":{\"value\":\"%s\"},", c6);
        fprintf(fp, "\"fancyzones_layoutNameLabelFontSize\":{\"value\":%d},", s->layout_name_label_font_size);
        fprintf(fp, "\"fancyzones_layoutNameLabelPadding\":{\"value\":%d},", s->layout_name_label_padding);
        fprintf(fp, "\"fancyzones_layoutNameLabelDuration\":{\"value\":%d},", s->layout_name_label_duration);
        fputs("\"fancyzones_editor_hotkey\":", fp); save_hotkey_json(fp, &s->editor_hotkey); fputc(',', fp);
        fprintf(fp, "\"fancyzones_windowSwitching\":{\"value\":%s},", s->window_switching ? "true" : "false");
        fputs("\"fancyzones_nextTab_hotkey\":", fp); save_hotkey_json(fp, &s->next_tab_hotkey); fputc(',', fp);
        fputs("\"fancyzones_prevTab_hotkey\":", fp); save_hotkey_json(fp, &s->prev_tab_hotkey); fputc(',', fp);
        fprintf(fp, "\"fancyzones_monitorRotation\":{\"value\":%s},", s->monitor_rotation ? "true" : "false");
        fputs("\"fancyzones_monitorRotation_hotkey\":", fp); save_hotkey_json(fp, &s->monitor_rotation_hotkey); fputc(',', fp);
        fputs("\"fancyzones_excluded_apps\":{\"value\":", fp); write_json_str_escaped(fp, s->excluded_apps); fputc('}', fp);
        fputs("},\"name\":\"FancyZones\",\"version\":\"1.0\"}", fp);
        fclose(fp);
    }

    // 2. layout-templates.json
    snprintf(path, MAX_PATH, "%s\\layout-templates.json", g_fz.config_dir);
    fz_utf8_to_wide(path, wpath, MAX_PATH);
    fp = _wfopen(wpath, L"wb");
    if (fp) {
        fputs("{\n  \"layout-templates\": [\n", fp);
        for (int i = 0; i < FZ_TEMPLATE_COUNT; i++) {
            FzTemplate* t = &g_fz.templates[i];
            fprintf(fp, "    {\n      \"type\": \"%s\",\n      \"show-spacing\": %s,\n      \"spacing\": %d,\n      \"zone-count\": %d,\n      \"sensitivity-radius\": %d\n    }%s\n",
                kind_to_type_str(t->kind), t->show_spacing ? "true" : "false",
                t->spacing, t->zone_count, t->sensitivity_radius, (i < FZ_TEMPLATE_COUNT - 1) ? "," : "");
        }
        fputs("  ]\n}\n", fp);
        fclose(fp);
    }

    // 3. custom-layouts.json
    snprintf(path, MAX_PATH, "%s\\custom-layouts.json", g_fz.config_dir);
    fz_utf8_to_wide(path, wpath, MAX_PATH);
    fp = _wfopen(wpath, L"wb");
    if (fp) {
        fputs("{\n  \"custom-layouts\": [\n", fp);
        for (int i = 0; i < g_fz.custom_count; i++) {
            FzCustomLayout* cl = &g_fz.custom_layouts[i];
            fputs("    {\n      \"uuid\": ", fp); write_json_str_escaped(fp, cl->uuid);
            fputs(",\n      \"name\": ", fp); write_json_str_escaped(fp, cl->name);
            if (cl->is_canvas) {
                fprintf(fp, ",\n      \"type\": \"canvas\",\n      \"info\": {\n        \"ref-width\": %d,\n        \"ref-height\": %d,\n        \"zones\": [",
                    cl->ref_width, cl->ref_height);
                for (int z = 0; z < cl->canvas_zone_count; z++) {
                    FzCanvasZone* cz = &cl->canvas_zones[z];
                    fprintf(fp, "\n          { \"X\": %d, \"Y\": %d, \"width\": %d, \"height\": %d }%s",
                        cz->x, cz->y, cz->width, cz->height, (z + 1 < cl->canvas_zone_count) ? "," : "");
                }
                if (cl->canvas_zone_count > 0) fputs("\n        ", fp);
                fprintf(fp, "],\n        \"sensitivity-radius\": %d\n      }\n    }%s\n",
                    cl->sensitivity_radius, (i + 1 < g_fz.custom_count) ? "," : "");
            } else {
                fprintf(fp, ",\n      \"type\": \"grid\",\n      \"info\": {\n        \"rows\": %d,\n        \"columns\": %d,\n        \"rows-percentage\": [",
                    cl->rows, cl->cols);
                for (int r = 0; r < cl->rows; r++) fprintf(fp, "%d%s", cl->rows_pct[r], (r + 1 < cl->rows) ? ", " : "");
                fputs("],\n        \"columns-percentage\": [", fp);
                for (int c = 0; c < cl->cols; c++) fprintf(fp, "%d%s", cl->cols_pct[c], (c + 1 < cl->cols) ? ", " : "");
                fputs("],\n        \"cell-child-map\": [", fp);
                for (int r = 0; r < cl->rows; r++) {
                    fputc('[', fp);
                    for (int c = 0; c < cl->cols; c++)
                        fprintf(fp, "%d%s", cl->cell_map[r * cl->cols + c], (c + 1 < cl->cols) ? ", " : "");
                    fprintf(fp, "]%s", (r + 1 < cl->rows) ? ", " : "");
                }
                fprintf(fp, "],\n        \"show-spacing\": %s,\n        \"spacing\": %d,\n        \"sensitivity-radius\": %d\n      }\n    }%s\n",
                    cl->show_spacing ? "true" : "false", cl->spacing, cl->sensitivity_radius,
                    (i + 1 < g_fz.custom_count) ? "," : "");
            }
        }
        fputs("  ]\n}\n", fp);
        fclose(fp);
    }

    // 4. applied-layouts.json
    snprintf(path, MAX_PATH, "%s\\applied-layouts.json", g_fz.config_dir);
    fz_utf8_to_wide(path, wpath, MAX_PATH);
    fp = _wfopen(wpath, L"wb");
    if (fp) {
        fputs("{\n  \"applied-layouts\": [\n", fp);
        for (int i = 0; i < g_fz.applied_count; i++) {
            FzAppliedEntry* e = &g_fz.applied[i];
            fputs("    {\n      \"device\": {\n        \"monitor\": ", fp); write_json_str_escaped(fp, e->monitor);
            fputs(",\n        \"monitor-instance\": ", fp); write_json_str_escaped(fp, e->monitor_instance);
            fprintf(fp, ",\n        \"monitor-number\": %d,\n        \"serial-number\": ", e->monitor_number);
            write_json_str_escaped(fp, e->serial_number);
            fputs(",\n        \"virtual-desktop\": ", fp); write_json_str_escaped(fp, e->virtual_desktop);
            fputs("\n      },\n      \"applied-layout\": {\n        \"uuid\": ", fp); write_json_str_escaped(fp, e->uuid);
            fputs(",\n        \"type\": ", fp); write_json_str_escaped(fp, e->layout_type);
            fprintf(fp, ",\n        \"show-spacing\": %s,\n        \"spacing\": %d,\n        \"zone-count\": %d,\n        \"sensitivity-radius\": %d\n      }\n    }%s\n",
                e->show_spacing ? "true" : "false", e->spacing, e->zone_count, e->sensitivity_radius,
                (i + 1 < g_fz.applied_count) ? "," : "");
        }
        fputs("  ]\n}\n", fp);
        fclose(fp);
    }

    // 5. layout-hotkeys.json
    snprintf(path, MAX_PATH, "%s\\layout-hotkeys.json", g_fz.config_dir);
    fz_utf8_to_wide(path, wpath, MAX_PATH);
    fp = _wfopen(wpath, L"wb");
    if (fp) {
        fputs("{\n  \"layout-hotkeys\": [\n", fp);
        int wrote = 0;
        for (int i = 0; i < g_fz.custom_count; i++) {
            if (g_fz.custom_layouts[i].hotkey_index >= 0 && g_fz.custom_layouts[i].hotkey_index <= 9) {
                if (wrote > 0) fputs(",\n", fp);
                fprintf(fp, "    { \"key\": %d, \"layout-id\": ", g_fz.custom_layouts[i].hotkey_index);
                write_json_str_escaped(fp, g_fz.custom_layouts[i].uuid);
                fputs(" }", fp);
                wrote++;
            }
        }
        if (wrote > 0) fputc('\n', fp);
        fputs("  ]\n}\n", fp);
        fclose(fp);
    }
}

int fz_import_powertoys_config(HWND owner) {
    fz_get_powertoys_dir(g_fz.powertoys_dir, sizeof(g_fz.powertoys_dir));
    char test_path[MAX_PATH];
    snprintf(test_path, MAX_PATH, "%s\\settings.json", g_fz.powertoys_dir);
    WCHAR wtest[MAX_PATH];
    fz_utf8_to_wide(test_path, wtest, MAX_PATH);
    if (GetFileAttributesW(wtest) == INVALID_FILE_ATTRIBUTES) {
        if (owner) MessageBoxW(owner, fz_tr(S_IMPORT_FAIL_MSG), fz_tr(S_IMPORT_FAIL_TITLE), MB_ICONWARNING | MB_OK);
        return 0;
    }
    fz_load_config(g_fz.powertoys_dir);
    fz_save_config();
    fz_unregister_all_hotkeys();
    fz_register_all_hotkeys();
    fz_editor_refresh();
    if (owner) MessageBoxW(owner, fz_tr(S_IMPORT_OK_MSG), fz_tr(S_IMPORT_OK_TITLE), MB_ICONINFORMATION | MB_OK);
    return 1;
}
