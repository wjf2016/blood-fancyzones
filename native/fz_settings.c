#include "fz_native.h"
#include "fz_i18n.h"
#include <commdlg.h>
#include <shellapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// 完整 FancyZones 设置对话框（对齐 PowerToys FancyZones 全部配置项）

static HWND g_s_chk_shift = NULL;
static HWND g_s_chk_rbtn = NULL;
static HWND g_s_chk_mid = NULL;
static HWND g_s_chk_wheel = NULL;
static HWND g_s_chk_override = NULL;
static HWND g_s_chk_cross_mon = NULL;
static HWND g_s_chk_pos_move = NULL;
static HWND g_s_cmb_overlap = NULL;
static HWND g_s_chk_disp_chg = NULL;
static HWND g_s_chk_zone_chg = NULL;
static HWND g_s_chk_last_zone = NULL;
static HWND g_s_chk_restore = NULL;
static HWND g_s_chk_quick = NULL;
static HWND g_s_chk_flash = NULL;
static HWND g_s_chk_show_all = NULL;
static HWND g_s_chk_span = NULL;
static HWND g_s_chk_transp = NULL;
static HWND g_s_chk_popup = NULL;
static HWND g_s_chk_child = NULL;
static HWND g_s_chk_noround = NULL;
static HWND g_s_chk_shownum = NULL;
static HWND g_s_chk_label = NULL;
static HWND g_s_chk_winsw = NULL;
static HWND g_s_chk_rotate = NULL;
static HWND g_s_cmb_theme = NULL;
static HWND g_s_cmb_lang = NULL;
static HWND g_s_chk_autostart = NULL;
static HWND g_s_ed_opacity = NULL;
static HWND g_s_ed_label_dur = NULL;
static HWND g_s_ed_excluded = NULL;

static uint32_t g_tmp_hi = 0x0078D7;
static uint32_t g_tmp_bd = 0xFFFFFF;
static uint32_t g_tmp_fill = 0xF5FCFF;
static uint32_t g_tmp_num = 0x000000;

static void pick_color(HWND owner, uint32_t* target) {
    static COLORREF cust[16] = {0};
    CHOOSECOLORW cc;
    memset(&cc, 0, sizeof(cc));
    cc.lStructSize = sizeof(cc);
    cc.hwndOwner = owner;
    uint32_t r = (*target >> 16) & 0xFF, g = (*target >> 8) & 0xFF, b = *target & 0xFF;
    cc.rgbResult = RGB(r, g, b);
    cc.lpCustColors = cust;
    cc.Flags = CC_FULLOPEN | CC_RGBINIT;
    if (ChooseColorW(&cc)) {
        *target = ((uint32_t)GetRValue(cc.rgbResult) << 16) |
                  ((uint32_t)GetGValue(cc.rgbResult) << 8) |
                  ((uint32_t)GetBValue(cc.rgbResult));
    }
}

static int is_chk(HWND h) {
    return (SendMessageW(h, BM_GETCHECK, 0, 0) == BST_CHECKED) ? 1 : 0;
}

