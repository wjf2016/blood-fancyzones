#include "fz_native.h"
#include "fz_i18n.h"
#include "fz_gdiplus.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

// 编辑器布局常量（按 96 DPI 基准定义，渲染时自动按显示器 DPI 缩放）
#define ED_TOP_BAR_H     118.0f
#define ED_MON_CARD_W    152.0f
#define ED_MON_CARD_H     86.0f
#define ED_MON_GAP        16.0f
#define ED_CARD_W        206.0f
#define ED_CARD_H        166.0f
#define ED_CARD_GAP       14.0f
#define ED_PAD_X          28.0f
#define ED_BOTTOM_BAR_H   68.0f

typedef struct {
    int kind;       // 0=monitor, 1=template, 2=template_edit, 3=custom, 4=custom_edit, 5=new_btn, 6=settings_btn
    int index;
    RECT rc;
} EdHitRect;

static EdHitRect g_hits[160];
static int g_hit_count = 0;
static int g_hover_kind = -1;
static int g_hover_index = -1;
static int g_scroll_y = 0;
static int g_max_scroll_y = 0;
static float g_ed_scale = 1.0f;
static int g_ctx_custom_idx = -1;

static void add_hit(int kind, int index, float x, float y, float w, float h) {
    if (g_hit_count >= 160) return;
    g_hits[g_hit_count].kind = kind;
    g_hits[g_hit_count].index = index;
    g_hits[g_hit_count].rc.left = (LONG)x;
    g_hits[g_hit_count].rc.top = (LONG)y;
    g_hits[g_hit_count].rc.right = (LONG)(x + w);
    g_hits[g_hit_count].rc.bottom = (LONG)(y + h);
    g_hit_count++;
}

// 绘制精致铅笔编辑图标（1:1 还原截图右上角铅笔按钮）
static void draw_pencil_icon(GpGraphics* g, float cx, float cy, float s, ARGB col) {
    GpPen* pen = NULL;
    if (GdipCreatePen1(col, 1.5f * s, GpUnitPixel, &pen) != 0 || !pen) return;
    // 笔身斜线对角（右上到左下）
    float x1 = cx + 5.5f * s, y1 = cy - 5.5f * s;
    float x2 = cx - 4.0f * s, y2 = cy + 4.0f * s;
    GdipDrawLine(g, pen, x1 - 1.8f * s, y1 - 1.8f * s, x2 - 1.8f * s, y2 - 1.8f * s);
    GdipDrawLine(g, pen, x1 + 1.8f * s, y1 + 1.8f * s, x2 + 1.8f * s, y2 + 1.8f * s);
    // 笔尾帽子
    GdipDrawLine(g, pen, x1 - 1.8f * s, y1 - 1.8f * s, x1 + 1.8f * s, y1 + 1.8f * s);
    // 笔尖三角
    GdipDrawLine(g, pen, x2 - 1.8f * s, y2 - 1.8f * s, cx - 6.0f * s, cy + 6.0f * s);
    GdipDrawLine(g, pen, x2 + 1.8f * s, y2 + 1.8f * s, cx - 6.0f * s, cy + 6.0f * s);
    GdipDeletePen(pen);
}

// 绘制标准实心镂空 8 齿机械齿轮设置图标（一眼可辨，非太阳射线）
static void draw_gear_icon(GpGraphics* g, float cx, float cy, float s, ARGB col) {
    const int teeth = 8;
    const int pts_per_tooth = 4;
    const int total = teeth * pts_per_tooth;
    GpPointF pts[32];
    const float r_out = 9.0f * s;
    const float r_root = 6.6f * s;
    const float r_hole = 3.2f * s;
    const float step = 6.2831853f / (float)teeth;
    for (int i = 0; i < teeth; i++) {
        float base = (float)i * step - 1.5707963f;
        float a0 = base - step * 0.24f;
        float a1 = base - step * 0.14f;
        float a2 = base + step * 0.14f;
        float a3 = base + step * 0.24f;
        pts[i * 4 + 0].X = cx + cosf(a0) * r_root;
        pts[i * 4 + 0].Y = cy + sinf(a0) * r_root;
        pts[i * 4 + 1].X = cx + cosf(a1) * r_out;
        pts[i * 4 + 1].Y = cy + sinf(a1) * r_out;
        pts[i * 4 + 2].X = cx + cosf(a2) * r_out;
        pts[i * 4 + 2].Y = cy + sinf(a2) * r_out;
        pts[i * 4 + 3].X = cx + cosf(a3) * r_root;
        pts[i * 4 + 3].Y = cy + sinf(a3) * r_root;
    }
    GpPath* p = NULL;
    if (GdipCreatePath(GpFillAlternate, &p) != 0 || !p) return;
    GdipAddPathPolygon(p, pts, total);
    GdipAddPathEllipse(p, cx - r_hole, cy - r_hole, r_hole * 2.0f, r_hole * 2.0f);
    GpSolidFill* br = NULL;
    if (GdipCreateSolidFill(col, &br) == 0 && br) {
        GdipFillPath(g, br, p);
        GdipDeleteBrush(br);
    }
    GdipDeletePath(p);
}

