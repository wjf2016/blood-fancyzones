#include "fz_native.h"
#include "fz_i18n.h"
#include "fz_gdiplus.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

// 全屏网格 / 自由画布布局编辑器（所有网格拆分、合并、删除、拖拽分割线 100% 调用 Blood 核心导出函数）

typedef struct {
    int custom_idx;
    int mon_idx;
    FzCustomLayout work_layout;
    FzCustomLayout undo_stack[FZ_MAX_UNDO];
    int undo_count;
    int redo_count;
    FzCustomLayout redo_stack[FZ_MAX_UNDO];

    // 交互状态
    int hover_zone;
    int hover_splitter_vert; // 1=垂直线, 0=水平线, -1=无
    int hover_splitter_idx;
    int dragging_splitter;
    int drag_start_pos;
    int drag_accum_delta;
    int shift_vertical;

    // 多选合并（Grid 模式）
    int selected_count;
    int selected_ids[FZ_MAX_ZONES];

    // Canvas 模式拖拽/缩放
    int canvas_sel;
    int canvas_drag_mode; // 0=none, 1=move, 2=resize-right, 3=resize-bottom, 4=resize-br, 5=resize-left, 6=resize-top
    POINT canvas_drag_start;
    FzCanvasZone canvas_orig_zone;

    // 工具栏控件句柄（原生输入框+按钮，高可读性无输入法问题）
    HWND hwnd_tb;
    HWND ed_name;
    HWND chk_space;
    HWND ed_space;
    HWND ed_sens;
    HWND btn_merge;
    HWND btn_add;
} CanvasEdState;

static CanvasEdState g_ce;

static void ce_push_undo(void) {
    if (g_ce.undo_count < FZ_MAX_UNDO) {
        g_ce.undo_stack[g_ce.undo_count++] = g_ce.work_layout;
    } else {
        for (int i = 0; i < FZ_MAX_UNDO - 1; i++) g_ce.undo_stack[i] = g_ce.undo_stack[i + 1];
        g_ce.undo_stack[FZ_MAX_UNDO - 1] = g_ce.work_layout;
    }
    g_ce.redo_count = 0;
}

static void ce_undo(void) {
    if (g_ce.undo_count <= 0) return;
    if (g_ce.redo_count < FZ_MAX_UNDO) g_ce.redo_stack[g_ce.redo_count++] = g_ce.work_layout;
    g_ce.work_layout = g_ce.undo_stack[--g_ce.undo_count];
    g_ce.selected_count = 0;
    if (g_fz.hwnd_canvas_editor) InvalidateRect(g_fz.hwnd_canvas_editor, NULL, FALSE);
}

static void ce_redo(void) {
    if (g_ce.redo_count <= 0) return;
    if (g_ce.undo_count < FZ_MAX_UNDO) g_ce.undo_stack[g_ce.undo_count++] = g_ce.work_layout;
    g_ce.work_layout = g_ce.redo_stack[--g_ce.redo_count];
    g_ce.selected_count = 0;
    if (g_fz.hwnd_canvas_editor) InvalidateRect(g_fz.hwnd_canvas_editor, NULL, FALSE);
}

static int ce_is_sel(int zid) {
    for (int i = 0; i < g_ce.selected_count; i++) if (g_ce.selected_ids[i] == zid) return 1;
    return 0;
}

static void ce_toggle_sel(int zid) {
    for (int i = 0; i < g_ce.selected_count; i++) {
        if (g_ce.selected_ids[i] == zid) {
            for (int j = i; j < g_ce.selected_count - 1; j++) g_ce.selected_ids[j] = g_ce.selected_ids[j + 1];
            g_ce.selected_count--;
            return;
        }
    }
    if (g_ce.selected_count < FZ_MAX_ZONES) g_ce.selected_ids[g_ce.selected_count++] = zid;
}

