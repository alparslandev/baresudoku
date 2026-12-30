#include "app.h"
#include "Scenes.h"

IDWriteFactory *dwrite;
static IDWriteGdiInterop *gdiInterop;
static IDWriteRenderingParams *renderingParams;
IWICImagingFactory *wic;
static IDWriteTypography *tabular;
static ULONG_PTR gdiplusToken;
static const wchar_t *fontFamily = L"Segoe UI";
static float fontAscent = 0.9f, fontCapHeight = 0.7f;
Canvas screenCanvas;
Canvas *canvas;
static GpSolidFill *solid;

struct FormatEntry {
    float size;
    int style;
    IDWriteTextFormat *format;
};
static FormatEntry formats[64];
static int formatNext;

uint32_t withAlpha(uint32_t argb, float alpha) {
    return (argb & 0xFFFFFF) | ((uint32_t)(alpha * 255 + 0.5f) << 24);
}

static void loadFontMetrics() {
    IDWriteFontCollection *fonts = NULL;
    if (dwrite->GetSystemFontCollection(&fonts, FALSE) != S_OK) return;
    UINT32 index = 0;
    BOOL exists = FALSE;
    fonts->FindFamilyName(fontFamily, &index, &exists);
    IDWriteFontFamily *family = NULL;
    IDWriteFont *font = NULL;
    if (exists && fonts->GetFontFamily(index, &family) == S_OK && family->GetFirstMatchingFont(DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STRETCH_NORMAL, DWRITE_FONT_STYLE_NORMAL, &font) == S_OK) {
        DWRITE_FONT_METRICS m;
        font->GetMetrics(&m);
        fontAscent = (float)m.ascent / m.designUnitsPerEm;
        fontCapHeight = (float)m.capHeight / m.designUnitsPerEm;
    }
    if (font) font->Release();
    if (family) family->Release();
    fonts->Release();
}

uint32_t shadeToward(uint32_t color, uint32_t target, float amount) {
    uint32_t out = 0xFF000000;
    for (int shift = 0; shift <= 16; shift += 8) {
        float from = (float)((color >> shift) & 255), to = (float)((target >> shift) & 255);
        out |= (uint32_t)lroundf(from + (to - from) * amount) << shift;
    }
    return out;
}

static IDWriteTextFormat *formatOf(float size, int style) {
    float key = roundf(size * 4) / 4;
    if (key < 1) key = 1;
    for (int i = 0; i < 64; i++) if (formats[i].format && formats[i].size == key && formats[i].style == style) return formats[i].format;
    FormatEntry *e = &formats[formatNext];
    formatNext = (formatNext + 1) % 64;
    if (e->format) e->format->Release();
    e->format = NULL;
    dwrite->CreateTextFormat(fontFamily, NULL, style == 1 ? DWRITE_FONT_WEIGHT_BOLD : style == 3 ? DWRITE_FONT_WEIGHT_SEMI_BOLD : DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, key, L"", &e->format);
    if (e->format) e->format->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
    if (e->format && rightToLeft()) e->format->SetReadingDirection(DWRITE_READING_DIRECTION_RIGHT_TO_LEFT);
    e->size = key;
    e->style = style;
    return e->format;
}

static IDWriteTextLayout *layoutOf(const wchar_t *s, float size, int style) {
    IDWriteTextFormat *f = formatOf(size, style);
    IDWriteTextLayout *l = NULL;
    UINT32 len = (UINT32)wcslen(s);
    if (!f || dwrite->CreateTextLayout(s, len, f, 100000.f, 100000.f, &l) != S_OK) return NULL;
    if (style == 2 && tabular) {
        DWRITE_TEXT_RANGE range = {0, len};
        l->SetTypography(tabular, range);
    }
    return l;
}

float textWidth(const wchar_t *s, float size, int style) {
    IDWriteTextLayout *l = layoutOf(s, size, style);
    if (!l) return 0;
    DWRITE_TEXT_METRICS m;
    l->GetMetrics(&m);
    l->Release();
    return m.widthIncludingTrailingWhitespace;
}

float fit(const wchar_t *s, float size, float maxWidth) {
    float w = textWidth(s, size, 0);
    return w > maxWidth ? size * maxWidth / w : size;
}

static void canvasRelease(Canvas *c) {
    if (c->graphics) GdipDeleteGraphics(c->graphics);
    if (c->bitmap) GdipDisposeImage(c->bitmap);
    c->graphics = NULL;
    c->bitmap = NULL;
}

void canvasFree(Canvas *c) {
    canvasRelease(c);
    if (c->target) c->target->Release();
    memset(c, 0, sizeof *c);
}