// 在缩略图区域内绘制模板或自定义布局预览（完全由 Blood 算出的矩形等比缩放）
static void draw_layout_preview(GpGraphics* g, float px, float py, float pw, float ph,
                                int is_custom, int idx, int is_dark) {
    ARGB bg_empty = is_dark ? fz_argb(255, 48, 48, 48) : fz_argb(255, 244, 244, 244);
    ARGB block_col = is_dark ? fz_argb(255, 108, 108, 108) : fz_argb(255, 214, 214, 214);
    ARGB focus_border = is_dark ? fz_argb(255, 38, 38, 38) : fz_argb(255, 255, 255, 255);

    FzRect ref_work = { 0, 0, 1920, 1080 };
    FzRect zones[FZ_MAX_ZONES];
    int zc = 0;
    int is_focus = 0;
    int is_blank = 0;

    if (!is_custom) {
        if (idx == FZ_KIND_BLANK) {
            is_blank = 1;
        } else if (idx == FZ_KIND_FOCUS) {
            is_focus = 1;
            zc = fz_compute_template_zones(&g_fz.templates[idx], ref_work, zones, FZ_MAX_ZONES);
        } else {
            FzTemplate tpl = g_fz.templates[idx];
            if (tpl.show_spacing && tpl.spacing < 28) tpl.spacing = 28; // 缩略图精致紧凑间距（对齐原版）
            zc = fz_compute_template_zones(&tpl, ref_work, zones, FZ_MAX_ZONES);
        }
    } else if (idx >= 0 && idx < g_fz.custom_count) {
        FzCustomLayout cl = g_fz.custom_layouts[idx];
        if (cl.is_canvas) {
            zc = fz_compute_canvas_zones(&cl, ref_work, zones, FZ_MAX_ZONES);
        } else {
            if (!cl.show_spacing || cl.spacing < 26) { cl.show_spacing = 1; cl.spacing = 26; }
            zc = fz_compute_grid_zones(&cl, ref_work, zones, FZ_MAX_ZONES);
        }
    }

    if (is_blank) {
        fz_fill_round_rect(g, px, py, pw, ph, 4.0f, bg_empty);
        return;
    }
    if (is_focus) {
        fz_fill_round_rect(g, px, py, pw, ph, 4.0f, bg_empty);
        // 经典 3 层叠卡片效果（与截图完全一致）
        float bw = pw * 0.42f, bh = ph * 0.46f;
        float bx0 = px + pw * 0.08f, by0 = py + ph * 0.16f;
        int layers = zc > 4 ? 4 : (zc < 2 ? 2 : zc);
        for (int i = 0; i < layers; i++) {
            float off = (float)i * 6.0f * g_ed_scale;
            fz_fill_round_rect(g, bx0 + off, by0 + off, bw, bh, 2.0f, block_col);
            fz_stroke_round_rect(g, bx0 + off, by0 + off, bw, bh, 2.0f, focus_border, 1.5f);
        }
        return;
    }

    float sx = pw / 1920.0f;
    float sy = ph / 1080.0f;
    for (int i = 0; i < zc; i++) {
        float x = px + (float)zones[i].left * sx;
        float y = py + (float)zones[i].top * sy;
        float w = (float)(zones[i].right - zones[i].left) * sx;
        float h = (float)(zones[i].bottom - zones[i].top) * sy;
        if (w < 3.0f) w = 3.0f;
        if (h < 3.0f) h = 3.0f;
        fz_fill_round_rect(g, x, y, w, h, 3.0f, block_col);
    }
}