static void ce_get_zones_local(FzRect* out, int* out_count) {
    FzMonitor* m = &g_fz.monitors[g_ce.mon_idx];
    FzRect local = { 0, 0, m->work.right - m->work.left, m->work.bottom - m->work.top };
    if (g_ce.work_layout.is_canvas) {
        *out_count = fz_compute_canvas_zones(&g_ce.work_layout, local, out, FZ_MAX_ZONES);
    } else {
        *out_count = fz_compute_grid_zones(&g_ce.work_layout, local, out, FZ_MAX_ZONES);
    }
}

static int ce_hit_splitter(int x, int y, int W, int H, int* out_vert) {
    if (g_ce.work_layout.is_canvas) return -1;
    FzCustomLayout* cl = &g_ce.work_layout;
    int tol = 8;
    // 检测垂直分割线（cols）
    int acc = 0;
    for (int c = 0; c < cl->cols - 1; c++) {
        acc += cl->cols_pct[c];
        int sx = (W * acc) / 10000;
        if (abs(x - sx) <= tol) {
            if (out_vert) *out_vert = 1;
            return c;
        }
    }
    // 检测水平分割线（rows）
    acc = 0;
    for (int r = 0; r < cl->rows - 1; r++) {
        acc += cl->rows_pct[r];
        int sy = (H * acc) / 10000;
        if (abs(y - sy) <= tol) {
            if (out_vert) *out_vert = 0;
            return r;
        }
    }
    return -1;
}