static void apply_from_ui(void) {
    FzSettings* s = &g_fz.settings;
    s->shift_drag = is_chk(g_s_chk_shift);
    s->mouse_switch = is_chk(g_s_chk_rbtn);
    s->mouse_middle_span = is_chk(g_s_chk_mid);
    s->mouse_wheel_layout_switch = is_chk(g_s_chk_wheel);
    s->override_snap_hotkeys = is_chk(g_s_chk_override);
    s->move_window_across_monitors = is_chk(g_s_chk_cross_mon);
    s->move_windows_based_on_position = is_chk(g_s_chk_pos_move);
    s->overlapping_zones_algorithm = (int32_t)SendMessageW(g_s_cmb_overlap, CB_GETCURSEL, 0, 0);
    if (s->overlapping_zones_algorithm < 0) s->overlapping_zones_algorithm = 2;
    s->display_or_workarea_change_move = is_chk(g_s_chk_disp_chg);
    s->zone_set_change_move = is_chk(g_s_chk_zone_chg);
    s->app_last_zone_move = is_chk(g_s_chk_last_zone);
    s->restore_size = is_chk(g_s_chk_restore);
    s->quick_layout_switch = is_chk(g_s_chk_quick);
    s->flash_zones_on_quick_switch = is_chk(g_s_chk_flash);
    s->show_on_all_monitors = is_chk(g_s_chk_show_all);
    s->span_zones_across_monitors = is_chk(g_s_chk_span);
    s->make_dragged_window_transparent = is_chk(g_s_chk_transp);
    s->allow_popup_window_snap = is_chk(g_s_chk_popup);
    s->allow_child_window_snap = is_chk(g_s_chk_child);
    s->disable_round_corners_on_snap = is_chk(g_s_chk_noround);
    s->show_zone_number = is_chk(g_s_chk_shownum);
    s->layout_name_label_enabled = is_chk(g_s_chk_label);
    s->window_switching = is_chk(g_s_chk_winsw);
    s->monitor_rotation = is_chk(g_s_chk_rotate);
    int thm = (int)SendMessageW(g_s_cmb_theme, CB_GETCURSEL, 0, 0);
    if (thm == 1) { s->system_theme = 0; s->dark_theme = 0; }
    else if (thm == 2) { s->system_theme = 0; s->dark_theme = 1; }
    else { s->system_theme = 1; }
    int lng = (int)SendMessageW(g_s_cmb_lang, CB_GETCURSEL, 0, 0);
    s->language = (lng >= 0 && lng <= 2) ? lng : FZ_LANG_AUTO;
    s->zone_highlight_color = g_tmp_hi;
    s->zone_border_color = g_tmp_bd;
    s->zone_color = g_tmp_fill;
    s->zone_number_color = g_tmp_num;

    WCHAR buf[2048];
    GetWindowTextW(g_s_ed_opacity, buf, 32);
    int op = _wtoi(buf);
    if (op < 0) op = 0; if (op > 100) op = 100;
    s->highlight_opacity = op;

    GetWindowTextW(g_s_ed_label_dur, buf, 32);
    int dur = _wtoi(buf);
    if (dur < 200) dur = 200; if (dur > 10000) dur = 10000;
    s->layout_name_label_duration = dur;

    GetWindowTextW(g_s_ed_excluded, buf, 2048);
    fz_wide_to_utf8(buf, s->excluded_apps, sizeof(s->excluded_apps));

    fz_set_autostart(is_chk(g_s_chk_autostart));
    fz_refresh_theme();
    fz_refresh_language();
    fz_save_config();
    fz_unregister_all_hotkeys();
    fz_register_all_hotkeys();
    fz_editor_refresh();
}