static void render_editor(HWND hwnd, HDC hdc_out) {
    RECT cr;
    GetClientRect(hwnd, &cr);
    int W = cr.right - cr.left;
    int H = cr.bottom - cr.top;
    if (W <= 0 || H <= 0) return;

    UINT dpi = 96;
    if (g_fz.monitor_count > 0 && g_fz.selected_monitor >= 0 && g_fz.selected_monitor < g_fz.monitor_count) {
        dpi = (UINT)g_fz.monitors[g_fz.selected_monitor].dpi;
    }
    if (dpi < 96) dpi = 96;
    float sc = (float)dpi / 96.0f;
    g_ed_scale = sc;

    HDC hdc_mem = CreateCompatibleDC(hdc_out);
    HBITMAP hbm = CreateCompatibleBitmap(hdc_out, W, H);
    HBITMAP old_bm = (HBITMAP)SelectObject(hdc_mem, hbm);

    GpGraphics* g = NULL;
    if (GdipCreateFromHDC(hdc_mem, &g) == 0 && g) {
        GdipSetSmoothingMode(g, GpSmoothingAntiAlias);
        GdipSetTextRenderingHint(g, GpTextHintClearTypeGridFit);

        int dk = g_fz.is_dark;
        ARGB col_top_bg     = dk ? fz_argb(255, 32, 32, 32)   : fz_argb(255, 243, 243, 243);
        ARGB col_body_bg    = dk ? fz_argb(255, 28, 28, 28)   : fz_argb(255, 250, 250, 250);
        ARGB col_card_bg    = dk ? fz_argb(255, 42, 42, 42)   : fz_argb(255, 255, 255, 255);
        ARGB col_card_hover = dk ? fz_argb(255, 52, 52, 52)   : fz_argb(255, 248, 251, 255);
        ARGB col_card_bdr   = dk ? fz_argb(255, 68, 68, 68)   : fz_argb(255, 224, 224, 224);
        ARGB col_shadow     = dk ? fz_argb(40, 0, 0, 0)       : fz_argb(18, 0, 0, 0);
        ARGB col_sep        = dk ? fz_argb(255, 54, 54, 54)   : fz_argb(255, 226, 226, 226);
        ARGB col_text       = dk ? fz_argb(255, 240, 240, 240): fz_argb(255, 24, 24, 24);
        ARGB col_subtext    = dk ? fz_argb(255, 180, 180, 180): fz_argb(255, 76, 76, 76);
        ARGB col_blue       = dk ? fz_argb(255, 76, 194, 255) : fz_argb(255, 0, 103, 192);
        ARGB col_btn_bg     = fz_argb(255, 0, 103, 192);
        ARGB col_btn_hover  = fz_argb(255, 0, 90, 170);
        ARGB col_sel_ring   = dk ? fz_argb(255, 255, 255, 255): fz_argb(255, 32, 32, 32);

        g_hit_count = 0;

        // 背景填充
        GpSolidFill* br = NULL;
        GdipCreateSolidFill(col_body_bg, &br);
        GdipFillRectangle(g, br, 0, 0, (float)W, (float)H);
        GdipDeleteBrush(br);

        float top_h = ED_TOP_BAR_H * sc;
        GdipCreateSolidFill(col_top_bg, &br);
        GdipFillRectangle(g, br, 0, 0, (float)W, top_h);
        GdipDeleteBrush(br);

        // 顶部分隔线
        GpPen* sep_pen = NULL;
        if (GdipCreatePen1(col_sep, 1.0f, GpUnitPixel, &sep_pen) == 0 && sep_pen) {
            GdipDrawLine(g, sep_pen, 0, top_h, (float)W, top_h);
            GdipDeletePen(sep_pen);
        }

        // 右上角“设置”图标按钮
        float gear_sz = 34.0f * sc;
        float gx = (float)W - gear_sz - 16.0f * sc;
        float gy = 14.0f * sc;
        int gear_hov = (g_hover_kind == 6);
        if (gear_hov) fz_fill_round_rect(g, gx, gy, gear_sz, gear_sz, 5.0f * sc, dk ? fz_argb(255, 62, 62, 62) : fz_argb(255, 228, 228, 228));
        draw_gear_icon(g, gx + gear_sz * 0.5f, gy + gear_sz * 0.5f, sc, gear_hov ? col_blue : col_subtext);
        add_hit(6, 0, gx, gy, gear_sz, gear_sz);

        // 顶部居中显示器选择卡片（与截图 100% 一致）
        float mcw = ED_MON_CARD_W * sc;
        float mch = ED_MON_CARD_H * sc;
        float mgap = ED_MON_GAP * sc;
        int mc = g_fz.monitor_count > 0 ? g_fz.monitor_count : 1;
        float total_mw = mc * mcw + (mc - 1) * mgap;
        float mx = ((float)W - total_mw) * 0.5f;
        float my = (top_h - mch) * 0.5f;

        for (int i = 0; i < mc; i++) {
            int sel = (i == g_fz.selected_monitor);
            int hov = (g_hover_kind == 0 && g_hover_index == i);
            // 柔和卡片阴影
            fz_fill_round_rect(g, mx, my + 2.0f * sc, mcw, mch, 6.0f * sc, col_shadow);
            fz_fill_round_rect(g, mx, my, mcw, mch, 6.0f * sc, hov && !sel ? col_card_hover : col_card_bg);
            if (sel) {
                fz_stroke_round_rect(g, mx - 1.0f, my - 1.0f, mcw + 2.0f, mch + 2.0f, 7.0f * sc, col_sel_ring, 1.5f);
                fz_stroke_round_rect(g, mx + 1.0f, my + 1.0f, mcw - 2.0f, mch - 2.0f, 5.0f * sc, col_blue, 2.2f * sc);
            } else {
                fz_stroke_round_rect(g, mx, my, mcw, mch, 6.0f * sc, col_card_bdr, 1.0f);
            }

            WCHAR num_s[16], res_s[48], dpi_s[24];
            if (i < g_fz.monitor_count) {
                FzMonitor* m = &g_fz.monitors[i];
                _snwprintf_s(num_s, 16, _TRUNCATE, L"%d", m->monitor_number);
                _snwprintf_s(res_s, 48, _TRUNCATE, L"%d × %d", m->mon.right - m->mon.left, m->mon.bottom - m->mon.top);
                _snwprintf_s(dpi_s, 24, _TRUNCATE, L"%d%%", m->scale_pct);
            } else {
                wcscpy_s(num_s, 16, L"1");
                wcscpy_s(res_s, 48, L"1920 × 1080");
                wcscpy_s(dpi_s, 24, L"100%");
            }
            ARGB tcol = sel ? col_blue : col_text;
            ARGB scol = sel ? col_blue : col_subtext;
            fz_draw_text_w(g, num_s, mx, my + 8.0f * sc, mcw, 34.0f * sc, 26.0f * sc, 1, tcol, GpAlignCenter, GpAlignCenter, 1);
            fz_draw_text_w(g, res_s, mx, my + 43.0f * sc, mcw, 18.0f * sc, 12.5f * sc, 0, scol, GpAlignCenter, GpAlignCenter, 1);
            fz_draw_text_w(g, dpi_s, mx, my + 61.0f * sc, mcw, 18.0f * sc, 12.5f * sc, 0, scol, GpAlignCenter, GpAlignCenter, 1);

            add_hit(0, i, mx, my, mcw, mch);
            mx += mcw + mgap;
        }

        // 查询当前选中显示器应用的布局
        FzAppliedEntry cur_app;
        if (g_fz.selected_monitor >= 0 && g_fz.selected_monitor < g_fz.monitor_count) {
            fz_get_monitor_applied(&g_fz.monitors[g_fz.selected_monitor], &cur_app);
        } else {
            memset(&cur_app, 0, sizeof(cur_app));
            strcpy_s(cur_app.layout_type, sizeof(cur_app.layout_type), "priority-grid");
        }

        // 裁剪主体滚动区域
        float bot_h = ED_BOTTOM_BAR_H * sc;
        GdipSetClipRect(g, 0, top_h + 1.0f, (float)W, (float)H - top_h - bot_h, 0);

        float pad_x = ED_PAD_X * sc;
        float y = top_h + 22.0f * sc - (float)g_scroll_y;
        float avail_w = (float)W - pad_x * 2.0f;
        float cw = ED_CARD_W * sc;
        float ch = ED_CARD_H * sc;
        float gap = ED_CARD_GAP * sc;
        int cols = (int)((avail_w + gap) / (cw + gap));
        if (cols < 1) cols = 1;

        // 动态微调卡片宽度让 6 个模板在 1280px+ 宽度下刚好单行整齐铺开（复刻截图效果！）
        if (cols >= 6) cols = 6;
        float actual_cw = (avail_w - (cols - 1) * gap) / (float)cols;
        if (actual_cw > 230.0f * sc) actual_cw = 230.0f * sc;
        if (actual_cw < 170.0f * sc) actual_cw = 170.0f * sc;

        // 1. “模板”分区（8 大内置模板：含垂直二等分、水平二等分）
        if (cols >= 4 && cols < 8) {
            // 常规宽度下优先 4 列 × 2 行整齐排布；超宽屏可直接 6~8 列
            if (avail_w < 1680.0f * sc) cols = 4;
        }
        actual_cw = (avail_w - (cols - 1) * gap) / (float)cols;
        if (actual_cw > 260.0f * sc) actual_cw = 260.0f * sc;
        if (actual_cw < 170.0f * sc) actual_cw = 170.0f * sc;

        fz_draw_text_w(g, fz_tr(S_SECTION_TEMPLATES), pad_x, y, 220.0f * sc, 32.0f * sc, 21.0f * sc, 1, col_text, GpAlignNear, GpAlignCenter, 1);
        y += 40.0f * sc;

        const char* ttypes[FZ_TEMPLATE_COUNT] = {
            "blank", "focus", "columns", "rows", "grid", "priority-grid", "vertical-halves", "horizontal-halves"
        };
        for (int i = 0; i < FZ_TEMPLATE_COUNT; i++) {
            int row = i / cols;
            int col = i % cols;
            float cx = pad_x + col * (actual_cw + gap);
            float cy = y + row * (ch + gap);
            int sel = (strcmp(cur_app.layout_type, ttypes[i]) == 0);
            int hov = (g_hover_kind == 1 && g_hover_index == i);
            int ehov = (g_hover_kind == 2 && g_hover_index == i);

            fz_fill_round_rect(g, cx, cy + 2.0f * sc, actual_cw, ch, 6.0f * sc, col_shadow);
            fz_fill_round_rect(g, cx, cy, actual_cw, ch, 6.0f * sc, (hov && !sel) ? col_card_hover : col_card_bg);
            if (sel) {
                fz_stroke_round_rect(g, cx + 1.0f, cy + 1.0f, actual_cw - 2.0f, ch - 2.0f, 6.0f * sc, col_blue, 2.2f * sc);
            } else {
                fz_stroke_round_rect(g, cx, cy, actual_cw, ch, 6.0f * sc, col_card_bdr, 1.0f);
            }

            // 卡片标题
            fz_draw_text_w(g, fz_template_name(i), cx + 14.0f * sc, cy + 10.0f * sc, actual_cw - 48.0f * sc, 26.0f * sc,
                14.5f * sc, 1, sel ? col_blue : col_text, GpAlignNear, GpAlignCenter, 1);

            // 右上角铅笔编辑按钮（无布局除外）
            if (i != FZ_KIND_BLANK) {
                float ebs = 28.0f * sc;
                float ex = cx + actual_cw - ebs - 8.0f * sc;
                float ey = cy + 9.0f * sc;
                if (ehov) fz_fill_round_rect(g, ex, ey, ebs, ebs, 4.0f * sc, dk ? fz_argb(255, 64, 64, 64) : fz_argb(255, 232, 236, 242));
                draw_pencil_icon(g, ex + ebs * 0.5f, ey + ebs * 0.5f, sc * 0.92f, (sel || ehov) ? col_blue : col_subtext);
                add_hit(2, i, ex, ey, ebs, ebs);
            }

            // 缩略图区域
            draw_layout_preview(g, cx + 14.0f * sc, cy + 44.0f * sc, actual_cw - 28.0f * sc, ch - 58.0f * sc, 0, i, dk);
            add_hit(1, i, cx, cy, actual_cw, ch);
        }
        int tpl_rows = (FZ_TEMPLATE_COUNT + cols - 1) / cols;
        y += tpl_rows * (ch + gap) + 22.0f * sc;

        // 2. “自定义”分区
        fz_draw_text_w(g, fz_tr(S_SECTION_CUSTOM), pad_x, y, 220.0f * sc, 32.0f * sc, 21.0f * sc, 1, col_text, GpAlignNear, GpAlignCenter, 1);
        y += 40.0f * sc;

        if (g_fz.custom_count == 0) {
            fz_draw_text_w(g, fz_tr(S_CUSTOM_EMPTY_HINT),
                pad_x, y, avail_w, 40.0f * sc, 13.5f * sc, 0, col_subtext, GpAlignNear, GpAlignCenter, 0);
            y += 52.0f * sc;
        } else {
            for (int i = 0; i < g_fz.custom_count; i++) {
                FzCustomLayout* cl = &g_fz.custom_layouts[i];
                int row = i / cols;
                int col = i % cols;
                float cx = pad_x + col * (actual_cw + gap);
                float cy = y + row * (ch + gap);
                int sel = (strcmp(cur_app.layout_type, "custom") == 0 && _stricmp(cur_app.uuid, cl->uuid) == 0);
                int hov = (g_hover_kind == 3 && g_hover_index == i);
                int ehov = (g_hover_kind == 4 && g_hover_index == i);

                fz_fill_round_rect(g, cx, cy + 2.0f * sc, actual_cw, ch, 6.0f * sc, col_shadow);
                fz_fill_round_rect(g, cx, cy, actual_cw, ch, 6.0f * sc, (hov && !sel) ? col_card_hover : col_card_bg);
                if (sel) {
                    fz_stroke_round_rect(g, cx + 1.0f, cy + 1.0f, actual_cw - 2.0f, ch - 2.0f, 6.0f * sc, col_blue, 2.2f * sc);
                } else {
                    fz_stroke_round_rect(g, cx, cy, actual_cw, ch, 6.0f * sc, col_card_bdr, 1.0f);
                }

                WCHAR cname[128];
                fz_utf8_to_wide(cl->name, cname, 128);
                fz_draw_text_w(g, cname, cx + 14.0f * sc, cy + 10.0f * sc, actual_cw - 48.0f * sc, 26.0f * sc,
                    14.5f * sc, 1, sel ? col_blue : col_text, GpAlignNear, GpAlignCenter, 1);

                float ebs = 28.0f * sc;
                float ex = cx + actual_cw - ebs - 8.0f * sc;
                float ey = cy + 9.0f * sc;
                if (ehov) fz_fill_round_rect(g, ex, ey, ebs, ebs, 4.0f * sc, dk ? fz_argb(255, 64, 64, 64) : fz_argb(255, 232, 236, 242));
                draw_pencil_icon(g, ex + ebs * 0.5f, ey + ebs * 0.5f, sc * 0.92f, (sel || ehov) ? col_blue : col_subtext);
                add_hit(4, i, ex, ey, ebs, ebs);

                draw_layout_preview(g, cx + 14.0f * sc, cy + 44.0f * sc, actual_cw - 28.0f * sc, ch - 58.0f * sc, 1, i, dk);
                add_hit(3, i, cx, cy, actual_cw, ch);
            }
            int cus_rows = (g_fz.custom_count + cols - 1) / cols;
            y += cus_rows * (ch + gap) + 20.0f * sc;
        }

        int total_content_h = (int)(y + (float)g_scroll_y - top_h);
        int view_h = (int)((float)H - top_h - bot_h);
        g_max_scroll_y = total_content_h > view_h ? (total_content_h - view_h) : 0;
        if (g_scroll_y > g_max_scroll_y) g_scroll_y = g_max_scroll_y;

        GdipResetClip(g);

        // 底部栏（纯底色 + 右下角“+ 新建布局”按钮）
        float by_bar = (float)H - bot_h;
        GdipCreateSolidFill(col_body_bg, &br);
        GdipFillRectangle(g, br, 0, by_bar, (float)W, bot_h);
        GdipDeleteBrush(br);

        // 左侧超低存在感提示文案
        WCHAR hint[200];
        WCHAR hkt[64];
        fz_format_hotkey_text(&g_fz.settings.editor_hotkey, hkt, 64);
        _snwprintf_s(hint, 200, _TRUNCATE, fz_tr(S_BOTTOM_HINT_FMT), hkt);
        ARGB col_hint = dk ? fz_argb(255, 130, 130, 130) : fz_argb(255, 148, 148, 148);
        fz_draw_text_w(g, hint, pad_x, by_bar, (float)W - 220.0f * sc, bot_h, 11.5f * sc, 0, col_hint, GpAlignNear, GpAlignCenter, 1);

        // “+ 新建布局”主按钮（1:1 复刻截图右下角蓝色按钮）
        float bw = 118.0f * sc;
        float bh = 36.0f * sc;
        float bx = (float)W - bw - 26.0f * sc;
        float by = by_bar + (bot_h - bh) * 0.5f;
        int nhov = (g_hover_kind == 5);
        fz_fill_round_rect(g, bx, by, bw, bh, 4.0f * sc, nhov ? col_btn_hover : col_btn_bg);
        fz_draw_text_w(g, fz_tr(S_BTN_NEW_LAYOUT), bx, by, bw, bh, 13.5f * sc, 1, fz_argb(255, 255, 255, 255), GpAlignCenter, GpAlignCenter, 1);
        add_hit(5, 0, bx, by, bw, bh);

        // 鼠标悬浮在右上角设置齿轮上时显示 Fluent Tooltip 提示（“设置” / “Settings”）
        if (gear_hov) {
            const WCHAR* tt = fz_tr(S_SETTINGS_TOOLTIP);
            float ttw = (fz_is_zh() ? 52.0f : 72.0f) * sc;
            float tth = 28.0f * sc;
            float ttx = gx + gear_sz - ttw;
            float tty = gy + gear_sz + 6.0f * sc;
            if (ttx < 8.0f) ttx = 8.0f;
            ARGB tt_bg = dk ? fz_argb(250, 46, 46, 46) : fz_argb(250, 255, 255, 255);
            ARGB tt_bd = dk ? fz_argb(255, 86, 86, 86) : fz_argb(255, 210, 210, 210);
            fz_fill_round_rect(g, ttx, tty + 2.0f * sc, ttw, tth, 5.0f * sc, fz_argb(40, 0, 0, 0));
            fz_fill_round_rect(g, ttx, tty, ttw, tth, 5.0f * sc, tt_bg);
            fz_stroke_round_rect(g, ttx, tty, ttw, tth, 5.0f * sc, tt_bd, 1.0f);
            fz_draw_text_w(g, tt, ttx, tty, ttw, tth, 12.5f * sc, 0, col_text, GpAlignCenter, GpAlignCenter, 1);
        }

        GdipDeleteGraphics(g);
    }

    BitBlt(hdc_out, 0, 0, W, H, hdc_mem, 0, 0, SRCCOPY);
    SelectObject(hdc_mem, old_bm);
    DeleteObject(hbm);
    DeleteDC(hdc_mem);
}