static void render_canvas_editor(HWND hwnd, HDC hdc_out) {
    RECT cr; GetClientRect(hwnd, &cr);
    int W = cr.right - cr.left, H = cr.bottom - cr.top;
    if (W <= 0 || H <= 0) return;

    HDC hdc_mem = CreateCompatibleDC(hdc_out);
    HBITMAP hbm = CreateCompatibleBitmap(hdc_out, W, H);
    HBITMAP old_bm = (HBITMAP)SelectObject(hdc_mem, hbm);

    GpGraphics* g = NULL;
    if (GdipCreateFromHDC(hdc_mem, &g) == 0 && g) {
        GdipSetSmoothingMode(g, GpSmoothingAntiAlias);
        GdipSetTextRenderingHint(g, GpTextHintClearTypeGridFit);

        // 半透明感深蓝灰背景网格画布
        GdipGraphicsClear(g, fz_argb(255, 28, 32, 40));

        FzRect zones[FZ_MAX_ZONES];
        int zc = 0;
        ce_get_zones_local(zones, &zc);

        POINT cur; GetCursorPos(&cur); ScreenToClient(hwnd, &cur);

        for (int i = 0; i < zc; i++) {
            float x = (float)zones[i].left;
            float y = (float)zones[i].top;
            float zw = (float)(zones[i].right - zones[i].left);
            float zh = (float)(zones[i].bottom - zones[i].top);
            if (zw < 4 || zh < 4) continue;

            int sel = g_ce.work_layout.is_canvas ? (i == g_ce.canvas_sel) : ce_is_sel(i);
            int hov = (i == g_ce.hover_zone);
            ARGB fcol = sel ? fz_argb(215, 0, 120, 215) : (hov ? fz_argb(200, 62, 76, 98) : fz_argb(190, 48, 56, 70));
            ARGB bcol = sel ? fz_argb(255, 110, 200, 255) : fz_argb(220, 180, 195, 220);

            fz_fill_round_rect(g, x + 1, y + 1, zw - 2, zh - 2, 8.0f, fcol);
            fz_stroke_round_rect(g, x + 1, y + 1, zw - 2, zh - 2, 8.0f, bcol, sel ? 3.0f : 1.5f);

            // 区域大编号 + 像素尺寸标注
            WCHAR num[64];
            _snwprintf_s(num, 64, _TRUNCATE, L"%d", i + 1);
            float fs = (zw < zh ? zw : zh) * 0.22f;
            if (fs > 64.0f) fs = 64.0f;
            if (fs < 20.0f) fs = 20.0f;
            fz_draw_text_w(g, num, x, y - 10, zw, zh, fs, 1, fz_argb(245, 255, 255, 255), GpAlignCenter, GpAlignCenter, 1);

            WCHAR dim[64];
            _snwprintf_s(dim, 64, _TRUNCATE, L"%d × %d px", (int)zw, (int)zh);
            fz_draw_text_w(g, dim, x, y + fs * 0.55f, zw, zh * 0.4f, 13.0f, 0, fz_argb(200, 220, 230, 245), GpAlignCenter, GpAlignCenter, 1);

            // Grid 模式悬停拆分预览虚线
            if (!g_ce.work_layout.is_canvas && hov && g_ce.hover_splitter_idx < 0 && !g_ce.dragging_splitter) {
                GpPen* dash = NULL;
                if (GdipCreatePen1(fz_argb(230, 96, 205, 255), 2.5f, GpUnitPixel, &dash) == 0 && dash) {
                    GdipSetPenDashStyle(dash, GpDashDash);
                    if (g_ce.shift_vertical) {
                        GdipDrawLine(g, dash, (float)cur.x, y + 4, (float)cur.x, y + zh - 4);
                    } else {
                        GdipDrawLine(g, dash, x + 4, (float)cur.y, x + zw - 4, (float)cur.y);
                    }
                    GdipDeletePen(dash);
                }
            }
            // Canvas 模式选中缩放手柄
            if (g_ce.work_layout.is_canvas && sel) {
                fz_fill_round_rect(g, x + zw - 14, y + zh - 14, 12, 12, 3.0f, fz_argb(255, 255, 255, 255));
                fz_fill_round_rect(g, x + zw - 10, y + zh * 0.5f - 18, 8, 36, 4.0f, fz_argb(255, 255, 255, 255));
                fz_fill_round_rect(g, x + zw * 0.5f - 18, y + zh - 10, 36, 8, 4.0f, fz_argb(255, 255, 255, 255));
            }
        }

        // 高亮悬停的分割线
        if (!g_ce.work_layout.is_canvas && g_ce.hover_splitter_idx >= 0) {
            GpPen* sp_pen = NULL;
            if (GdipCreatePen1(fz_argb(255, 0, 180, 255), 5.0f, GpUnitPixel, &sp_pen) == 0 && sp_pen) {
                int acc = 0;
                if (g_ce.hover_splitter_vert) {
                    for (int c = 0; c <= g_ce.hover_splitter_idx; c++) acc += g_ce.work_layout.cols_pct[c];
                    float sx = (float)((W * acc) / 10000);
                    GdipDrawLine(g, sp_pen, sx, 0, sx, (float)H);
                } else {
                    for (int r = 0; r <= g_ce.hover_splitter_idx; r++) acc += g_ce.work_layout.rows_pct[r];
                    float sy = (float)((H * acc) / 10000);
                    GdipDrawLine(g, sp_pen, 0, sy, (float)W, sy);
                }
                GdipDeletePen(sp_pen);
            }
        }

        // 底部简洁操作提示条
        const WCHAR* tip = g_ce.work_layout.is_canvas
            ? fz_tr(S_CANVAS_TIP_CANVAS)
            : fz_tr(S_CANVAS_TIP_GRID);
        fz_fill_round_rect(g, (float)W * 0.5f - 430, (float)H - 46, 860, 34, 17, fz_argb(210, 20, 24, 30));
        fz_draw_text_w(g, tip, (float)W * 0.5f - 430, (float)H - 46, 860, 34, 12.5f, 0, fz_argb(240, 235, 240, 250), GpAlignCenter, GpAlignCenter, 1);

        GdipDeleteGraphics(g);
    }

    BitBlt(hdc_out, 0, 0, W, H, hdc_mem, 0, 0, SRCCOPY);
    SelectObject(hdc_mem, old_bm);
    DeleteObject(hbm);
    DeleteDC(hdc_mem);
}

