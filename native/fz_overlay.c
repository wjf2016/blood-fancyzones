#include "fz_native.h"
#include "fz_gdiplus.h"
#include <stdio.h>

static int32_t g_label_mon_idx = 0;
static WCHAR g_label_text[128] = {0};

static int is_zone_selected(int idx) {
    for (int i = 0; i < g_fz.selected_zone_count; i++) {
        if (g_fz.selected_zones[i] == idx) return 1;
    }
    return 0;
}

static void render_overlay_window(HWND hwnd, int mon_idx) {
    if (mon_idx < 0 || mon_idx >= g_fz.monitor_count) return;
    FzMonitor* m = &g_fz.monitors[mon_idx];
    int W = m->mon.right - m->mon.left;
    int H = m->mon.bottom - m->mon.top;
    if (W <= 0 || H <= 0) return;

    // 决定此显示器要绘制的区域集合
    FzRect zones[FZ_MAX_ZONES];
    int zc = 0;
    int active_here = 0;
    if (g_fz.settings.span_zones_across_monitors && g_fz.span_zone_count > 0) {
        zc = g_fz.span_zone_count;
        memcpy(zones, g_fz.span_zones, (size_t)zc * sizeof(FzRect));
        active_here = 1;
    } else if (mon_idx == g_fz.active_mon_idx) {
        zc = g_fz.active_zone_count;
        memcpy(zones, g_fz.active_zones, (size_t)zc * sizeof(FzRect));
        active_here = 1;
    } else if (g_fz.settings.show_on_all_monitors) {
        FzAppliedEntry app;
        fz_get_monitor_applied(m, &app);
        int32_t sens = 20;
        zc = fz_compute_zones_for_applied(&app, m->work, zones, FZ_MAX_ZONES, &sens);
    }

    HDC hdc_screen = GetDC(NULL);
    HDC hdc_mem = CreateCompatibleDC(hdc_screen);
    BITMAPINFO bmi;
    memset(&bmi, 0, sizeof(bmi));
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = W;
    bmi.bmiHeader.biHeight = -H; // top-down
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    void* bits = NULL;
    HBITMAP hbm = CreateDIBSection(hdc_mem, &bmi, DIB_RGB_COLORS, &bits, NULL, 0);
    HBITMAP old_bm = (HBITMAP)SelectObject(hdc_mem, hbm);

    if (bits) memset(bits, 0, (size_t)W * (size_t)H * 4);

    GpGraphics* g = NULL;
    if (GdipCreateFromHDC(hdc_mem, &g) == 0 && g) {
        GdipSetSmoothingMode(g, GpSmoothingAntiAlias);
        GdipSetTextRenderingHint(g, GpTextHintAntiAliasGridFit);

        int op = g_fz.settings.highlight_opacity;
        if (op < 0) op = 0;
        if (op > 100) op = 100;
        uint8_t sel_alpha = (uint8_t)((op * 255) / 100);
        uint8_t idle_alpha = (uint8_t)((op * 145) / 100);
        if (idle_alpha < 35) idle_alpha = 35;

        uint32_t hi_rgb = g_fz.settings.zone_highlight_color;
        uint32_t fill_rgb = g_fz.settings.zone_color;
        uint32_t border_rgb = g_fz.settings.zone_border_color;
        uint32_t num_rgb = g_fz.settings.zone_number_color;

        float scale = (float)m->dpi / 96.0f;
        if (scale < 1.0f) scale = 1.0f;
        float radius = 6.0f * scale;
        float bw = 2.0f * scale;

        for (int i = 0; i < zc; i++) {
            float x = (float)(zones[i].left - m->mon.left);
            float y = (float)(zones[i].top - m->mon.top);
            float zw = (float)(zones[i].right - zones[i].left);
            float zh = (float)(zones[i].bottom - zones[i].top);
            if (x + zw < 0 || y + zh < 0 || x > W || y > H) continue;
            if (zw < 2 || zh < 2) continue;

            int sel = active_here && is_zone_selected(i);
            ARGB fcol = sel ? fz_rgb_a(hi_rgb, sel_alpha) : fz_rgb_a(fill_rgb, idle_alpha);
            ARGB bcol = sel ? fz_rgb_a(hi_rgb, 240) : fz_rgb_a(border_rgb, 210);
            fz_fill_round_rect(g, x + 1.0f, y + 1.0f, zw - 2.0f, zh - 2.0f, radius, fcol);
            fz_stroke_round_rect(g, x + 1.0f, y + 1.0f, zw - 2.0f, zh - 2.0f, radius, bcol, sel ? bw * 1.4f : bw);

            if (g_fz.settings.show_zone_number) {
                WCHAR num[16];
                _snwprintf_s(num, 16, _TRUNCATE, L"%d", i + 1);
                float fs = (zw < zh ? zw : zh) * 0.28f;
                if (fs > 72.0f * scale) fs = 72.0f * scale;
                if (fs < 18.0f * scale) fs = 18.0f * scale;
                ARGB ncol = sel ? fz_argb(245, 255, 255, 255) : fz_rgb_a(num_rgb, 210);
                fz_draw_text_w(g, num, x, y, zw, zh, fs, 1, ncol, GpAlignCenter, GpAlignCenter, 1);
            }
        }
        GdipDeleteGraphics(g);
    }

    POINT pt_src = { 0, 0 };
    POINT pt_dst = { m->mon.left, m->mon.top };
    SIZE sz = { W, H };
    BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
    UpdateLayeredWindow(hwnd, hdc_screen, &pt_dst, &sz, hdc_mem, &pt_src, 0, &bf, ULW_ALPHA);

    SelectObject(hdc_mem, old_bm);
    DeleteObject(hbm);
    DeleteDC(hdc_mem);
    ReleaseDC(NULL, hdc_screen);
}