static LRESULT CALLBACK settings_wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_COMMAND) {
        int id = LOWORD(wp);
        if (id == IDOK) {
            apply_from_ui();
            DestroyWindow(hwnd);
            return 0;
        } else if (id == IDCANCEL) {
            DestroyWindow(hwnd);
            return 0;
        } else if (id == 6001) {
            pick_color(hwnd, &g_tmp_hi); return 0;
        } else if (id == 6002) {
            pick_color(hwnd, &g_tmp_bd); return 0;
        } else if (id == 6003) {
            pick_color(hwnd, &g_tmp_fill); return 0;
        } else if (id == 6004) {
            pick_color(hwnd, &g_tmp_num); return 0;
        } else if (id == 6005) {
            if (fz_import_powertoys_config(hwnd)) {
                DestroyWindow(hwnd);
                fz_settings_open();
            }
            return 0;
        } else if (id == 6006) {
            WCHAR wdir[MAX_PATH]; fz_utf8_to_wide(g_fz.config_dir, wdir, MAX_PATH);
            ShellExecuteW(NULL, L"open", wdir, NULL, NULL, SW_SHOW);
            return 0;
        }
    } else if (msg == WM_CLOSE) {
        DestroyWindow(hwnd);
        return 0;
    } else if (msg == WM_DESTROY) {
        g_fz.hwnd_settings = NULL;
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static HWND add_chk(HWND p, HFONT f, const WCHAR* text, int x, int y, int w, int checked) {
    HWND h = CreateWindowW(L"BUTTON", text, WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, x, y, w, 24, p, NULL, g_fz.hinst, NULL);
    SendMessageW(h, WM_SETFONT, (WPARAM)f, TRUE);
    SendMessageW(h, BM_SETCHECK, checked ? BST_CHECKED : BST_UNCHECKED, 0);
    return h;
}

static HWND add_lbl(HWND p, HFONT f, const WCHAR* text, int x, int y, int w) {
    HWND h = CreateWindowW(L"STATIC", text, WS_CHILD | WS_VISIBLE, x, y, w, 22, p, NULL, g_fz.hinst, NULL);
    SendMessageW(h, WM_SETFONT, (WPARAM)f, TRUE);
    return h;
}

void fz_settings_open(void) {
    if (g_fz.hwnd_settings && IsWindow(g_fz.hwnd_settings)) {
        SetForegroundWindow(g_fz.hwnd_settings);
        return;
    }
    WNDCLASSEXW wc = {0};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = settings_wndproc;
    wc.hInstance = g_fz.hinst;
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = L"BloodFancyZones_Settings";
    wc.hIcon = LoadIconW(g_fz.hinst, MAKEINTRESOURCEW(1));
    RegisterClassExW(&wc);

    int W = 760, H = 680;
    int sx = (GetSystemMetrics(SM_CXSCREEN) - W) / 2;
    int sy = (GetSystemMetrics(SM_CYSCREEN) - H) / 2;
    HWND hw = CreateWindowExW(0, L"BloodFancyZones_Settings", fz_tr(S_SET_TITLE),
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_VISIBLE,
        sx, sy, W, H, g_fz.hwnd_editor, NULL, g_fz.hinst, NULL);
    g_fz.hwnd_settings = hw;

    HFONT hf = CreateFontW(-13, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Microsoft YaHei UI");
    HFONT hfb = CreateFontW(-14, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Microsoft YaHei UI");
    FzSettings* s = &g_fz.settings;
    g_tmp_hi = s->zone_highlight_color;
    g_tmp_bd = s->zone_border_color;
    g_tmp_fill = s->zone_color;
    g_tmp_num = s->zone_number_color;

    // 左列：激活、窗口行为
    add_lbl(hw, hfb, fz_tr(S_SET_GRP_ACTIVATION), 24, 18, 260);
    g_s_chk_shift = add_chk(hw, hf, fz_tr(S_SET_SHIFT_DRAG), 24, 46, 336, s->shift_drag);
    g_s_chk_rbtn = add_chk(hw, hf, fz_tr(S_SET_MOUSE_SWITCH), 24, 74, 336, s->mouse_switch);
    g_s_chk_mid = add_chk(hw, hf, fz_tr(S_SET_MIDDLE_SPAN), 24, 102, 336, s->mouse_middle_span);
    g_s_chk_wheel = add_chk(hw, hf, fz_tr(S_SET_WHEEL_SWITCH), 24, 130, 336, s->mouse_wheel_layout_switch);

    add_lbl(hw, hfb, fz_tr(S_SET_GRP_BEHAVIOR), 24, 168, 260);
    g_s_chk_override = add_chk(hw, hf, fz_tr(S_SET_OVERRIDE_SNAP), 24, 196, 336, s->override_snap_hotkeys);
    g_s_chk_cross_mon = add_chk(hw, hf, fz_tr(S_SET_CROSS_MON), 24, 224, 336, s->move_window_across_monitors);
    g_s_chk_pos_move = add_chk(hw, hf, fz_tr(S_SET_POS_MOVE), 24, 252, 336, s->move_windows_based_on_position);
    add_lbl(hw, hf, fz_tr(S_SET_OVERLAP_ALGO), 24, 286, 134);
    g_s_cmb_overlap = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST, 160, 282, 190, 160, hw, NULL, g_fz.hinst, NULL);
    SendMessageW(g_s_cmb_overlap, WM_SETFONT, (WPARAM)hf, TRUE);
    SendMessageW(g_s_cmb_overlap, CB_ADDSTRING, 0, (LPARAM)fz_tr(S_SET_ALGO_SMALLEST));
    SendMessageW(g_s_cmb_overlap, CB_ADDSTRING, 0, (LPARAM)fz_tr(S_SET_ALGO_LARGEST));
    SendMessageW(g_s_cmb_overlap, CB_ADDSTRING, 0, (LPARAM)fz_tr(S_SET_ALGO_POSITIONAL));
    SendMessageW(g_s_cmb_overlap, CB_ADDSTRING, 0, (LPARAM)fz_tr(S_SET_ALGO_CYCLE));
    SendMessageW(g_s_cmb_overlap, CB_SETCURSEL, s->overlapping_zones_algorithm, 0);

    g_s_chk_disp_chg = add_chk(hw, hf, fz_tr(S_SET_DISP_CHG), 24, 318, 336, s->display_or_workarea_change_move);
    g_s_chk_zone_chg = add_chk(hw, hf, fz_tr(S_SET_ZONE_CHG), 24, 346, 336, s->zone_set_change_move);
    g_s_chk_last_zone = add_chk(hw, hf, fz_tr(S_SET_LAST_ZONE), 24, 374, 336, s->app_last_zone_move);
    g_s_chk_restore = add_chk(hw, hf, fz_tr(S_SET_RESTORE_SIZE), 24, 402, 336, s->restore_size);
    g_s_chk_transp = add_chk(hw, hf, fz_tr(S_SET_TRANSPARENT), 24, 430, 336, s->make_dragged_window_transparent);
    g_s_chk_popup = add_chk(hw, hf, fz_tr(S_SET_ALLOW_POPUP), 24, 458, 162, s->allow_popup_window_snap);
    g_s_chk_child = add_chk(hw, hf, fz_tr(S_SET_ALLOW_CHILD), 192, 458, 162, s->allow_child_window_snap);
    g_s_chk_noround = add_chk(hw, hf, fz_tr(S_SET_DISABLE_ROUND), 24, 486, 336, s->disable_round_corners_on_snap);

    // 右列：快速切换、外观、语言、排除应用
    add_lbl(hw, hfb, fz_tr(S_SET_GRP_QUICK), 390, 18, 300);
    g_s_chk_quick = add_chk(hw, hf, fz_tr(S_SET_QUICK_SWITCH), 390, 46, 340, s->quick_layout_switch);
    g_s_chk_flash = add_chk(hw, hf, fz_tr(S_SET_FLASH_ZONES), 390, 74, 340, s->flash_zones_on_quick_switch);
    g_s_chk_label = add_chk(hw, hf, fz_tr(S_SET_LAYOUT_LABEL), 390, 102, 340, s->layout_name_label_enabled);
    add_lbl(hw, hf, fz_tr(S_SET_LABEL_DURATION), 390, 134, 174);
    WCHAR buf[32];
    _snwprintf_s(buf, 32, _TRUNCATE, L"%d", s->layout_name_label_duration);
    g_s_ed_label_dur = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", buf, WS_CHILD | WS_VISIBLE | ES_NUMBER, 568, 131, 80, 24, hw, NULL, g_fz.hinst, NULL);
    SendMessageW(g_s_ed_label_dur, WM_SETFONT, (WPARAM)hf, TRUE);

    g_s_chk_winsw = add_chk(hw, hf, fz_tr(S_SET_WIN_SWITCH), 390, 164, 340, s->window_switching);
    g_s_chk_rotate = add_chk(hw, hf, fz_tr(S_SET_ROTATE), 390, 192, 340, s->monitor_rotation);

    add_lbl(hw, hfb, fz_tr(S_SET_GRP_APPEARANCE), 390, 224, 280);
    add_lbl(hw, hf, fz_tr(S_SET_LANGUAGE), 390, 254, 72);
    g_s_cmb_lang = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST, 464, 250, 102, 120, hw, NULL, g_fz.hinst, NULL);
    SendMessageW(g_s_cmb_lang, WM_SETFONT, (WPARAM)hf, TRUE);
    SendMessageW(g_s_cmb_lang, CB_ADDSTRING, 0, (LPARAM)fz_tr(S_SET_LANG_AUTO));
    SendMessageW(g_s_cmb_lang, CB_ADDSTRING, 0, (LPARAM)fz_tr(S_SET_LANG_ZH));
    SendMessageW(g_s_cmb_lang, CB_ADDSTRING, 0, (LPARAM)fz_tr(S_SET_LANG_EN));
    SendMessageW(g_s_cmb_lang, CB_SETCURSEL, (s->language >= 0 && s->language <= 2) ? s->language : 0, 0);

    add_lbl(hw, hf, fz_tr(S_SET_THEME), 576, 254, 48);
    g_s_cmb_theme = CreateWindowW(L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST, 624, 250, 106, 120, hw, NULL, g_fz.hinst, NULL);
    SendMessageW(g_s_cmb_theme, WM_SETFONT, (WPARAM)hf, TRUE);
    SendMessageW(g_s_cmb_theme, CB_ADDSTRING, 0, (LPARAM)fz_tr(S_SET_THEME_AUTO));
    SendMessageW(g_s_cmb_theme, CB_ADDSTRING, 0, (LPARAM)fz_tr(S_SET_THEME_LIGHT));
    SendMessageW(g_s_cmb_theme, CB_ADDSTRING, 0, (LPARAM)fz_tr(S_SET_THEME_DARK));
    SendMessageW(g_s_cmb_theme, CB_SETCURSEL, s->system_theme ? 0 : (s->dark_theme ? 2 : 1), 0);

    g_s_chk_shownum = add_chk(hw, hf, fz_tr(S_SET_SHOW_NUM), 390, 284, 340, s->show_zone_number);
    g_s_chk_show_all = add_chk(hw, hf, fz_tr(S_SET_SHOW_ALL), 390, 312, 340, s->show_on_all_monitors);
    g_s_chk_span = add_chk(hw, hf, fz_tr(S_SET_SPAN_MON), 390, 340, 340, s->span_zones_across_monitors);

    add_lbl(hw, hf, fz_tr(S_SET_OPACITY), 390, 374, 174);
    _snwprintf_s(buf, 32, _TRUNCATE, L"%d", s->highlight_opacity);
    g_s_ed_opacity = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", buf, WS_CHILD | WS_VISIBLE | ES_NUMBER, 568, 371, 60, 24, hw, NULL, g_fz.hinst, NULL);
    SendMessageW(g_s_ed_opacity, WM_SETFONT, (WPARAM)hf, TRUE);

    HWND b1 = CreateWindowW(L"BUTTON", fz_tr(S_SET_COLOR_HI), WS_CHILD | WS_VISIBLE, 390, 408, 76, 28, hw, (HMENU)6001, g_fz.hinst, NULL);
    HWND b2 = CreateWindowW(L"BUTTON", fz_tr(S_SET_COLOR_BD), WS_CHILD | WS_VISIBLE, 474, 408, 76, 28, hw, (HMENU)6002, g_fz.hinst, NULL);
    HWND b3 = CreateWindowW(L"BUTTON", fz_tr(S_SET_COLOR_FILL), WS_CHILD | WS_VISIBLE, 558, 408, 76, 28, hw, (HMENU)6003, g_fz.hinst, NULL);
    HWND b4 = CreateWindowW(L"BUTTON", fz_tr(S_SET_COLOR_NUM), WS_CHILD | WS_VISIBLE, 642, 408, 76, 28, hw, (HMENU)6004, g_fz.hinst, NULL);
    SendMessageW(b1, WM_SETFONT, (WPARAM)hf, TRUE);
    SendMessageW(b2, WM_SETFONT, (WPARAM)hf, TRUE);
    SendMessageW(b3, WM_SETFONT, (WPARAM)hf, TRUE);
    SendMessageW(b4, WM_SETFONT, (WPARAM)hf, TRUE);

    add_lbl(hw, hfb, fz_tr(S_SET_GRP_EXCLUDED), 390, 450, 330);
    WCHAR wex[2048]; fz_utf8_to_wide(s->excluded_apps, wex, 2048);
    g_s_ed_excluded = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", wex,
        WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL | ES_WANTRETURN,
        390, 476, 330, 88, hw, NULL, g_fz.hinst, NULL);
    SendMessageW(g_s_ed_excluded, WM_SETFONT, (WPARAM)hf, TRUE);

    // 底部：系统集成与确定/取消
    g_s_chk_autostart = add_chk(hw, hf, fz_tr(S_SET_AUTOSTART), 24, 534, 310, fz_get_autostart());
    HWND b_imp = CreateWindowW(L"BUTTON", fz_tr(S_SET_IMPORT_PT), WS_CHILD | WS_VISIBLE, 24, 586, 174, 34, hw, (HMENU)6005, g_fz.hinst, NULL);
    HWND b_dir = CreateWindowW(L"BUTTON", fz_tr(S_SET_OPEN_DIR), WS_CHILD | WS_VISIBLE, 210, 586, 134, 34, hw, (HMENU)6006, g_fz.hinst, NULL);
    HWND b_ok = CreateWindowW(L"BUTTON", fz_tr(S_BTN_SAVE_APPLY), WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON, 514, 586, 120, 34, hw, (HMENU)IDOK, g_fz.hinst, NULL);
    HWND b_cc = CreateWindowW(L"BUTTON", fz_tr(S_BTN_CANCEL), WS_CHILD | WS_VISIBLE, 646, 586, 74, 34, hw, (HMENU)IDCANCEL, g_fz.hinst, NULL);
    SendMessageW(b_imp, WM_SETFONT, (WPARAM)hf, TRUE);
    SendMessageW(b_dir, WM_SETFONT, (WPARAM)hf, TRUE);
    SendMessageW(b_ok, WM_SETFONT, (WPARAM)hf, TRUE);
    SendMessageW(b_cc, WM_SETFONT, (WPARAM)hf, TRUE);
}