static int find_hit(int x, int y, int* out_index) {
    // 优先命中上层小按钮（铅笔、设置、新建）
    for (int pass = 0; pass < 2; pass++) {
        for (int i = g_hit_count - 1; i >= 0; i--) {
            int is_small = (g_hits[i].kind == 2 || g_hits[i].kind == 4 || g_hits[i].kind == 5 || g_hits[i].kind == 6);
            if ((pass == 0 && !is_small) || (pass == 1 && is_small)) continue;
            RECT r = g_hits[i].rc;
            if (x >= r.left && x <= r.right && y >= r.top && y <= r.bottom) {
                if (out_index) *out_index = g_hits[i].index;
                return g_hits[i].kind;
            }
        }
    }
    return -1;
}

static LRESULT CALLBACK editor_wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            render_editor(hwnd, hdc);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_MOUSEMOVE: {
            int x = (short)LOWORD(lp), y = (short)HIWORD(lp);
            int idx = -1;
            int k = find_hit(x, y, &idx);
            if (k != g_hover_kind || idx != g_hover_index) {
                g_hover_kind = k;
                g_hover_index = idx;
                SetCursor(LoadCursorW(NULL, k >= 0 ? IDC_HAND : IDC_ARROW));
                InvalidateRect(hwnd, NULL, FALSE);
            }
            TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
            TrackMouseEvent(&tme);
            return 0;
        }
        case WM_MOUSELEAVE:
            g_hover_kind = -1; g_hover_index = -1;
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        case WM_MOUSEWHEEL: {
            short delta = (short)HIWORD(wp);
            g_scroll_y -= delta / 2;
            if (g_scroll_y < 0) g_scroll_y = 0;
            if (g_scroll_y > g_max_scroll_y) g_scroll_y = g_max_scroll_y;
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        case WM_LBUTTONUP: {
            int x = (short)LOWORD(lp), y = (short)HIWORD(lp);
            int idx = -1;
            int k = find_hit(x, y, &idx);
            if (k == 0) {
                g_fz.selected_monitor = idx;
                // 选中某个显示器时，立即更新黄色细边框与对应模板分割预览
                fz_overlay_show_monitor_highlight(idx);
                fz_overlay_show_editor_preview(idx);
                InvalidateRect(hwnd, NULL, FALSE);
            } else if (k == 1) {
                // 选中模板时不自动调整当前屏幕窗口，而是在对应屏幕上显示分割预览
                fz_apply_template_to_monitor(g_fz.selected_monitor, idx, 0);
                fz_overlay_show_editor_preview(g_fz.selected_monitor);
                InvalidateRect(hwnd, NULL, FALSE);
            } else if (k == 2) {
                fz_editor_open_template_dialog(hwnd, idx);
            } else if (k == 3 && idx >= 0 && idx < g_fz.custom_count) {
                fz_apply_custom_to_monitor(g_fz.selected_monitor, g_fz.custom_layouts[idx].uuid, 0);
                fz_overlay_show_editor_preview(g_fz.selected_monitor);
                InvalidateRect(hwnd, NULL, FALSE);
            } else if (k == 4 && idx >= 0 && idx < g_fz.custom_count) {
                fz_canvas_editor_open(idx, g_fz.selected_monitor);
            } else if (k == 5) {
                fz_editor_open_new_layout_dialog(hwnd);
            } else if (k == 6) {
                fz_settings_open();
            }
            return 0;
        }
        case WM_RBUTTONUP: {
            int x = (short)LOWORD(lp), y = (short)HIWORD(lp);
            int idx = -1;
            int k = find_hit(x, y, &idx);
            if ((k == 3 || k == 4) && idx >= 0 && idx < g_fz.custom_count) {
                g_ctx_custom_idx = idx;
                HMENU m = CreatePopupMenu();
                AppendMenuW(m, MF_STRING, 2001, fz_tr(S_CTX_APPLY));
                AppendMenuW(m, MF_STRING, 2002, fz_tr(S_CTX_EDIT));
                AppendMenuW(m, MF_STRING, 2003, fz_tr(S_CTX_DUPLICATE));
                AppendMenuW(m, MF_SEPARATOR, 0, NULL);
                AppendMenuW(m, MF_STRING, 2004, fz_tr(S_CTX_DELETE));
                POINT pt = { x, y };
                ClientToScreen(hwnd, &pt);
                TrackPopupMenu(m, TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, NULL);
                DestroyMenu(m);
            }
            return 0;
        }
        case WM_COMMAND: {
            int id = LOWORD(wp);
            if (g_ctx_custom_idx >= 0 && g_ctx_custom_idx < g_fz.custom_count) {
                int i = g_ctx_custom_idx;
                if (id == 2001) {
                    fz_apply_custom_to_monitor(g_fz.selected_monitor, g_fz.custom_layouts[i].uuid, 0);
                    fz_overlay_show_editor_preview(g_fz.selected_monitor);
                } else if (id == 2002) {
                    fz_canvas_editor_open(i, g_fz.selected_monitor);
                } else if (id == 2003 && g_fz.custom_count < FZ_MAX_CUSTOM_LAYOUTS) {
                    FzCustomLayout copy = g_fz.custom_layouts[i];
                    fz_gen_uuid(copy.uuid, sizeof(copy.uuid));
                    char suf[32];
                    fz_wide_to_utf8(fz_tr(S_COPY_SUFFIX), suf, sizeof(suf));
                    strncat_s(copy.name, sizeof(copy.name), suf, _TRUNCATE);
                    copy.hotkey_index = -1;
                    g_fz.custom_layouts[g_fz.custom_count++] = copy;
                    fz_save_config();
                } else if (id == 2004) {
                    if (MessageBoxW(hwnd, fz_tr(S_CONFIRM_DELETE_MSG), fz_tr(S_CONFIRM_DELETE_TITLE), MB_YESNO | MB_ICONQUESTION) == IDYES) {
                        for (int j = i; j < g_fz.custom_count - 1; j++) g_fz.custom_layouts[j] = g_fz.custom_layouts[j + 1];
                        g_fz.custom_count--;
                        fz_save_config();
                    }
                }
                InvalidateRect(hwnd, NULL, FALSE);
            }
            return 0;
        }
        case WM_SIZE:
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        case WM_CLOSE:
            // 关闭编辑器窗口时隐藏黄色高亮边框和分割预览，程序保留在系统托盘后台持续工作
            fz_overlay_hide_editor_preview();
            fz_overlay_hide_monitor_highlight();
            DestroyWindow(hwnd);
            g_fz.hwnd_editor = NULL;
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

void fz_editor_refresh(void) {
    if (g_fz.hwnd_editor && IsWindow(g_fz.hwnd_editor)) {
        SetWindowTextW(g_fz.hwnd_editor, fz_tr(S_EDITOR_TITLE));
        fz_set_dwm_immersive_dark(g_fz.hwnd_editor, g_fz.is_dark);
        fz_overlay_show_monitor_highlight(g_fz.selected_monitor);
        fz_overlay_show_editor_preview(g_fz.selected_monitor);
        InvalidateRect(g_fz.hwnd_editor, NULL, FALSE);
    }
}

void fz_editor_open(void) {
    fz_refresh_monitors();
    if (g_fz.settings.use_cursorpos_editor_screen) {
        POINT pt; GetCursorPos(&pt);
        g_fz.selected_monitor = fz_find_monitor_for_point(pt);
    }
    if (g_fz.hwnd_editor && IsWindow(g_fz.hwnd_editor)) {
        ShowWindow(g_fz.hwnd_editor, SW_RESTORE);
        SetForegroundWindow(g_fz.hwnd_editor);
        fz_editor_refresh();
        return;
    }
    WNDCLASSEXW wc = {0};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = editor_wndproc;
    wc.hInstance = g_fz.hinst;
    wc.lpszClassName = L"BloodFancyZones_Editor";
    wc.hIcon = LoadIconW(g_fz.hinst, MAKEINTRESOURCEW(1));
    wc.hIconSm = wc.hIcon;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    RegisterClassExW(&wc);

    FzMonitor* m = &g_fz.monitors[g_fz.selected_monitor];
    int mw = m->work.right - m->work.left;
    int mh = m->work.bottom - m->work.top;
    int w = (mw * 88) / 100;
    int h = (mh * 78) / 100;
    if (w > 1280) w = 1280;
    if (w < 960) w = 960;
    if (h > 840) h = 840;
    if (h < 640) h = 640;
    int x = m->work.left + (mw - w) / 2;
    int y = m->work.top + (mh - h) / 2;

    g_scroll_y = 0;
    g_fz.hwnd_editor = CreateWindowExW(
        0, L"BloodFancyZones_Editor", fz_tr(S_EDITOR_TITLE),
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        x, y, w, h, NULL, NULL, g_fz.hinst, NULL);
    fz_set_dwm_immersive_dark(g_fz.hwnd_editor, g_fz.is_dark);
    ShowWindow(g_fz.hwnd_editor, SW_SHOW);
    UpdateWindow(g_fz.hwnd_editor);
    fz_overlay_show_monitor_highlight(g_fz.selected_monitor);
    fz_overlay_show_editor_preview(g_fz.selected_monitor);
}

// ---------------- 模板编辑弹窗 ----------------

typedef struct {
    int kind;
    HWND hwnd;
    HWND ed_count;
    HWND chk_space;
    HWND ed_space;
    HWND ed_sens;
} TplDlgState;

static TplDlgState g_tpl_dlg = {0};

static LRESULT CALLBACK tpl_dlg_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_COMMAND: {
            int id = LOWORD(wp);
            if (id == IDOK) {
                WCHAR buf[32];
                FzTemplate* t = &g_fz.templates[g_tpl_dlg.kind];
                GetWindowTextW(g_tpl_dlg.ed_count, buf, 32);
                int zc = _wtoi(buf);
                if (zc < 1) zc = 1; if (zc > 128) zc = 128;
                t->zone_count = zc;
                t->show_spacing = (SendMessageW(g_tpl_dlg.chk_space, BM_GETCHECK, 0, 0) == BST_CHECKED) ? 1 : 0;
                GetWindowTextW(g_tpl_dlg.ed_space, buf, 32);
                t->spacing = _wtoi(buf);
                GetWindowTextW(g_tpl_dlg.ed_sens, buf, 32);
                t->sensitivity_radius = _wtoi(buf);
                if (t->sensitivity_radius < 0) t->sensitivity_radius = 0;
                fz_apply_template_to_monitor(g_fz.selected_monitor, g_tpl_dlg.kind, 0);
                fz_editor_refresh();
                DestroyWindow(hwnd);
                return 0;
            } else if (id == IDCANCEL) {
                DestroyWindow(hwnd);
                return 0;
            } else if (id == 3001) {
                // “编辑自定义副本”按钮：直接转为自定义网格进入全屏画布编辑器
                if (g_fz.custom_count < FZ_MAX_CUSTOM_LAYOUTS) {
                    FzCustomLayout cl;
                    FzTemplate* t = &g_fz.templates[g_tpl_dlg.kind];
                    fz_build_template_grid(g_tpl_dlg.kind, t->zone_count, t->show_spacing, t->spacing, t->sensitivity_radius, &cl);
                    fz_gen_uuid(cl.uuid, sizeof(cl.uuid));
                    WCHAR wgn[64];
                    _snwprintf_s(wgn, 64, _TRUNCATE, fz_tr(S_CUSTOM_GRID_FMT), g_fz.custom_count + 1);
                    fz_wide_to_utf8(wgn, cl.name, sizeof(cl.name));
                    cl.hotkey_index = -1;
                    int idx = g_fz.custom_count++;
                    g_fz.custom_layouts[idx] = cl;
                    fz_save_config();
                    DestroyWindow(hwnd);
                    fz_canvas_editor_open(idx, g_fz.selected_monitor);
                    return 0;
                }
            }
            break;
        }
        case WM_CLOSE:
            DestroyWindow(hwnd);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

void fz_editor_open_template_dialog(HWND owner, int kind) {
    if (kind <= FZ_KIND_BLANK || kind >= FZ_TEMPLATE_COUNT) return;
    WNDCLASSEXW wc = {0};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = tpl_dlg_proc;
    wc.hInstance = g_fz.hinst;
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = L"BloodFancyZones_TplDlg";
    RegisterClassExW(&wc);

    RECT pr; GetWindowRect(owner, &pr);
    int W = 420, H = 310;
    int X = pr.left + ((pr.right - pr.left) - W) / 2;
    int Y = pr.top + ((pr.bottom - pr.top) - H) / 2;

    WCHAR title[96];
    _snwprintf_s(title, 96, _TRUNCATE, fz_tr(S_TPL_DLG_TITLE_FMT), fz_template_name(kind));
    HWND hw = CreateWindowExW(WS_EX_DLGMODALFRAME, L"BloodFancyZones_TplDlg", title,
        WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE, X, Y, W, H, owner, NULL, g_fz.hinst, NULL);
    HFONT hf = CreateFontW(-14, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Microsoft YaHei UI");
    FzTemplate* t = &g_fz.templates[kind];
    WCHAR buf[32];

    g_tpl_dlg.kind = kind;
    g_tpl_dlg.hwnd = hw;

    HWND l1 = CreateWindowW(L"STATIC", fz_tr(S_TPL_ZONE_COUNT), WS_CHILD | WS_VISIBLE, 28, 28, 175, 24, hw, NULL, g_fz.hinst, NULL);
    _snwprintf_s(buf, 32, _TRUNCATE, L"%d", t->zone_count);
    g_tpl_dlg.ed_count = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", buf, WS_CHILD | WS_VISIBLE | ES_NUMBER, 224, 25, 146, 26, hw, NULL, g_fz.hinst, NULL);

    g_tpl_dlg.chk_space = CreateWindowW(L"BUTTON", fz_tr(S_TPL_SHOW_SPACING), WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 28, 68, 260, 24, hw, NULL, g_fz.hinst, NULL);
    SendMessageW(g_tpl_dlg.chk_space, BM_SETCHECK, t->show_spacing ? BST_CHECKED : BST_UNCHECKED, 0);

    HWND l2 = CreateWindowW(L"STATIC", fz_tr(S_TPL_SPACING), WS_CHILD | WS_VISIBLE, 28, 108, 190, 24, hw, NULL, g_fz.hinst, NULL);
    _snwprintf_s(buf, 32, _TRUNCATE, L"%d", t->spacing);
    g_tpl_dlg.ed_space = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", buf, WS_CHILD | WS_VISIBLE, 224, 105, 146, 26, hw, NULL, g_fz.hinst, NULL);

    HWND l3 = CreateWindowW(L"STATIC", fz_tr(S_TPL_SENSITIVITY), WS_CHILD | WS_VISIBLE, 28, 148, 190, 24, hw, NULL, g_fz.hinst, NULL);
    _snwprintf_s(buf, 32, _TRUNCATE, L"%d", t->sensitivity_radius);
    g_tpl_dlg.ed_sens = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", buf, WS_CHILD | WS_VISIBLE | ES_NUMBER, 224, 145, 146, 26, hw, NULL, g_fz.hinst, NULL);

    HWND b_conv = NULL;
    if (kind >= FZ_KIND_COLUMNS) {
        b_conv = CreateWindowW(L"BUTTON", fz_tr(S_BTN_EDIT_CANVAS), WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 28, 215, 144, 34, hw, (HMENU)3001, g_fz.hinst, NULL);
    }
    HWND b_ok = CreateWindowW(L"BUTTON", fz_tr(S_BTN_SAVE_APPLY), WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON, 184, 215, 108, 34, hw, (HMENU)IDOK, g_fz.hinst, NULL);
    HWND b_cc = CreateWindowW(L"BUTTON", fz_tr(S_BTN_CANCEL), WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 300, 215, 72, 34, hw, (HMENU)IDCANCEL, g_fz.hinst, NULL);

    HWND ctrls[] = { l1, g_tpl_dlg.ed_count, g_tpl_dlg.chk_space, l2, g_tpl_dlg.ed_space, l3, g_tpl_dlg.ed_sens, b_conv, b_ok, b_cc };
    for (int i = 0; i < 10; i++) if (ctrls[i]) SendMessageW(ctrls[i], WM_SETFONT, (WPARAM)hf, TRUE);
    SetFocus(g_tpl_dlg.ed_count);
}

// ---------------- 新建布局弹窗 ----------------

static HWND g_new_name = NULL;
static HWND g_new_grid = NULL;
static HWND g_new_canvas = NULL;

static LRESULT CALLBACK new_dlg_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_COMMAND) {
        int id = LOWORD(wp);
        if (id == IDOK) {
            if (g_fz.custom_count >= FZ_MAX_CUSTOM_LAYOUTS) {
                MessageBoxW(hwnd, fz_tr(S_ERR_LIMIT_MSG), fz_tr(S_ERR_LIMIT_TITLE), MB_OK | MB_ICONWARNING);
                return 0;
            }
            WCHAR wname[128] = {0};
            GetWindowTextW(g_new_name, wname, 128);
            if (!wname[0]) wcscpy_s(wname, 128, fz_tr(S_CUSTOM_FALLBACK));
            int is_canvas = (SendMessageW(g_new_canvas, BM_GETCHECK, 0, 0) == BST_CHECKED) ? 1 : 0;

            FzCustomLayout cl;
            memset(&cl, 0, sizeof(cl));
            fz_gen_uuid(cl.uuid, sizeof(cl.uuid));
            fz_wide_to_utf8(wname, cl.name, sizeof(cl.name));
            cl.is_canvas = is_canvas;
            cl.hotkey_index = -1;
            cl.show_spacing = 1;
            cl.spacing = 4;
            cl.sensitivity_radius = 20;
            if (is_canvas) {
                cl.ref_width = 1920;
                cl.ref_height = 1080;
                cl.canvas_zone_count = 3;
                cl.canvas_zones[0] = (FzCanvasZone){ 0, 0, 637, 1080 };
                cl.canvas_zones[1] = (FzCanvasZone){ 641, 0, 638, 1080 };
                cl.canvas_zones[2] = (FzCanvasZone){ 1283, 0, 637, 1080 };
            } else {
                fz_build_template_grid(FZ_KIND_COLUMNS, 3, 1, 4, 20, &cl);
                fz_gen_uuid(cl.uuid, sizeof(cl.uuid));
                fz_wide_to_utf8(wname, cl.name, sizeof(cl.name));
                cl.hotkey_index = -1;
            }
            int idx = g_fz.custom_count++;
            g_fz.custom_layouts[idx] = cl;
            fz_save_config();
            fz_editor_refresh();
            DestroyWindow(hwnd);
            fz_canvas_editor_open(idx, g_fz.selected_monitor);
            return 0;
        } else if (id == IDCANCEL) {
            DestroyWindow(hwnd);
            return 0;
        }
    } else if (msg == WM_CLOSE) {
        DestroyWindow(hwnd);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

void fz_editor_open_new_layout_dialog(HWND owner) {
    WNDCLASSEXW wc = {0};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = new_dlg_proc;
    wc.hInstance = g_fz.hinst;
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = L"BloodFancyZones_NewDlg";
    RegisterClassExW(&wc);

    RECT pr; GetWindowRect(owner, &pr);
    int W = 400, H = 250;
    int X = pr.left + ((pr.right - pr.left) - W) / 2;
    int Y = pr.top + ((pr.bottom - pr.top) - H) / 2;

    HWND hw = CreateWindowExW(WS_EX_DLGMODALFRAME, L"BloodFancyZones_NewDlg", fz_tr(S_NEW_DLG_TITLE),
        WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE, X, Y, W, H, owner, NULL, g_fz.hinst, NULL);
    HFONT hf = CreateFontW(-14, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Microsoft YaHei UI");

    HWND l1 = CreateWindowW(L"STATIC", fz_tr(S_NEW_NAME_LABEL), WS_CHILD | WS_VISIBLE, 28, 28, 60, 24, hw, NULL, g_fz.hinst, NULL);
    WCHAR def_name[64];
    _snwprintf_s(def_name, 64, _TRUNCATE, fz_tr(S_NEW_DEFAULT_NAME_FMT), g_fz.custom_count + 1);
    g_new_name = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", def_name, WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 96, 25, 260, 28, hw, NULL, g_fz.hinst, NULL);
    g_new_grid = CreateWindowW(L"BUTTON", fz_tr(S_NEW_RADIO_GRID), WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON | WS_GROUP, 28, 72, 340, 26, hw, NULL, g_fz.hinst, NULL);
    g_new_canvas = CreateWindowW(L"BUTTON", fz_tr(S_NEW_RADIO_CANVAS), WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON, 28, 104, 340, 26, hw, NULL, g_fz.hinst, NULL);
    SendMessageW(g_new_grid, BM_SETCHECK, BST_CHECKED, 0);

    HWND b_ok = CreateWindowW(L"BUTTON", fz_tr(S_BTN_CREATE), WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON, 180, 158, 90, 34, hw, (HMENU)IDOK, g_fz.hinst, NULL);
    HWND b_cc = CreateWindowW(L"BUTTON", fz_tr(S_BTN_CANCEL), WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 282, 158, 74, 34, hw, (HMENU)IDCANCEL, g_fz.hinst, NULL);

    HWND ctrls[] = { l1, g_new_name, g_new_grid, g_new_canvas, b_ok, b_cc };
    for (int i = 0; i < 6; i++) SendMessageW(ctrls[i], WM_SETFONT, (WPARAM)hf, TRUE);
    SetFocus(g_new_name);
    SendMessageW(g_new_name, EM_SETSEL, 0, -1);
}