static LRESULT CALLBACK overlay_wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_ERASEBKGND) return 1;
    if (msg == WM_NCHITTEST) return HTTRANSPARENT;
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static LRESULT CALLBACK label_wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_TIMER && wp == 1) {
        KillTimer(hwnd, 1);
        fz_label_hide();
        return 0;
    }
    if (msg == WM_ERASEBKGND) return 1;
    if (msg == WM_NCHITTEST) return HTTRANSPARENT;
    return DefWindowProcW(hwnd, msg, wp, lp);
}

void fz_overlay_init(void) {
    WNDCLASSEXW wc = {0};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = overlay_wndproc;
    wc.hInstance = g_fz.hinst;
    wc.lpszClassName = L"BloodFancyZones_Overlay";
    RegisterClassExW(&wc);

    WNDCLASSEXW lwc = {0};
    lwc.cbSize = sizeof(lwc);
    lwc.lpfnWndProc = label_wndproc;
    lwc.hInstance = g_fz.hinst;
    lwc.lpszClassName = L"BloodFancyZones_Label";
    RegisterClassExW(&lwc);

    g_fz.hwnd_label = CreateWindowExW(
        WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE,
        L"BloodFancyZones_Label", L"", WS_POPUP,
        0, 0, 100, 50, NULL, NULL, g_fz.hinst, NULL);

    g_fz.hwnd_mon_highlight = CreateWindowExW(
        WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE,
        L"BloodFancyZones_Overlay", L"", WS_POPUP,
        0, 0, 100, 100, NULL, NULL, g_fz.hinst, NULL);

    g_fz.hwnd_editor_preview = CreateWindowExW(
        WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE,
        L"BloodFancyZones_Overlay", L"", WS_POPUP,
        0, 0, 100, 100, NULL, NULL, g_fz.hinst, NULL);
}

void fz_overlay_destroy(void) {
    for (int i = 0; i < FZ_MAX_MONITORS; i++) {
        if (g_fz.hwnd_overlays[i]) {
            DestroyWindow(g_fz.hwnd_overlays[i]);
            g_fz.hwnd_overlays[i] = NULL;
        }
    }
    if (g_fz.hwnd_label) {
        DestroyWindow(g_fz.hwnd_label);
        g_fz.hwnd_label = NULL;
    }
    if (g_fz.hwnd_mon_highlight) {
        DestroyWindow(g_fz.hwnd_mon_highlight);
        g_fz.hwnd_mon_highlight = NULL;
    }
    if (g_fz.hwnd_editor_preview) {
        DestroyWindow(g_fz.hwnd_editor_preview);
        g_fz.hwnd_editor_preview = NULL;
    }
}