bool canvasOpen(Canvas *c, UINT width, UINT height, float scale) {
    if (width < 1) width = 1;
    if (height < 1) height = 1;
    if (!c->target) {
        if (gdiInterop->CreateBitmapRenderTarget(NULL, width, height, &c->target) != S_OK) return false;
        c->width = width;
        c->height = height;
    } else if (c->width != width || c->height != height) {
        canvasRelease(c);
        if (c->target->Resize(width, height) != S_OK) return false;
        c->width = width;
        c->height = height;
    }
    if (c->scale != scale) canvasRelease(c);
    c->scale = scale;
    c->target->SetPixelsPerDip(scale);
    if (c->graphics) return true;
    c->dc = c->target->GetMemoryDC();
    DIBSECTION section;
    if (GetObjectW(GetCurrentObject(c->dc, OBJ_BITMAP), sizeof section, &section) != sizeof section || !section.dsBm.bmBits) return false;
    c->stride = section.dsBm.bmWidthBytes;
    c->bits = (uint8_t *)section.dsBm.bmBits;
    uint8_t *scan0 = c->bits;
    int stride = c->stride;
    uint32_t firstPixel = *(uint32_t *)c->bits;
    SetPixelV(c->dc, 0, 0, RGB(1, 2, 3));
    GdiFlush();
    bool topDown = (*(uint32_t *)c->bits & 0xFFFFFF) == 0x010203;
    SetPixelV(c->dc, 0, 0, RGB((firstPixel >> 16) & 255, (firstPixel >> 8) & 255, firstPixel & 255));
    if (!topDown) {
        scan0 += (size_t)(height - 1) * (size_t)stride;
        stride = -stride;
    }
    if (GdipCreateBitmapFromScan0((INT)width, (INT)height, stride, PixelFormat32bppRGB, scan0, &c->bitmap) != Ok) return false;
    if (GdipGetImageGraphicsContext(c->bitmap, &c->graphics) != Ok) return false;
    GdipSetSmoothingMode(c->graphics, SmoothingModeAntiAlias8x8);
    GdipSetPixelOffsetMode(c->graphics, PixelOffsetModeHalf);
    GdipSetCompositingQuality(c->graphics, CompositingQualityHighSpeed);
    GdipScaleWorldTransform(c->graphics, scale, scale, MatrixOrderPrepend);
    return true;
}

static GpSolidFill *fillOf(uint32_t argb) {
    GdipSetSolidFillColor(solid, (ARGB)argb);
    return solid;
}

static uint32_t blendOver(uint32_t top, uint32_t bottom) {
    float a = (top >> 24) / 255.f;
    uint32_t out = 0xFF000000;
    for (int shift = 0; shift <= 16; shift += 8) {
        float t = (top >> shift) & 255, b = (bottom >> shift) & 255;
        out |= (uint32_t)lroundf(t * a + b * (1 - a)) << shift;
    }
    return out;
}

