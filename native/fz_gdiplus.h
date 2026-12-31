#ifndef FZ_GDIPLUS_H
#define FZ_GDIPLUS_H

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>

// 纯 C11 GDI+ Flat API 声明（零 C++ 依赖、零额外体积，调用系统内置 gdiplus.dll）
#ifdef __cplusplus
extern "C" {
#endif

typedef int GpStatus;
typedef DWORD ARGB;
typedef void GpGraphics;
typedef void GpSolidFill;
typedef void GpBrush;
typedef void GpPen;
typedef void GpPath;
typedef void GpFontFamily;
typedef void GpFont;
typedef void GpStringFormat;

typedef struct {
    UINT32 GdiplusVersion;
    void* DebugEventCallback;
    BOOL SuppressBackgroundThread;
    BOOL SuppressExternalCodecs;
} GdiplusStartupInputC;

typedef struct {
    float X;
    float Y;
    float Width;
    float Height;
} GpRectF;

typedef struct {
    float X;
    float Y;
} GpPointF;

enum {
    GpUnitWorld = 0,
    GpUnitDisplay = 1,
    GpUnitPixel = 2,
    GpSmoothingAntiAlias = 4,
    GpTextHintClearTypeGridFit = 5,
    GpTextHintAntiAliasGridFit = 3,
    GpTextHintAntiAlias = 4,
    GpFontStyleRegular = 0,
    GpFontStyleBold = 1,
    GpAlignNear = 0,
    GpAlignCenter = 1,
    GpAlignFar = 2,
    GpDashSolid = 0,
    GpDashDash = 1,
    GpFillAlternate = 0,
    GpStringFormatFlagsNoWrap = 0x00001000,
    GpTrimEllipsisCharacter = 3
};

__declspec(dllimport) GpStatus __stdcall GdiplusStartup(ULONG_PTR* token, const GdiplusStartupInputC* input, void* output);
__declspec(dllimport) void __stdcall GdiplusShutdown(ULONG_PTR token);

__declspec(dllimport) GpStatus __stdcall GdipCreateFromHDC(HDC hdc, GpGraphics** graphics);
__declspec(dllimport) GpStatus __stdcall GdipDeleteGraphics(GpGraphics* graphics);
__declspec(dllimport) GpStatus __stdcall GdipSetSmoothingMode(GpGraphics* graphics, int mode);
__declspec(dllimport) GpStatus __stdcall GdipSetTextRenderingHint(GpGraphics* graphics, int mode);
__declspec(dllimport) GpStatus __stdcall GdipGraphicsClear(GpGraphics* graphics, ARGB color);
__declspec(dllimport) GpStatus __stdcall GdipSetClipRect(GpGraphics* graphics, float x, float y, float w, float h, int combineMode);
__declspec(dllimport) GpStatus __stdcall GdipResetClip(GpGraphics* graphics);

__declspec(dllimport) GpStatus __stdcall GdipCreateSolidFill(ARGB color, GpSolidFill** brush);
__declspec(dllimport) GpStatus __stdcall GdipDeleteBrush(GpBrush* brush);
__declspec(dllimport) GpStatus __stdcall GdipCreatePen1(ARGB color, float width, int unit, GpPen** pen);
__declspec(dllimport) GpStatus __stdcall GdipDeletePen(GpPen* pen);
__declspec(dllimport) GpStatus __stdcall GdipSetPenDashStyle(GpPen* pen, int dashStyle);

__declspec(dllimport) GpStatus __stdcall GdipCreatePath(int brushMode, GpPath** path);
__declspec(dllimport) GpStatus __stdcall GdipDeletePath(GpPath* path);
__declspec(dllimport) GpStatus __stdcall GdipAddPathArc(GpPath* path, float x, float y, float width, float height, float startAngle, float sweepAngle);
__declspec(dllimport) GpStatus __stdcall GdipClosePathFigure(GpPath* path);
__declspec(dllimport) GpStatus __stdcall GdipAddPathLine(GpPath* path, float x1, float y1, float x2, float y2);
__declspec(dllimport) GpStatus __stdcall GdipAddPathPolygon(GpPath* path, const GpPointF* points, int count);
__declspec(dllimport) GpStatus __stdcall GdipAddPathEllipse(GpPath* path, float x, float y, float width, float height);

__declspec(dllimport) GpStatus __stdcall GdipFillPath(GpGraphics* graphics, GpBrush* brush, GpPath* path);
__declspec(dllimport) GpStatus __stdcall GdipDrawPath(GpGraphics* graphics, GpPen* pen, GpPath* path);
__declspec(dllimport) GpStatus __stdcall GdipFillRectangle(GpGraphics* graphics, GpBrush* brush, float x, float y, float width, float height);
__declspec(dllimport) GpStatus __stdcall GdipDrawRectangle(GpGraphics* graphics, GpPen* pen, float x, float y, float width, float height);
__declspec(dllimport) GpStatus __stdcall GdipDrawLine(GpGraphics* graphics, GpPen* pen, float x1, float y1, float x2, float y2);
__declspec(dllimport) GpStatus __stdcall GdipFillEllipse(GpGraphics* graphics, GpBrush* brush, float x, float y, float width, float height);
__declspec(dllimport) GpStatus __stdcall GdipDrawEllipse(GpGraphics* graphics, GpPen* pen, float x, float y, float width, float height);

__declspec(dllimport) GpStatus __stdcall GdipCreateFontFamilyFromName(const WCHAR* name, void* fontCollection, GpFontFamily** fontFamily);
__declspec(dllimport) GpStatus __stdcall GdipDeleteFontFamily(GpFontFamily* fontFamily);
__declspec(dllimport) GpStatus __stdcall GdipCreateFont(const GpFontFamily* fontFamily, float emSize, int style, int unit, GpFont** font);
__declspec(dllimport) GpStatus __stdcall GdipDeleteFont(GpFont* font);

__declspec(dllimport) GpStatus __stdcall GdipCreateStringFormat(int formatAttributes, LANGID language, GpStringFormat** format);
__declspec(dllimport) GpStatus __stdcall GdipDeleteStringFormat(GpStringFormat* format);
__declspec(dllimport) GpStatus __stdcall GdipSetStringFormatAlign(GpStringFormat* format, int align);
__declspec(dllimport) GpStatus __stdcall GdipSetStringFormatLineAlign(GpStringFormat* format, int align);
__declspec(dllimport) GpStatus __stdcall GdipSetStringFormatFlags(GpStringFormat* format, int flags);
__declspec(dllimport) GpStatus __stdcall GdipSetStringFormatTrimming(GpStringFormat* format, int trimming);

__declspec(dllimport) GpStatus __stdcall GdipDrawString(GpGraphics* graphics, const WCHAR* str, int length, const GpFont* font, const GpRectF* layoutRect, const GpStringFormat* format, const GpBrush* brush);
__declspec(dllimport) GpStatus __stdcall GdipMeasureString(GpGraphics* graphics, const WCHAR* str, int length, const GpFont* font, const GpRectF* layoutRect, const GpStringFormat* format, GpRectF* boundingBox, int* codepointsFitted, int* linesFilled);

static inline ARGB fz_argb(uint8_t a, uint8_t r, uint8_t g, uint8_t b) {
    return ((ARGB)a << 24) | ((ARGB)r << 16) | ((ARGB)g << 8) | (ARGB)b;
}

static inline ARGB fz_rgb_a(uint32_t rgb, uint8_t a) {
    return ((ARGB)a << 24) | (rgb & 0x00FFFFFFu);
}

static inline GpPath* fz_make_round_rect(float x, float y, float w, float h, float r) {
    GpPath* p = NULL;
    if (w < 1.0f) w = 1.0f;
    if (h < 1.0f) h = 1.0f;
    float max_r = (w < h ? w : h) * 0.5f;
    if (r > max_r) r = max_r;
    if (r < 0.0f) r = 0.0f;
    if (GdipCreatePath(GpFillAlternate, &p) != 0 || !p) return NULL;
    if (r < 0.5f) {
        GdipAddPathLine(p, x, y, x + w, y);
        GdipAddPathLine(p, x + w, y, x + w, y + h);
        GdipAddPathLine(p, x + w, y + h, x, y + h);
        GdipClosePathFigure(p);
        return p;
    }
    float d = r * 2.0f;
    GdipAddPathArc(p, x, y, d, d, 180.0f, 90.0f);
    GdipAddPathArc(p, x + w - d, y, d, d, 270.0f, 90.0f);
    GdipAddPathArc(p, x + w - d, y + h - d, d, d, 0.0f, 90.0f);
    GdipAddPathArc(p, x, y + h - d, d, d, 90.0f, 90.0f);
    GdipClosePathFigure(p);
    return p;
}

static inline void fz_fill_round_rect(GpGraphics* g, float x, float y, float w, float h, float r, ARGB col) {
    GpPath* p = fz_make_round_rect(x, y, w, h, r);
    if (!p) return;
    GpSolidFill* br = NULL;
    if (GdipCreateSolidFill(col, &br) == 0 && br) {
        GdipFillPath(g, br, p);
        GdipDeleteBrush(br);
    }
    GdipDeletePath(p);
}

static inline void fz_stroke_round_rect(GpGraphics* g, float x, float y, float w, float h, float r, ARGB col, float stroke_w) {
    GpPath* p = fz_make_round_rect(x, y, w, h, r);
    if (!p) return;
    GpPen* pen = NULL;
    if (GdipCreatePen1(col, stroke_w, GpUnitPixel, &pen) == 0 && pen) {
        GdipDrawPath(g, pen, p);
        GdipDeletePen(pen);
    }
    GdipDeletePath(p);
}

static inline void fz_draw_text_w(GpGraphics* g, const WCHAR* text, float x, float y, float w, float h,
                                  float size_px, int bold, ARGB col, int h_align, int v_align, int no_wrap) {
    if (!text || !text[0]) return;
    GpFontFamily* fam = NULL;
    if (GdipCreateFontFamilyFromName(L"Microsoft YaHei UI", NULL, &fam) != 0 || !fam) {
        if (GdipCreateFontFamilyFromName(L"Segoe UI", NULL, &fam) != 0 || !fam) return;
    }
    GpFont* font = NULL;
    if (GdipCreateFont(fam, size_px, bold ? GpFontStyleBold : GpFontStyleRegular, GpUnitPixel, &font) != 0 || !font) {
        GdipDeleteFontFamily(fam);
        return;
    }
    GpStringFormat* fmt = NULL;
    GdipCreateStringFormat(0, 0, &fmt);
    if (fmt) {
        GdipSetStringFormatAlign(fmt, h_align);
        GdipSetStringFormatLineAlign(fmt, v_align);
        GdipSetStringFormatTrimming(fmt, GpTrimEllipsisCharacter);
        if (no_wrap) GdipSetStringFormatFlags(fmt, GpStringFormatFlagsNoWrap);
    }
    GpSolidFill* br = NULL;
    if (GdipCreateSolidFill(col, &br) == 0 && br) {
        GpRectF rc = { x, y, w, h };
        GdipDrawString(g, text, -1, font, &rc, fmt, br);
        GdipDeleteBrush(br);
    }
    if (fmt) GdipDeleteStringFormat(fmt);
    GdipDeleteFont(font);
    GdipDeleteFontFamily(fam);
}

#ifdef __cplusplus
}
#endif

#endif // FZ_GDIPLUS_H