static void save_toolbar_fields(void) {
    WCHAR buf[128];
    GetWindowTextW(g_ce.ed_name, buf, 128);
    if (buf[0]) fz_wide_to_utf8(buf, g_ce.work_layout.name, sizeof(g_ce.work_layout.name));
    if (g_ce.chk_space) g_ce.work_layout.show_spacing = (SendMessageW(g_ce.chk_space, BM_GETCHECK, 0, 0) == BST_CHECKED) ? 1 : 0;
    if (g_ce.ed_space) { GetWindowTextW(g_ce.ed_space, buf, 32); g_ce.work_layout.spacing = _wtoi(buf); }
    if (g_ce.ed_sens) { GetWindowTextW(g_ce.ed_sens, buf, 32); g_ce.work_layout.sensitivity_radius = _wtoi(buf); }
}

static LRESULT CALLBACK toolbar_wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_COMMAND: {
            int id = LOWORD(wp);
            if (id == 4001) { // 保存并应用
                save_toolbar_fields();
                if (g_ce.custom_idx >= 0 && g_ce.custom_idx < g_fz.custom_count) {
                    g_fz.custom_layouts[g_ce.custom_idx] = g_ce.work_layout;
                    fz_apply_custom_to_monitor(g_ce.mon_idx, g_ce.work_layout.uuid, 0);
                }
                DestroyWindow(g_fz.hwnd_canvas_editor);
                fz_editor_refresh();
                return 0;
            } else if (id == 4002) { // 取消
                DestroyWindow(g_fz.hwnd_canvas_editor);
                return 0;
            } else if (id == 4003) { // 撤销
                ce_undo();
                return 0;
            } else if (id == 4004) { // 重做
                ce_redo();
                return 0;
            } else if (id == 4005) { // 合并选中区域（Grid）
                if (g_ce.selected_count >= 2) {
                    ce_push_undo();
                    if (!fz_grid_merge(&g_ce.work_layout, g_ce.selected_ids, g_ce.selected_count)) {
                        MessageBoxW(hwnd, fz_tr(S_MERGE_FAIL_MSG), fz_tr(S_MERGE_FAIL_TITLE), MB_OK | MB_ICONINFORMATION);
                        g_ce.undo_count--;
                    } else {
                        g_ce.selected_count = 0;
                    }
                    InvalidateRect(g_fz.hwnd_canvas_editor, NULL, FALSE);
                }
                return 0;
            } else if (id == 4006) { // 添加区域（Canvas）
                if (g_ce.work_layout.is_canvas && g_ce.work_layout.canvas_zone_count < FZ_MAX_ZONES) {
                    ce_push_undo();
                    int off = (g_ce.work_layout.canvas_zone_count % 8) * 40;
                    g_ce.work_layout.canvas_zones[g_ce.work_layout.canvas_zone_count] = (FzCanvasZone){ 120 + off, 120 + off, 480, 360 };
                    g_ce.canvas_sel = g_ce.work_layout.canvas_zone_count++;
                    InvalidateRect(g_fz.hwnd_canvas_editor, NULL, FALSE);
                }
                return 0;
            } else if (id == 4007) { // 显示间距开关
                save_toolbar_fields();
                InvalidateRect(g_fz.hwnd_canvas_editor, NULL, FALSE);
                return 0;
            } else if (id == 4008 || id == 4009) {
                if (HIWORD(wp) == EN_CHANGE) {
                    save_toolbar_fields();
                    InvalidateRect(g_fz.hwnd_canvas_editor, NULL, FALSE);
                }
                return 0;
            }
            break;
        }
        case WM_CLOSE:
            DestroyWindow(g_fz.hwnd_canvas_editor);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static LRESULT CALLBACK canvas_wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            render_canvas_editor(hwnd, hdc);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_KEYDOWN:
            if (wp == VK_ESCAPE) { DestroyWindow(hwnd); return 0; }
            if (wp == VK_SHIFT) { g_ce.shift_vertical = 1; InvalidateRect(hwnd, NULL, FALSE); }
            if (wp == 'Z' && (GetKeyState(VK_CONTROL) & 0x8000)) { ce_undo(); return 0; }
            if (wp == 'Y' && (GetKeyState(VK_CONTROL) & 0x8000)) { ce_redo(); return 0; }
            break;
        case WM_KEYUP:
            if (wp == VK_SHIFT) { g_ce.shift_vertical = 0; InvalidateRect(hwnd, NULL, FALSE); }
            break;
        case WM_MOUSEMOVE: {
            int x = (short)LOWORD(lp), y = (short)HIWORD(lp);
            RECT cr; GetClientRect(hwnd, &cr);
            int W = cr.right, H = cr.bottom;
            g_ce.shift_vertical = (GetKeyState(VK_SHIFT) & 0x8000) != 0;

            if (g_ce.dragging_splitter) {
                int cur = g_ce.hover_splitter_vert ? x : y;
                int total_px = g_ce.hover_splitter_vert ? W : H;
                if (total_px > 0) {
                    int delta_px = cur - g_ce.drag_start_pos;
                    int delta_pct = (delta_px * 10000) / total_px;
                    if (delta_pct != 0) {
                        fz_grid_resize_splitter(&g_ce.work_layout, g_ce.hover_splitter_vert, g_ce.hover_splitter_idx, delta_pct);
                        g_ce.drag_start_pos = cur;
                        InvalidateRect(hwnd, NULL, FALSE);
                    }
                }
                return 0;
            }
            if (g_ce.work_layout.is_canvas && g_ce.canvas_drag_mode > 0 && g_ce.canvas_sel >= 0) {
                int dx = ((x - g_ce.canvas_drag_start.x) * g_ce.work_layout.ref_width) / (W > 0 ? W : 1);
                int dy = ((y - g_ce.canvas_drag_start.y) * g_ce.work_layout.ref_height) / (H > 0 ? H : 1);
                FzCanvasZone* z = &g_ce.work_layout.canvas_zones[g_ce.canvas_sel];
                *z = g_ce.canvas_orig_zone;
                if (g_ce.canvas_drag_mode == 1) {
                    z->x += dx; z->y += dy;
                    if (z->x < 0) z->x = 0;
                    if (z->y < 0) z->y = 0;
                    if (z->x + z->width > g_ce.work_layout.ref_width) z->x = g_ce.work_layout.ref_width - z->width;
                    if (z->y + z->height > g_ce.work_layout.ref_height) z->y = g_ce.work_layout.ref_height - z->height;
                } else {
                    if (g_ce.canvas_drag_mode == 2 || g_ce.canvas_drag_mode == 4) z->width += dx;
                    if (g_ce.canvas_drag_mode == 3 || g_ce.canvas_drag_mode == 4) z->height += dy;
                    if (z->width < 80) z->width = 80;
                    if (z->height < 80) z->height = 80;
                }
                InvalidateRect(hwnd, NULL, FALSE);
                return 0;
            }

            int vert = -1;
            int sp_idx = ce_hit_splitter(x, y, W, H, &vert);
            g_ce.hover_splitter_idx = sp_idx;
            g_ce.hover_splitter_vert = vert;
            if (sp_idx >= 0) {
                SetCursor(LoadCursorW(NULL, vert ? IDC_SIZEWE : IDC_SIZENS));
            } else {
                SetCursor(LoadCursorW(NULL, IDC_ARROW));
            }

            FzRect zones[FZ_MAX_ZONES]; int zc = 0;
            ce_get_zones_local(zones, &zc);
            g_ce.hover_zone = fz_hit_test_zones(zones, zc, x, y, 0, 0, 0);
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        case WM_LBUTTONDOWN: {
            int x = (short)LOWORD(lp), y = (short)HIWORD(lp);
            RECT cr; GetClientRect(hwnd, &cr);
            int W = cr.right, H = cr.bottom;
            SetFocus(hwnd);

            if (!g_ce.work_layout.is_canvas) {
                int vert = -1;
                int sp_idx = ce_hit_splitter(x, y, W, H, &vert);
                if (sp_idx >= 0) {
                    ce_push_undo();
                    g_ce.dragging_splitter = 1;
                    g_ce.hover_splitter_idx = sp_idx;
                    g_ce.hover_splitter_vert = vert;
                    g_ce.drag_start_pos = vert ? x : y;
                    SetCapture(hwnd);
                    return 0;
                }
                FzRect zones[FZ_MAX_ZONES]; int zc = 0;
                ce_get_zones_local(zones, &zc);
                int hit = fz_hit_test_zones(zones, zc, x, y, 0, 0, 0);
                if (hit >= 0) {
                    if (GetKeyState(VK_CONTROL) & 0x8000) {
                        ce_toggle_sel(hit);
                    } else {
                        int vertical = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
                        FzRect zr = zones[hit];
                        int ratio = 50;
                        if (vertical && zr.right > zr.left) ratio = ((x - zr.left) * 100) / (zr.right - zr.left);
                        else if (!vertical && zr.bottom > zr.top) ratio = ((y - zr.top) * 100) / (zr.bottom - zr.top);
                        ce_push_undo();
                        if (!fz_grid_split(&g_ce.work_layout, hit, vertical, ratio)) {
                            g_ce.undo_count--;
                        }
                        g_ce.selected_count = 0;
                    }
                    InvalidateRect(hwnd, NULL, FALSE);
                }
            } else {
                FzRect zones[FZ_MAX_ZONES]; int zc = 0;
                ce_get_zones_local(zones, &zc);
                int hit = fz_hit_test_zones(zones, zc, x, y, 0, 0, 0);
                g_ce.canvas_sel = hit;
                if (hit >= 0 && hit < g_ce.work_layout.canvas_zone_count) {
                    FzRect zr = zones[hit];
                    ce_push_undo();
                    g_ce.canvas_drag_start = (POINT){ x, y };
                    g_ce.canvas_orig_zone = g_ce.work_layout.canvas_zones[hit];
                    int near_r = (zr.right - x) < 18;
                    int near_b = (zr.bottom - y) < 18;
                    if (near_r && near_b) g_ce.canvas_drag_mode = 4;
                    else if (near_r) g_ce.canvas_drag_mode = 2;
                    else if (near_b) g_ce.canvas_drag_mode = 3;
                    else g_ce.canvas_drag_mode = 1;
                    SetCapture(hwnd);
                }
                InvalidateRect(hwnd, NULL, FALSE);
            }
            return 0;
        }
        case WM_LBUTTONUP:
            if (g_ce.dragging_splitter) {
                g_ce.dragging_splitter = 0;
                ReleaseCapture();
            }
            if (g_ce.canvas_drag_mode > 0) {
                g_ce.canvas_drag_mode = 0;
                ReleaseCapture();
            }
            return 0;
        case WM_RBUTTONUP: {
            int x = (short)LOWORD(lp), y = (short)HIWORD(lp);
            FzRect zones[FZ_MAX_ZONES]; int zc = 0;
            ce_get_zones_local(zones, &zc);
            int hit = fz_hit_test_zones(zones, zc, x, y, 0, 0, 0);
            if (hit >= 0) {
                if (!g_ce.work_layout.is_canvas) {
                    if (fz_grid_zone_count(&g_ce.work_layout) > 1) {
                        ce_push_undo();
                        if (!fz_grid_delete(&g_ce.work_layout, hit)) g_ce.undo_count--;
                        g_ce.selected_count = 0;
                        InvalidateRect(hwnd, NULL, FALSE);
                    }
                } else {
                    g_ce.canvas_sel = hit;
                    HMENU m = CreatePopupMenu();
                    AppendMenuW(m, MF_STRING, 5001, fz_tr(S_CANVAS_CTX_DUP));
                    AppendMenuW(m, MF_STRING, 5002, fz_tr(S_CANVAS_CTX_DEL));
                    POINT pt = { x, y }; ClientToScreen(hwnd, &pt);
                    int cmd = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, NULL);
                    DestroyMenu(m);
                    if (cmd == 5001 && g_ce.work_layout.canvas_zone_count < FZ_MAX_ZONES) {
                        ce_push_undo();
                        FzCanvasZone z = g_ce.work_layout.canvas_zones[hit];
                        z.x += 32; z.y += 32;
                        g_ce.work_layout.canvas_zones[g_ce.work_layout.canvas_zone_count++] = z;
                        InvalidateRect(hwnd, NULL, FALSE);
                    } else if (cmd == 5002 && g_ce.work_layout.canvas_zone_count > 1) {
                        ce_push_undo();
                        for (int j = hit; j < g_ce.work_layout.canvas_zone_count - 1; j++)
                            g_ce.work_layout.canvas_zones[j] = g_ce.work_layout.canvas_zones[j + 1];
                        g_ce.work_layout.canvas_zone_count--;
                        g_ce.canvas_sel = -1;
                        InvalidateRect(hwnd, NULL, FALSE);
                    }
                }
            }
            return 0;
        }
        case WM_DESTROY:
            if (g_ce.hwnd_tb && IsWindow(g_ce.hwnd_tb)) {
                DestroyWindow(g_ce.hwnd_tb);
                g_ce.hwnd_tb = NULL;
            }
            g_fz.hwnd_canvas_editor = NULL;
            if (g_fz.hwnd_editor && IsWindow(g_fz.hwnd_editor)) {
                fz_overlay_show_monitor_highlight(g_fz.selected_monitor);
                fz_overlay_show_editor_preview(g_fz.selected_monitor);
            }
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