class GlyphPainter : public IDWriteTextRenderer {
public:
    COLORREF color;
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **out) {
        if (riid == __uuidof(IUnknown) || riid == __uuidof(IDWriteTextRenderer) || riid == __uuidof(IDWritePixelSnapping)) {
            *out = this;
            return S_OK;
        }
        *out = NULL;
        return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() { return 1; }
    ULONG STDMETHODCALLTYPE Release() { return 1; }
    HRESULT STDMETHODCALLTYPE IsPixelSnappingDisabled(void *, BOOL *disabled) {
        *disabled = FALSE;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetCurrentTransform(void *, DWRITE_MATRIX *transform) {
        return canvas->target->GetCurrentTransform(transform);
    }
    HRESULT STDMETHODCALLTYPE GetPixelsPerDip(void *, FLOAT *pixels) {
        *pixels = canvas->target->GetPixelsPerDip();
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE DrawGlyphRun(void *, FLOAT x, FLOAT y, DWRITE_MEASURING_MODE mode, const DWRITE_GLYPH_RUN *run, const DWRITE_GLYPH_RUN_DESCRIPTION *, IUnknown *) {
        return canvas->target->DrawGlyphRun(x, y, mode, run, renderingParams, color, NULL);
    }
    HRESULT STDMETHODCALLTYPE DrawUnderline(void *, FLOAT, FLOAT, const DWRITE_UNDERLINE *, IUnknown *) { return S_OK; }
    HRESULT STDMETHODCALLTYPE DrawStrikethrough(void *, FLOAT, FLOAT, const DWRITE_STRIKETHROUGH *, IUnknown *) { return S_OK; }
    HRESULT STDMETHODCALLTYPE DrawInlineObject(void *, FLOAT, FLOAT, IDWriteInlineObject *, BOOL, BOOL, IUnknown *) { return S_OK; }
};
static GlyphPainter glyphPainter;
uint32_t textBackdrop;

void drawText(const wchar_t *s, float cx, float cy, float size, uint32_t color, int style) {
    if (!s[0]) return;
    IDWriteTextLayout *l = layoutOf(s, size, style);
    if (!l) return;
    DWRITE_TEXT_METRICS m;
    l->GetMetrics(&m);
    float key = roundf(size * 4) / 4;
    float top = cy - (fontAscent - fontCapHeight / 2) * key;
    uint32_t solidColor = (color >> 24) == 255 ? color : blendOver(color, textBackdrop);
    glyphPainter.color = RGB((solidColor >> 16) & 255, (solidColor >> 8) & 255, solidColor & 255);
    GdipFlush(canvas->graphics, FlushIntentionSync);
    l->Draw(NULL, &glyphPainter, cx - m.widthIncludingTrailingWhitespace / 2 - m.left, top);
    l->Release();
}

void fillAll(uint32_t color) {
    GdipGraphicsClear(canvas->graphics, (ARGB)color);
}

void fillArea(float l, float t, float r, float b, uint32_t color) {
    GdipFillRectangle(canvas->graphics, fillOf(color), l, t, r - l, b - t);
}

static void roundedPath(GpPath *path, float l, float t, float r, float b, float radius) {
    float d = radius * 2;
    GdipAddPathArc(path, l, t, d, d, 180, 90);
    GdipAddPathArc(path, r - d, t, d, d, 270, 90);
    GdipAddPathArc(path, r - d, b - d, d, d, 0, 90);
    GdipAddPathArc(path, l, b - d, d, d, 90, 90);
    GdipClosePathFigure(path);
}

void fillRect(float l, float t, float r, float b, uint32_t color, float radius) {
    if (r <= l || b <= t) return;
    float most = fminf(r - l, b - t) / 2;
    if (radius > most) radius = most;
    if (radius < 0.01f) {
        fillArea(l, t, r, b, color);
        return;
    }
    GpPath *path = NULL;
    if (GdipCreatePath(FillModeAlternate, &path) != Ok) return;
    roundedPath(path, l, t, r, b, radius);
    GdipFillPath(canvas->graphics, fillOf(color), path);
    GdipDeletePath(path);
}

void fillCircle(float cx, float cy, float r, uint32_t color) {
    GdipFillEllipse(canvas->graphics, fillOf(color), cx - r, cy - r, r * 2, r * 2);
}

static GpPen *penOf(uint32_t color, float width, bool round) {
    GpPen *pen = NULL;
    GdipCreatePen1((ARGB)color, width, UnitWorld, &pen);
    if (pen && round) {
        GdipSetPenLineCap197819(pen, LineCapRound, LineCapRound, DashCapRound);
        GdipSetPenLineJoin(pen, LineJoinRound);
    }
    return pen;
}

void strokeLine(float x1, float y1, float x2, float y2, uint32_t color, float width) {
    GpPen *pen = penOf(color, width, false);
    if (!pen) return;
    GdipDrawLine(canvas->graphics, pen, x1, y1, x2, y2);
    GdipDeletePen(pen);
}

void strokeRect(float l, float t, float r, float b, uint32_t color, float width) {
    GpPen *pen = penOf(color, width, false);
    if (!pen) return;
    GdipDrawRectangle(canvas->graphics, pen, l, t, r - l, b - t);
    GdipDeletePen(pen);
}

void strokeRoundRect(float l, float t, float r, float b, float radius, uint32_t color, float width) {
    GpPen *pen = penOf(color, width, true);
    GpPath *path = NULL;
    if (pen && GdipCreatePath(FillModeAlternate, &path) == Ok) {
        roundedPath(path, l, t, r, b, radius);
        GdipDrawPath(canvas->graphics, pen, path);
        GdipDeletePath(path);
    }
    if (pen) GdipDeletePen(pen);
}

void strokeCircle(float cx, float cy, float r, uint32_t color, float width) {
    GpPen *pen = penOf(color, width, true);
    if (!pen) return;
    GdipDrawEllipse(canvas->graphics, pen, cx - r, cy - r, r * 2, r * 2);
    GdipDeletePen(pen);
}

static GpImage *sceneOf(int k) {
    static const struct { const unsigned char *bytes; UINT size; } FILES[] = {{SCENE_CAT, sizeof SCENE_CAT}, {SCENE_SOLITAIRE, sizeof SCENE_SOLITAIRE}, {SCENE_MEOW, sizeof SCENE_MEOW}};
    static GpImage *scenes[3];
    static bool opened[3];
    if (!opened[k]) {
        opened[k] = true;
        HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, FILES[k].size);
        void *room = memory ? GlobalLock(memory) : NULL;
        IStream *stream = NULL;
        if (room) {
            memcpy(room, FILES[k].bytes, FILES[k].size);
            GlobalUnlock(memory);
            if (CreateStreamOnHGlobal(memory, TRUE, &stream) == S_OK && GdipLoadImageFromStream(stream, &scenes[k]) != Ok) scenes[k] = NULL;
        }
        if (stream) stream->Release();
    }
    return scenes[k];
}

void drawScene(int k, Box r, float h, float radius) {
    GpImage *scene = sceneOf(k);
    GpPath *outline = NULL;
    if (!scene || GdipCreatePath(FillModeAlternate, &outline) != Ok) return;
    REAL w = 0, tall = 0;
    GdipGetImageDimension(scene, &w, &tall);
    float zoom = fmaxf(r.w / w, h / tall), cutW = r.w / zoom, cutH = h / zoom;
    GraphicsState state = 0;
    GdipSaveGraphics(canvas->graphics, &state);
    roundedPath(outline, r.x, r.y, r.x + r.w, r.y + r.h, radius);
    GdipSetClipPath(canvas->graphics, outline, CombineModeIntersect);
    GdipSetInterpolationMode(canvas->graphics, InterpolationModeHighQualityBicubic);
    GdipDrawImageRectRect(canvas->graphics, scene, r.x, r.y, r.w, h, (w - cutW) / 2, (tall - cutH) / 2, cutW, cutH, UnitPixel, NULL, NULL, NULL);
    GdipRestoreGraphics(canvas->graphics, state);
    GdipDeletePath(outline);
}

GpPath *path;
static float pathX, pathY;

void pathBegin() {
    path = NULL;
    GdipCreatePath(FillModeAlternate, &path);
}

void moveTo(float x, float y) {
    if (path) GdipStartPathFigure(path);
    pathX = x;
    pathY = y;
}

void lineTo(float x, float y) {
    if (path) GdipAddPathLine(path, pathX, pathY, x, y);
    pathX = x;
    pathY = y;
}

void closeFigure() {
    if (path) GdipClosePathFigure(path);
}

void pathStrokeWith(uint32_t color, float width, bool round, const float *dashes) {
    if (!path) return;
    GpPen *pen = penOf(color, width, round);
    if (pen) {
        if (dashes) GdipSetPenDashArray(pen, dashes, 2);
        GdipDrawPath(canvas->graphics, pen, path);
        GdipDeletePen(pen);
    }
    GdipDeletePath(path);
    path = NULL;
}

void pathStroke(uint32_t color, float width) {
    pathStrokeWith(color, width, true, NULL);
}

void curveTo(float x1, float y1, float x2, float y2, float x, float y) {
    if (path) GdipAddPathBezier(path, pathX, pathY, x1, y1, x2, y2, x, y);
    pathX = x;
    pathY = y;
}

void circleTo(float cx, float cy, float r) {
    if (path) GdipAddPathEllipse(path, cx - r, cy - r, r * 2, r * 2);
}

bool graphicsOpen() {
    const char *font = getenv("BARESUDOKU_FONT");
    static wchar_t fontName[64];
    if (font) {
        MultiByteToWideChar(CP_UTF8, 0, font, -1, fontName, 64);
        fontFamily = fontName;
    }
    GdiplusStartupInput gdiplusInput;
    if (GdiplusStartup(&gdiplusToken, &gdiplusInput, NULL) != Ok) return false;
    if (GdipCreateSolidFill(0xFF000000, &solid) != Ok) return false;
    if (DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), (IUnknown **)&dwrite) != S_OK) return false;
    if (dwrite->GetGdiInterop(&gdiInterop) != S_OK) return false;
    if (dwrite->CreateRenderingParams(&renderingParams) != S_OK) return false;
    CoCreateInstance(CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER, IID_IWICImagingFactory, (void **)&wic);
    if (dwrite->CreateTypography(&tabular) == S_OK) {
        DWRITE_FONT_FEATURE feature = {DWRITE_FONT_FEATURE_TAG_TABULAR_FIGURES, 1};
        tabular->AddFontFeature(feature);
    }
    loadFontMetrics();
    return true;
}