static HWND ensure_overlay_hwnd(int mon_idx) {
    if (mon_idx < 0 || mon_idx >= FZ_MAX_MONITORS) return NULL;
    if (!g_fz.hwnd_overlays[mon_idx]) {
        g_fz.hwnd_overlays[mon_idx] = CreateWindowExW(
            WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE,
            L"BloodFancyZones_Overlay", L"", WS_POPUP,
            0, 0, 10, 10, NULL, NULL, g_fz.hinst, NULL);
    }
    return g_fz.hwnd_overlays[mon_idx];
}

void fz_overlay_show_active(int mon_idx, int show_all) {
    g_fz.zones_visible = 1;
    for (int i = 0; i < g_fz.monitor_count; i++) {
        int show_this = (i == mon_idx) || show_all || g_fz.settings.show_on_all_monitors || g_fz.settings.span_zones_across_monitors;
        if (show_this) {
            HWND hw = ensure_overlay_hwnd(i);
            if (hw) {
                render_overlay_window(hw, i);
                SetWindowPos(hw, HWND_TOPMOST, 0, 0, 0, 0,
                    SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
            }
        } else if (g_fz.hwnd_overlays[i]) {
            ShowWindow(g_fz.hwnd_overlays[i], SW_HIDE);
        }
    }
}

void fz_overlay_update_selection(void) {
    if (!g_fz.zones_visible) return;
    if (g_fz.settings.span_zones_across_monitors) {
        for (int i = 0; i < g_fz.monitor_count; i++) {
            if (g_fz.hwnd_overlays[i] && IsWindowVisible(g_fz.hwnd_overlays[i])) {
                render_overlay_window(g_fz.hwnd_overlays[i], i);
            }
        }
    } else if (g_fz.active_mon_idx >= 0 && g_fz.active_mon_idx < g_fz.monitor_count) {
        HWND hw = ensure_overlay_hwnd(g_fz.active_mon_idx);
        if (hw) {
            render_overlay_window(hw, g_fz.active_mon_idx);
            if (!IsWindowVisible(hw)) {
                SetWindowPos(hw, HWND_TOPMOST, 0, 0, 0, 0,
                    SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
            }
        }
    }
}

void fz_overlay_hide(void) {
    g_fz.zones_visible = 0;
    g_fz.selected_zone_count = 0;
    for (int i = 0; i < FZ_MAX_MONITORS; i++) {
        if (g_fz.hwnd_overlays[i]) ShowWindow(g_fz.hwnd_overlays[i], SW_HIDE);
    }
}

void fz_overlay_flash_monitor(int mon_idx, int duration_ms) {
    if (mon_idx < 0 || mon_idx >= g_fz.monitor_count) return;
    g_fz.active_mon_idx = mon_idx;
    FzAppliedEntry app;
    fz_get_monitor_applied(&g_fz.monitors[mon_idx], &app);
    g_fz.active_zone_count = fz_compute_zones_for_applied(&app, g_fz.monitors[mon_idx].work, g_fz.active_zones, FZ_MAX_ZONES, &g_fz.active_sensitivity);
    g_fz.selected_zone_count = 0;
    fz_overlay_show_active(mon_idx, 0);
    g_fz.flash_timer_active = 1;
    SetTimer(g_fz.hwnd_host, 9001, (UINT)(duration_ms > 100 ? duration_ms : 600), NULL);
}

void fz_label_show(int mon_idx, const WCHAR* text) {
    if (!g_fz.settings.layout_name_label_enabled || !text || !text[0] || !g_fz.hwnd_label) return;
    if (mon_idx < 0 || mon_idx >= g_fz.monitor_count) mon_idx = 0;
    g_label_mon_idx = mon_idx;
    wcsncpy_s(g_label_text, 128, text, _TRUNCATE);

    FzMonitor* m = &g_fz.monitors[mon_idx];
    float scale = (float)m->dpi / 96.0f;
    if (scale < 1.0f) scale = 1.0f;
    float fs = (float)g_fz.settings.layout_name_label_font_size * scale;
    float pad = (float)g_fz.settings.layout_name_label_padding * scale;

    // 测量文本尺寸
    HDC hdc_screen = GetDC(NULL);
    HDC hdc_mem = CreateCompatibleDC(hdc_screen);
    GpGraphics* mg = NULL;
    float tw = 240.0f * scale, th = fs * 1.4f;
    if (GdipCreateFromHDC(hdc_mem, &mg) == 0 && mg) {
        GpFontFamily* fam = NULL;
        if (GdipCreateFontFamilyFromName(L"Microsoft YaHei UI", NULL, &fam) != 0) {
            GdipCreateFontFamilyFromName(L"Segoe UI", NULL, &fam);
        }
        if (fam) {
            GpFont* font = NULL;
            if (GdipCreateFont(fam, fs, GpFontStyleBold, GpUnitPixel, &font) == 0 && font) {
                GpStringFormat* fmt = NULL;
                GdipCreateStringFormat(0, 0, &fmt);
                if (fmt) GdipSetStringFormatFlags(fmt, GpStringFormatFlagsNoWrap);
                GpRectF layout = { 0, 0, (float)(m->work.right - m->work.left) * 0.8f, fs * 3.0f };
                GpRectF box = { 0, 0, 0, 0 };
                int fitted = 0, lines = 0;
                if (GdipMeasureString(mg, g_label_text, -1, font, &layout, fmt, &box, &fitted, &lines) == 0) {
                    tw = box.Width + 16.0f * scale;
                    th = box.Height + 6.0f * scale;
                }
                if (fmt) GdipDeleteStringFormat(fmt);
                GdipDeleteFont(font);
            }
            GdipDeleteFontFamily(fam);
        }
        GdipDeleteGraphics(mg);
    }

    int W = (int)(tw + pad * 2.0f + 10.0f);
    int H = (int)(th + pad * 2.0f + 6.0f);
    if (W < 120) W = 120;
    if (H < 48) H = 48;

    BITMAPINFO bmi;
    memset(&bmi, 0, sizeof(bmi));
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = W;
    bmi.bmiHeader.biHeight = -H;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    void* bits = NULL;
    HBITMAP hbm = CreateDIBSection(hdc_mem, &bmi, DIB_RGB_COLORS, &bits, NULL, 0);
    HBITMAP old_bm = (HBITMAP)SelectObject(hdc_mem, hbm);
    if (bits) memset(bits, 0, (size_t)W * (size_t)H * 4);

    GpGraphics* g = NULL;
    if (GdipCreateFromHDC(hdc_mem, &g) == 0 && g) {
        GdipSetSmoothingMode(g, GpSmoothingAntiAlias);
        GdipSetTextRenderingHint(g, GpTextHintAntiAliasGridFit);
        fz_fill_round_rect(g, 2.0f, 2.0f, (float)W - 4.0f, (float)H - 4.0f, 10.0f * scale,
            fz_rgb_a(g_fz.settings.layout_name_label_bg_color, 230));
        fz_stroke_round_rect(g, 2.0f, 2.0f, (float)W - 4.0f, (float)H - 4.0f, 10.0f * scale,
            fz_argb(60, 255, 255, 255), 1.0f);
        fz_draw_text_w(g, g_label_text, 0.0f, 0.0f, (float)W, (float)H, fs, 1,
            fz_rgb_a(g_fz.settings.layout_name_label_text_color, 255), GpAlignCenter, GpAlignCenter, 1);
        GdipDeleteGraphics(g);
    }

    int mw = m->work.right - m->work.left;
    int mh = m->work.bottom - m->work.top;
    int px = m->work.left + (mw - W) / 2;
    int py;
    if (g_fz.settings.layout_name_label_placement == 0) py = m->work.top + (int)(36 * scale);
    else if (g_fz.settings.layout_name_label_placement == 2) py = m->work.bottom - H - (int)(36 * scale);
    else py = m->work.top + (mh - H) / 2;

    POINT pt_src = { 0, 0 };
    POINT pt_dst = { px, py };
    SIZE sz = { W, H };
    BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
    UpdateLayeredWindow(g_fz.hwnd_label, hdc_screen, &pt_dst, &sz, hdc_mem, &pt_src, 0, &bf, ULW_ALPHA);
    SetWindowPos(g_fz.hwnd_label, HWND_TOPMOST, px, py, W, H, SWP_NOACTIVATE | SWP_SHOWWINDOW);

    KillTimer(g_fz.hwnd_label, 1);
    SetTimer(g_fz.hwnd_label, 1, (UINT)g_fz.settings.layout_name_label_duration, NULL);

    SelectObject(hdc_mem, old_bm);
    DeleteObject(hbm);
    DeleteDC(hdc_mem);
    ReleaseDC(NULL, hdc_screen);
}

void fz_label_hide(void) {
    if (g_fz.hwnd_label) ShowWindow(g_fz.hwnd_label, SW_HIDE);
}

// 在当前正在编辑的物理显示器屏幕四周绘制醒目的黄色高亮边框（鼠标穿透置顶）
void fz_overlay_show_monitor_highlight(int mon_idx) {
    if (!g_fz.hwnd_mon_highlight || mon_idx < 0 || mon_idx >= g_fz.monitor_count) return;
    FzMonitor* m = &g_fz.monitors[mon_idx];
    int W = m->mon.right - m->mon.left;
    int H = m->mon.bottom - m->mon.top;
    if (W <= 0 || H <= 0) return;

    float scale = (float)m->dpi / 96.0f;
    if (scale < 1.0f) scale = 1.0f;
    // 黄色高亮边框宽度减半（原 6px -> 3px，光晕 12px -> 6px）
    float bw = 3.0f * scale;
    float glow = 6.0f * scale;

    HDC hdc_screen = GetDC(NULL);
    HDC hdc_mem = CreateCompatibleDC(hdc_screen);
    BITMAPINFO bmi;
    memset(&bmi, 0, sizeof(bmi));
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = W;
    bmi.bmiHeader.biHeight = -H;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    void* bits = NULL;
    HBITMAP hbm = CreateDIBSection(hdc_mem, &bmi, DIB_RGB_COLORS, &bits, NULL, 0);
    HBITMAP old_bm = (HBITMAP)SelectObject(hdc_mem, hbm);
    if (bits) memset(bits, 0, (size_t)W * (size_t)H * 4);

    GpGraphics* g = NULL;
    if (GdipCreateFromHDC(hdc_mem, &g) == 0 && g) {
        GdipSetSmoothingMode(g, GpSmoothingAntiAlias);
        // 内层柔和黄光晕
        GpPen* pen_glow = NULL;
        if (GdipCreatePen1(fz_argb(90, 255, 214, 0), glow, GpUnitPixel, &pen_glow) == 0 && pen_glow) {
            GdipDrawRectangle(g, pen_glow, glow * 0.5f, glow * 0.5f, (float)W - glow, (float)H - glow);
            GdipDeletePen(pen_glow);
        }
        // 外层醒目亮黄实线边框
        GpPen* pen_main = NULL;
        if (GdipCreatePen1(fz_argb(248, 255, 196, 0), bw, GpUnitPixel, &pen_main) == 0 && pen_main) {
            GdipDrawRectangle(g, pen_main, bw * 0.5f, bw * 0.5f, (float)W - bw, (float)H - bw);
            GdipDeletePen(pen_main);
        }
        // 内缘细高光边线
        GpPen* pen_in = NULL;
        if (GdipCreatePen1(fz_argb(190, 255, 244, 150), 1.0f * scale, GpUnitPixel, &pen_in) == 0 && pen_in) {
            float off = bw;
            GdipDrawRectangle(g, pen_in, off, off, (float)W - off * 2.0f, (float)H - off * 2.0f);
            GdipDeletePen(pen_in);
        }
        GdipDeleteGraphics(g);
    }

    POINT pt_src = { 0, 0 };
    POINT pt_dst = { m->mon.left, m->mon.top };
    SIZE sz = { W, H };
    BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
    UpdateLayeredWindow(g_fz.hwnd_mon_highlight, hdc_screen, &pt_dst, &sz, hdc_mem, &pt_src, 0, &bf, ULW_ALPHA);
    SetWindowPos(g_fz.hwnd_mon_highlight, HWND_TOPMOST, m->mon.left, m->mon.top, W, H,
        SWP_NOACTIVATE | SWP_SHOWWINDOW);

    SelectObject(hdc_mem, old_bm);
    DeleteObject(hbm);
    DeleteDC(hdc_mem);
    ReleaseDC(NULL, hdc_screen);
}

void fz_overlay_hide_monitor_highlight(void) {
    if (g_fz.hwnd_mon_highlight) {
        ShowWindow(g_fz.hwnd_mon_highlight, SW_HIDE);
    }
}

// 在编辑器窗口下方、目标显示器屏幕上显示当前选中模板的半透明分割预览（对齐 PowerToys FancyZones 效果图）
void fz_overlay_show_editor_preview(int mon_idx) {
    if (!g_fz.hwnd_editor_preview || mon_idx < 0 || mon_idx >= g_fz.monitor_count) return;
    FzMonitor* m = &g_fz.monitors[mon_idx];
    FzAppliedEntry app;
    fz_get_monitor_applied(m, &app);
    FzRect zones[FZ_MAX_ZONES];
    int32_t sens = 20;
    int zc = fz_compute_zones_for_applied(&app, m->work, zones, FZ_MAX_ZONES, &sens);
    if (zc <= 0) {
        ShowWindow(g_fz.hwnd_editor_preview, SW_HIDE);
        return;
    }

    int W = m->mon.right - m->mon.left;
    int H = m->mon.bottom - m->mon.top;
    if (W <= 0 || H <= 0) return;

    HDC hdc_screen = GetDC(NULL);
    HDC hdc_mem = CreateCompatibleDC(hdc_screen);
    BITMAPINFO bmi;
    memset(&bmi, 0, sizeof(bmi));
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = W;
    bmi.bmiHeader.biHeight = -H;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    void* bits = NULL;
    HBITMAP hbm = CreateDIBSection(hdc_mem, &bmi, DIB_RGB_COLORS, &bits, NULL, 0);
    HBITMAP old_bm = (HBITMAP)SelectObject(hdc_mem, hbm);
    if (bits) memset(bits, 0, (size_t)W * (size_t)H * 4);

    GpGraphics* g = NULL;
    if (GdipCreateFromHDC(hdc_mem, &g) == 0 && g) {
        GdipSetSmoothingMode(g, GpSmoothingAntiAlias);
        float scale = (float)m->dpi / 96.0f;
        if (scale < 1.0f) scale = 1.0f;
        float bw = 2.0f * scale;
        float rad = 4.0f * scale;
        int dk = g_fz.is_dark;
        ARGB fill_col = dk ? fz_argb(185, 34, 38, 46) : fz_argb(205, 245, 248, 252);
        ARGB border_col = dk ? fz_argb(235, 76, 194, 255) : fz_argb(235, 0, 120, 215);

        for (int i = 0; i < zc; i++) {
            float x = (float)(zones[i].left - m->mon.left);
            float y = (float)(zones[i].top - m->mon.top);
            float zw = (float)(zones[i].right - zones[i].left);
            float zh = (float)(zones[i].bottom - zones[i].top);
            if (zw < 4 || zh < 4) continue;
            fz_fill_round_rect(g, x + 1.0f, y + 1.0f, zw - 2.0f, zh - 2.0f, rad, fill_col);
            fz_stroke_round_rect(g, x + 1.0f, y + 1.0f, zw - 2.0f, zh - 2.0f, rad, border_col, bw);
        }
        GdipDeleteGraphics(g);
    }

    POINT pt_src = { 0, 0 };
    POINT pt_dst = { m->mon.left, m->mon.top };
    SIZE sz = { W, H };
    BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
    UpdateLayeredWindow(g_fz.hwnd_editor_preview, hdc_screen, &pt_dst, &sz, hdc_mem, &pt_src, 0, &bf, ULW_ALPHA);

    // 关键层级：预览层紧置于编辑器窗口下方，黄色高亮边框保持在最顶层
    if (g_fz.hwnd_editor && IsWindow(g_fz.hwnd_editor)) {
        SetWindowPos(g_fz.hwnd_editor, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        SetWindowPos(g_fz.hwnd_editor_preview, g_fz.hwnd_editor, m->mon.left, m->mon.top, W, H,
            SWP_NOACTIVATE | SWP_SHOWWINDOW);
    } else {
        SetWindowPos(g_fz.hwnd_editor_preview, HWND_TOPMOST, m->mon.left, m->mon.top, W, H,
            SWP_NOACTIVATE | SWP_SHOWWINDOW);
    }
    if (g_fz.hwnd_mon_highlight && IsWindow(g_fz.hwnd_mon_highlight)) {
        SetWindowPos(g_fz.hwnd_mon_highlight, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    }

    SelectObject(hdc_mem, old_bm);
    DeleteObject(hbm);
    DeleteDC(hdc_mem);
    ReleaseDC(NULL, hdc_screen);
}

void fz_overlay_hide_editor_preview(void) {
    if (g_fz.hwnd_editor_preview) {
        ShowWindow(g_fz.hwnd_editor_preview, SW_HIDE);
    }
}