void fz_canvas_editor_open(int custom_idx, int mon_idx) {
    if (custom_idx < 0 || custom_idx >= g_fz.custom_count) return;
    if (mon_idx < 0 || mon_idx >= g_fz.monitor_count) mon_idx = 0;
    if (g_fz.hwnd_canvas_editor && IsWindow(g_fz.hwnd_canvas_editor)) DestroyWindow(g_fz.hwnd_canvas_editor);

    memset(&g_ce, 0, sizeof(g_ce));
    g_ce.custom_idx = custom_idx;
    g_ce.mon_idx = mon_idx;
    g_ce.work_layout = g_fz.custom_layouts[custom_idx];
    g_ce.hover_zone = -1;
    g_ce.hover_splitter_idx = -1;
    g_ce.canvas_sel = -1;

    WNDCLASSEXW wc = {0};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = canvas_wndproc;
    wc.hInstance = g_fz.hinst;
    wc.lpszClassName = L"BloodFancyZones_CanvasEd";
    RegisterClassExW(&wc);

    WNDCLASSEXW twc = {0};
    twc.cbSize = sizeof(twc);
    twc.lpfnWndProc = toolbar_wndproc;
    twc.hInstance = g_fz.hinst;
    twc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    twc.lpszClassName = L"BloodFancyZones_CanvasTB";
    RegisterClassExW(&twc);

    FzMonitor* m = &g_fz.monitors[mon_idx];
    int W = m->work.right - m->work.left;
    int H = m->work.bottom - m->work.top;

    fz_overlay_hide_editor_preview();
    fz_overlay_hide_monitor_highlight();
    g_fz.hwnd_canvas_editor = CreateWindowExW(
        WS_EX_TOPMOST, L"BloodFancyZones_CanvasEd", fz_tr(S_CANVAS_WIN_TITLE),
        WS_POPUP | WS_VISIBLE, m->work.left, m->work.top, W, H, NULL, NULL, g_fz.hinst, NULL);

    // 居中浮动控制工具栏
    int tw = g_ce.work_layout.is_canvas ? 680 : 790;
    int th = 86;
    int tx = m->work.left + (W - tw) / 2;
    int ty = m->work.top + 32;
    g_ce.hwnd_tb = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW, L"BloodFancyZones_CanvasTB", fz_tr(S_CANVAS_TB_TITLE),
        WS_POPUP | WS_CAPTION | WS_VISIBLE, tx, ty, tw, th, g_fz.hwnd_canvas_editor, NULL, g_fz.hinst, NULL);

    HFONT hf = CreateFontW(-13, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Microsoft YaHei UI");
    WCHAR wname[128], buf[32];
    fz_utf8_to_wide(g_ce.work_layout.name, wname, 128);

    HWND l1 = CreateWindowW(L"STATIC", fz_tr(S_TB_NAME), WS_CHILD | WS_VISIBLE, 12, 16, 46, 22, g_ce.hwnd_tb, NULL, g_fz.hinst, NULL);
    g_ce.ed_name = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", wname, WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 58, 12, 148, 26, g_ce.hwnd_tb, NULL, g_fz.hinst, NULL);

    int ox = 216;
    HWND b_add = NULL, b_merge = NULL;
    if (!g_ce.work_layout.is_canvas) {
        g_ce.chk_space = CreateWindowW(L"BUTTON", fz_tr(S_TB_SPACING), WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, ox, 14, 62, 22, g_ce.hwnd_tb, (HMENU)4007, g_fz.hinst, NULL);
        SendMessageW(g_ce.chk_space, BM_SETCHECK, g_ce.work_layout.show_spacing ? BST_CHECKED : BST_UNCHECKED, 0);
        _snwprintf_s(buf, 32, _TRUNCATE, L"%d", g_ce.work_layout.spacing);
        g_ce.ed_space = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", buf, WS_CHILD | WS_VISIBLE, ox + 62, 12, 46, 26, g_ce.hwnd_tb, (HMENU)4008, g_fz.hinst, NULL);
        ox += 118;
        b_merge = CreateWindowW(L"BUTTON", fz_tr(S_TB_MERGE), WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, ox, 11, 78, 28, g_ce.hwnd_tb, (HMENU)4005, g_fz.hinst, NULL);
        ox += 86;
    } else {
        b_add = CreateWindowW(L"BUTTON", fz_tr(S_TB_ADD_ZONE), WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, ox, 11, 92, 28, g_ce.hwnd_tb, (HMENU)4006, g_fz.hinst, NULL);
        ox += 102;
    }

    HWND b_un = CreateWindowW(L"BUTTON", fz_tr(S_TB_UNDO), WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, ox, 11, 56, 28, g_ce.hwnd_tb, (HMENU)4003, g_fz.hinst, NULL);
    HWND b_re = CreateWindowW(L"BUTTON", fz_tr(S_TB_REDO), WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, ox + 62, 11, 56, 28, g_ce.hwnd_tb, (HMENU)4004, g_fz.hinst, NULL);
    HWND b_sv = CreateWindowW(L"BUTTON", fz_tr(S_BTN_SAVE_APPLY), WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON, ox + 126, 11, 106, 28, g_ce.hwnd_tb, (HMENU)4001, g_fz.hinst, NULL);
    HWND b_cc = CreateWindowW(L"BUTTON", fz_tr(S_BTN_CANCEL), WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, ox + 238, 11, 64, 28, g_ce.hwnd_tb, (HMENU)4002, g_fz.hinst, NULL);

    HWND ctrls[] = { l1, g_ce.ed_name, g_ce.chk_space, g_ce.ed_space, b_merge, b_add, b_un, b_re, b_sv, b_cc };
    for (int i = 0; i < 10; i++) if (ctrls[i]) SendMessageW(ctrls[i], WM_SETFONT, (WPARAM)hf, TRUE);
    SetForegroundWindow(g_fz.hwnd_canvas_editor);
}
