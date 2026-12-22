#define WIN32_LEAN_AND_MEAN
#define _UNICODE
#include <windows.h>
#include <windowsx.h>
#include <dwrite.h>
#include <wincodec.h>
#include <objidl.h>
#include <gdiplus.h>
#include <dwmapi.h>
#include <shellapi.h>
#include <shlobj.h>
#include <bcrypt.h>
#include <inspectable.h>
#include <asyncinfo.h>
#include <hstring.h>
#include <new>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <limits.h>
extern "C" {
#include "Sudoku.h"
#include "Game.h"
#include "Variant.h"
#include "Awake.h"
}
#include "win_texts.h"
#include "inflate.h"

static_assert(sizeof(TEXT_SLOTS) == TEXT_KEYS, "TEXT_SLOTS");

enum { MENU_MAX = 13, TOOLS = 6, TITLE_MAX = 6 };
enum { WM_GENERATED = WM_APP + 1 };
enum { TIMER_CLOCK = 1, TIMER_SELFTEST = 2, TIMER_STORE = 3 };
enum { PREF_MAX = 32, LOG_MAX = 800 };
static const int REVIEW_EVERY = 2;
static const char ARCHIVE_FIRST[] = "2025-01-01";
static const wchar_t SITE[] = L"https://baresudoku.com/";
static const wchar_t *const DIGITS[] = {L"", L"1", L"2", L"3", L"4", L"5", L"6", L"7", L"8", L"9"};

struct Str { wchar_t s[512]; };
struct Day { char s[11]; };
struct Box { float x, y, w, h; };

static Str format(const wchar_t *f, ...) {
    Str out;
    va_list args;
    va_start(args, f);
    _vsnwprintf(out.s, 511, f, args);
    va_end(args);
    out.s[511] = 0;
    return out;
}

static Str replaceHash(const wchar_t *s, const wchar_t *with) {
    Str out;
    size_t n = 0, w = wcslen(with);
    for (; *s && n < 500; s++) {
        if (*s == L'#') {
            for (size_t k = 0; k < w && n < 500; k++) out.s[n++] = with[k];
        } else {
            out.s[n++] = *s;
        }
    }
    out.s[n] = 0;
    return out;
}

static Str widen(const char *s) {
    Str out;
    MultiByteToWideChar(CP_UTF8, 0, s, -1, out.s, 512);
    out.s[511] = 0;
    return out;
}

static Box rectOf(float x, float y, float w, float h) {
    Box r = {x, y, w, h};
    return r;
}

static bool contains(Box r, float px, float py) {
    return px >= r.x && px < r.x + r.w && py >= r.y && py < r.y + r.h;
}

static char *prefKey[PREF_MAX], *prefValue[PREF_MAX];
static int prefCount;
static bool prefDirty;
static wchar_t prefPath[MAX_PATH + 32], prefTemp[MAX_PATH + 32];

static const char *prefGet(const char *key) {
    for (int i = 0; i < prefCount; i++) if (strcmp(prefKey[i], key) == 0) return prefValue[i];
    return NULL;
}

static const char *prefStr(const char *key) {
    const char *v = prefGet(key);
    return v ? v : "";
}

static int prefInt(const char *key) {
    return atoi(prefStr(key));
}

static void prefSet(const char *key, const char *value) {
    for (int i = 0; i < prefCount; i++) {
        if (strcmp(prefKey[i], key) != 0) continue;
        if (strcmp(prefValue[i], value) == 0) return;
        free(prefValue[i]);
        prefValue[i] = _strdup(value);
        prefDirty = true;
        return;
    }
    if (prefCount == PREF_MAX) return;
    prefKey[prefCount] = _strdup(key);
    prefValue[prefCount++] = _strdup(value);
    prefDirty = true;
}

static void prefSetInt(const char *key, int value) {
    char buf[16];
    snprintf(buf, sizeof buf, "%d", value);
    prefSet(key, buf);
}

static void prefsOpen() {
    const char *custom = getenv("BARESUDOKU_PREFS");
    if (custom) {
        MultiByteToWideChar(CP_UTF8, 0, custom, -1, prefPath, MAX_PATH);
    } else {
        PWSTR base = NULL;
        if (SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, NULL, &base) != S_OK) return;
        _snwprintf(prefPath, MAX_PATH, L"%ls\\BareSudoku", base);
        CoTaskMemFree(base);
        CreateDirectoryW(prefPath, NULL);
        wcscat(prefPath, L"\\prefs.txt");
    }
    _snwprintf(prefTemp, MAX_PATH + 31, L"%ls.tmp", prefPath);
    FILE *f = _wfopen(prefPath, L"rb");
    if (!f) return;
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *data = (char *)malloc((size_t)size + 1);
    size_t got = fread(data, 1, (size_t)size, f);
    fclose(f);
    data[got] = 0;
    for (char *line = data; line && *line;) {
        char *next = strchr(line, '\n');
        if (next) *next++ = 0;
        char *eq = strchr(line, '=');
        if (eq) {
            *eq = 0;
            prefSet(line, eq + 1);
        }
        line = next;
    }
    free(data);
    prefDirty = false;
}

static void prefsFlush() {
    if (!prefDirty || !prefPath[0]) return;
    FILE *f = _wfopen(prefTemp, L"wb");
    if (!f) return;
    for (int i = 0; i < prefCount; i++) fprintf(f, "%s=%s\n", prefKey[i], prefValue[i]);
    bool ok = fflush(f) == 0;
    fclose(f);
    if (ok && MoveFileExW(prefTemp, prefPath, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) prefDirty = false;
}

static uint32_t random32() {
    uint32_t v = 0;
    if (BCryptGenRandom(NULL, (PUCHAR)&v, sizeof v, BCRYPT_USE_SYSTEM_PREFERRED_RNG) != 0) v = (uint32_t)GetTickCount64() * 2654435761u ^ (uint32_t)GetCurrentProcessId();
    return v;
}

static int64_t nowMs() {
    return (int64_t)GetTickCount64();
}

static Game game;
static Sudoku engine;
static Variant *variant;
static int menuKind = -1;
static int pendingLevel = -1;
static char dailyDate[11];
static bool dailyMenu;
static bool showTimer = true;
static bool recorded;
static bool reviewOffered;
static int theme;
static char dailyDay[11];
static bool dailyArchive;

static Day dayOf(int y, int m, int d) {
    Day out;
    snprintf(out.s, sizeof out.s, "%04d-%02d-%02d", y, m, d);
    return out;
}

static Day todayKey() {
    SYSTEMTIME st;
    GetLocalTime(&st);
    return dayOf(st.wYear, st.wMonth, st.wDay);
}

static void dayParts(const char *day, int *y, int *m, int *d) {
    *y = atoi(day);
    *m = atoi(day + 5);
    *d = atoi(day + 8);
}

static Day shiftDay(const char *day, int days) {
    struct tm t;
    memset(&t, 0, sizeof t);
    int y, m, d;
    dayParts(day, &y, &m, &d);
    t.tm_year = y - 1900;
    t.tm_mon = m - 1;
    t.tm_mday = d + days;
    t.tm_hour = 12;
    t.tm_isdst = -1;
    mktime(&t);
    return dayOf(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday);
}

static int dailySeed(const char *day, int level) {
    int y, m, d;
    dayParts(day, &y, &m, &d);
    return (y * 10000 + m * 100 + d) * 8 + level + 1;
}

static void cageText(const VariantShape *shape, char *out, size_t cap) {
    size_t n = 0;
    for (int c = 0; c < shape->size && n < cap; c++) n += (size_t)snprintf(out + n, cap - n, c ? ",%d" : "%d", shape->cageOf[c]);
    if (n < cap) n += (size_t)snprintf(out + n, cap - n, ";");
    for (int k = 0; k < shape->cageCount && n < cap; k++) n += (size_t)snprintf(out + n, cap - n, k ? ",%d" : "%d", shape->cageSum[k]);
}

static int readNumbers(const char *s, int *out, int max) {
    int count = 0;
    while (true) {
        const char *start = s;
        if (*s == '-') s++;
        if (*s < '0' || *s > '9') return -1;
        while (*s >= '0' && *s <= '9') s++;
        if (count == max) return -1;
        out[count++] = atoi(start);
        if (*s == 0) return count;
        if (*s != ',') return -1;
        s++;
    }
}

static int readCages(VariantShape *shape, const char *text) {
    const char *semi = strchr(text, ';');
    if (!semi || strchr(semi + 1, ';')) return 0;
    char cellsText[1024];
    size_t len = (size_t)(semi - text);
    if (len >= sizeof cellsText) return 0;
    memcpy(cellsText, text, len);
    cellsText[len] = 0;
    int cageOf[VARIANT_MAX_CELLS + 1], cageSum[VARIANT_MAX_CAGES + 1], members[VARIANT_MAX_CAGES] = {0};
    int cells = readNumbers(cellsText, cageOf, VARIANT_MAX_CELLS + 1);
    int count = readNumbers(semi + 1, cageSum, VARIANT_MAX_CAGES + 1);
    if (cells != shape->size || count < 1 || count > VARIANT_MAX_CAGES) return 0;
    for (int k = 0; k < count; k++) if (cageSum[k] < 1 || cageSum[k] > 45) return 0;
    for (int c = 0; c < shape->size; c++) {
        if (cageOf[c] < -1 || cageOf[c] >= count) return 0;
        if (cageOf[c] >= 0 && ++members[cageOf[c]] > 9) return 0;
    }
    for (int k = 0; k < count; k++) if (members[k] == 0) return 0;
    variant_set_cages(shape, cageOf, cageSum, count);
    return 1;
}

static void useVariant(Variant *next) {
    if (variant != next) free(variant);
    variant = next;
    game_set_shape(&game, next ? &next->shape : NULL);
}

static bool restoreVariant() {
    useVariant(NULL);
    const char *kindText = prefStr("vk");
    if (!kindText[0]) return true;
    int kind = atoi(kindText);
    char check[16];
    snprintf(check, sizeof check, "%d", kind);
    if (strcmp(check, kindText) != 0 || kind < 0 || kind > VARIANT_KIND_MINI) return false;
    Variant *v = (Variant *)malloc(sizeof(Variant));
    variant_init(v, kind, random32());
    if (kind == VARIANT_KIND_KILLER && !readCages(&v->shape, prefStr("vc"))) {
        free(v);
        return false;
    }
    useVariant(v);
    return true;
}

static void saveGame() {
    char *encoded = game_encode(&game, nowMs());
    prefSet("g", encoded);
    free(encoded);
    prefSet("dd", dailyDate);
    char kind[16] = "";
    if (variant) snprintf(kind, sizeof kind, "%d", variant->shape.kind);
    prefSet("vk", kind);
    static char cages[2048];
    cages[0] = 0;
    if (variant && variant->shape.kind == VARIANT_KIND_KILLER) cageText(&variant->shape, cages, sizeof cages);
    prefSet("vc", cages);
    prefSet("da", dailyArchive ? "1" : "0");
}

static const char *halfKey(int level) {
    static char key[8];
    snprintf(key, sizeof key, "g%d", level);
    return key;
}

static bool playingHalf() {
    return game.active && !game_over(&game) && !variant && !dailyDate[0];
}

static bool hasHalf(int level) {
    return prefStr(halfKey(level))[0] != 0 || (playingHalf() && game.level == level);
}

static void stashHalf() {
    if (!playingHalf()) return;
    char *encoded = game_encode(&game, nowMs());
    prefSet(halfKey(game.level), encoded);
    free(encoded);
}

static void loadHalves() {
    for (int level = 0; level < SUDOKU_LEVELS; level++) {
        if (!game_half(prefStr(halfKey(level)), level) || (playingHalf() && game.level == level)) prefSet(halfKey(level), "");
    }
}

static void loadStats(int *a) {
    const char *s = prefStr("st");
    for (int i = 0; i < SUDOKU_LEVELS * 4; i++) {
        a[i] = *s ? atoi(s) : 0;
        if (a[i] < 0) a[i] = 0;
        const char *comma = strchr(s, ',');
        s = comma ? comma + 1 : s + strlen(s);
    }
}

static void storeStats(const int *a) {
    char buf[512];
    size_t n = 0;
    for (int i = 0; i < SUDOKU_LEVELS * 4; i++) n += (size_t)snprintf(buf + n, sizeof buf - n, i ? ",%d" : "%d", a[i]);
    prefSet("st", buf);
}

static void recordStart(int level) {
    int a[SUDOKU_LEVELS * 4];
    loadStats(a);
    a[level * 4]++;
    storeStats(a);
}

static bool dayLogged(const char *key, const char *day) {
    return day[0] && strstr(prefStr(key), day) != NULL;
}

static int compareDays(const void *a, const void *b) {
    return strcmp((const char *)a, (const char *)b);
}

static void logDay(const char *key, const char *day) {
    if (dayLogged(key, day)) return;
    char (*days)[11] = (char (*)[11])malloc(sizeof(char[11]) * (LOG_MAX + 2));
    int n = 0;
    for (const char *p = prefStr(key); *p;) {
        const char *e = strchr(p, ';');
        size_t len = e ? (size_t)(e - p) : strlen(p);
        if (len == 10 && n <= LOG_MAX) {
            memcpy(days[n], p, 10);
            days[n++][10] = 0;
        }
        if (!e) break;
        p = e + 1;
    }
    memcpy(days[n++], day, 11);
    qsort(days, (size_t)n, sizeof days[0], compareDays);
    int first = n > LOG_MAX ? n - LOG_MAX : 0;
    char *joined = (char *)malloc((size_t)(n - first) * 11 + 1);
    size_t len = 0;
    for (int i = first; i < n; i++) {
        if (i > first) joined[len++] = ';';
        memcpy(joined + len, days[i], 10);
        len += 10;
    }
    joined[len] = 0;
    prefSet(key, joined);
    free(joined);
    free(days);
}

static bool daySolved(const char *day) {
    return dayLogged("dl", day) || dayLogged("dx", day);
}

static void recordSolved(int level, int seconds, const char *day, bool archive) {
    int a[SUDOKU_LEVELS * 4];
    loadStats(a);
    a[level * 4 + 1]++;
    a[level * 4 + 2] += seconds;
    if (a[level * 4 + 3] == 0 || seconds < a[level * 4 + 3]) a[level * 4 + 3] = seconds;
    storeStats(a);
    if (day[0]) logDay(archive ? "dx" : "dl", day);
}

static bool reviewDue() {
    int a[SUDOKU_LEVELS * 4];
    loadStats(a);
    int total = 0;
    for (int level = 0; level < SUDOKU_LEVELS; level++) total += a[level * 4 + 1];
    int asked = prefInt("rv");
    if (asked == INT_MAX || total < REVIEW_EVERY || total - asked < REVIEW_EVERY) return false;
    prefSetInt("rv", total);
    return true;
}

static int dailyStreak() {
    Day d = todayKey();
    if (!dayLogged("dl", d.s)) d = shiftDay(d.s, -1);
    int n = 0;
    while (dayLogged("dl", d.s)) {
        n++;
        d = shiftDay(d.s, -1);
    }
    return n;
}

static void digitString(const int *values, wchar_t *out) {
    for (int i = 0; i < 81; i++) out[i] = (wchar_t)(L'0' + values[i]);
    out[81] = 0;
}

using namespace Gdiplus;
using namespace Gdiplus::DllExports;

static HWND window;
static UINT dpi = 96;
static IDWriteFactory *dwrite;
static IDWriteGdiInterop *gdiInterop;
static IDWriteRenderingParams *renderingParams;
static IWICImagingFactory *wic;
static IDWriteTypography *tabular;
static ULONG_PTR gdiplusToken;
static const wchar_t *fontFamily = L"Segoe UI";
static float fontAscent = 0.9f, fontCapHeight = 0.7f;

struct Canvas {
    IDWriteBitmapRenderTarget *target;
    GpBitmap *bitmap;
    GpGraphics *graphics;
    HDC dc;
    uint8_t *bits;
    int stride;
    UINT width, height;
    float scale;
};
static Canvas screenCanvas;
static Canvas *canvas;
static GpSolidFill *solid;

struct FormatEntry {
    float size;
    int style;
    IDWriteTextFormat *format;
};
static FormatEntry formats[64];
static int formatNext;

static uint32_t withAlpha(uint32_t argb, float alpha) {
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

static uint32_t shadeToward(uint32_t color, uint32_t target, float amount) {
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

static float textWidth(const wchar_t *s, float size, int style) {
    IDWriteTextLayout *l = layoutOf(s, size, style);
    if (!l) return 0;
    DWRITE_TEXT_METRICS m;
    l->GetMetrics(&m);
    l->Release();
    return m.widthIncludingTrailingWhitespace;
}

static float fit(const wchar_t *s, float size, float maxWidth) {
    float w = textWidth(s, size, 0);
    return w > maxWidth ? size * maxWidth / w : size;
}

static void canvasRelease(Canvas *c) {
    if (c->graphics) GdipDeleteGraphics(c->graphics);
    if (c->bitmap) GdipDisposeImage(c->bitmap);
    c->graphics = NULL;
    c->bitmap = NULL;
}

static void canvasFree(Canvas *c) {
    canvasRelease(c);
    if (c->target) c->target->Release();
    memset(c, 0, sizeof *c);
}

static bool canvasOpen(Canvas *c, UINT width, UINT height, float scale) {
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
static uint32_t textBackdrop;

static void drawText(const wchar_t *s, float cx, float cy, float size, uint32_t color, int style) {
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
    l->Draw(NULL, &glyphPainter, cx - m.widthIncludingTrailingWhitespace / 2, top);
    l->Release();
}

static void fillAll(uint32_t color) {
    GdipGraphicsClear(canvas->graphics, (ARGB)color);
}

static void fillArea(float l, float t, float r, float b, uint32_t color) {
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

static void fillRect(float l, float t, float r, float b, uint32_t color, float radius) {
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

static void fillCircle(float cx, float cy, float r, uint32_t color) {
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

static void strokeLine(float x1, float y1, float x2, float y2, uint32_t color, float width) {
    GpPen *pen = penOf(color, width, false);
    if (!pen) return;
    GdipDrawLine(canvas->graphics, pen, x1, y1, x2, y2);
    GdipDeletePen(pen);
}

static void strokeRect(float l, float t, float r, float b, uint32_t color, float width) {
    GpPen *pen = penOf(color, width, false);
    if (!pen) return;
    GdipDrawRectangle(canvas->graphics, pen, l, t, r - l, b - t);
    GdipDeletePen(pen);
}

static void strokeRoundRect(float l, float t, float r, float b, float radius, uint32_t color, float width) {
    GpPen *pen = penOf(color, width, true);
    GpPath *path = NULL;
    if (pen && GdipCreatePath(FillModeAlternate, &path) == Ok) {
        roundedPath(path, l, t, r, b, radius);
        GdipDrawPath(canvas->graphics, pen, path);
        GdipDeletePath(path);
    }
    if (pen) GdipDeletePen(pen);
}

static void strokeCircle(float cx, float cy, float r, uint32_t color, float width) {
    GpPen *pen = penOf(color, width, true);
    if (!pen) return;
    GdipDrawEllipse(canvas->graphics, pen, cx - r, cy - r, r * 2, r * 2);
    GdipDeletePen(pen);
}

static GpPath *path;
static float pathX, pathY;

static void pathBegin() {
    path = NULL;
    GdipCreatePath(FillModeAlternate, &path);
}

static void moveTo(float x, float y) {
    if (path) GdipStartPathFigure(path);
    pathX = x;
    pathY = y;
}

static void lineTo(float x, float y) {
    if (path) GdipAddPathLine(path, pathX, pathY, x, y);
    pathX = x;
    pathY = y;
}

static void closeFigure() {
    if (path) GdipClosePathFigure(path);
}

static void pathStrokeWith(uint32_t color, float width, bool round, const float *dashes) {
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

static void pathStroke(uint32_t color, float width) {
    pathStrokeWith(color, width, true, NULL);
}

static void curveTo(float x1, float y1, float x2, float y2, float x, float y) {
    if (path) GdipAddPathBezier(path, pathX, pathY, x1, y1, x2, y2, x, y);
    pathX = x;
    pathY = y;
}

static void circleTo(float cx, float cy, float r) {
    if (path) GdipAddPathEllipse(path, cx - r, cy - r, r * 2, r * 2);
}

enum { G_NONE = -1, G_HEART, G_PLUS, G_PLAY, G_CHART, G_CALENDAR, G_GEAR, G_BACK, G_SHARE, G_CLOSE, G_TROPHY, G_STAR, G_EYE, G_CLOCK, G_RESTORE };

static const float GLYPH_PATHS[] = {
    0, 0, 0.56f, 2, -0.16f, 0.44f, -0.62f, 0.14f, -0.62f, -0.2f, 2, -0.62f, -0.44f, -0.44f, -0.58f, -0.26f, -0.58f, 2, -0.13f, -0.58f, -0.03f, -0.5f, 0, -0.4f, 2, 0.03f, -0.5f, 0.13f, -0.58f, 0.26f, -0.58f, 2, 0.44f, -0.58f, 0.62f, -0.44f, 0.62f, -0.2f, 2, 0.62f, 0.14f, 0.16f, 0.44f, 0, 0.56f, 3,
    0, 0, -0.58f, 1, 0, 0.58f, 0, -0.58f, 0, 1, 0.58f, 0,
    0, -0.32f, -0.56f, 1, 0.56f, 0, 1, -0.32f, 0.56f, 3,
    0, -0.62f, 0.6f, 1, 0.62f, 0.6f, 0, -0.36f, 0.36f, 1, -0.36f, 0.06f, 0, 0, 0.36f, 1, 0, -0.56f, 0, 0.36f, 0.36f, 1, 0.36f, -0.22f,
    0, -0.58f, -0.42f, 1, 0.58f, -0.42f, 1, 0.58f, 0.6f, 1, -0.58f, 0.6f, 3, 0, -0.58f, -0.1f, 1, 0.58f, -0.1f, 0, -0.28f, -0.64f, 1, -0.28f, -0.3f, 0, 0.28f, -0.64f, 1, 0.28f, -0.3f, 5, 0.24f, 0.27f, 0.1f,
    0, 0.425f, -0.114f, 1, 0.622f, -0.099f, 1, 0.622f, 0.099f, 1, 0.425f, 0.114f, 1, 0.381f, 0.22f, 1, 0.51f, 0.37f, 1, 0.37f, 0.51f, 1, 0.22f, 0.381f, 1, 0.114f, 0.425f, 1, 0.099f, 0.622f, 1, -0.099f, 0.622f, 1, -0.114f, 0.425f, 1, -0.22f, 0.381f, 1, -0.37f, 0.51f, 1, -0.51f, 0.37f, 1, -0.381f, 0.22f, 1, -0.425f, 0.114f, 1, -0.622f, 0.099f, 1, -0.622f, -0.099f, 1, -0.425f, -0.114f, 1, -0.381f, -0.22f, 1, -0.51f, -0.37f, 1, -0.37f, -0.51f, 1, -0.22f, -0.381f, 1, -0.114f, -0.425f, 1, -0.099f, -0.622f, 1, 0.099f, -0.622f, 1, 0.114f, -0.425f, 1, 0.22f, -0.381f, 1, 0.37f, -0.51f, 1, 0.51f, -0.37f, 1, 0.381f, -0.22f, 3, 4, 0, 0, 0.17f,
    0, 0.2f, -0.52f, 1, -0.32f, 0, 1, 0.2f, 0.52f,
    0, -0.24f, -0.16f, 1, -0.5f, -0.16f, 1, -0.5f, 0.62f, 1, 0.5f, 0.62f, 1, 0.5f, -0.16f, 1, 0.24f, -0.16f, 0, 0, 0.22f, 1, 0, -0.64f, 0, -0.25f, -0.4f, 1, 0, -0.64f, 1, 0.25f, -0.4f,
    0, -0.46f, -0.46f, 1, 0.46f, 0.46f, 0, 0.46f, -0.46f, 1, -0.46f, 0.46f,
    0, -0.38f, -0.58f, 1, 0.38f, -0.58f, 1, 0.38f, -0.2f, 2, 0.38f, 0.05f, 0.2f, 0.2f, 0, 0.2f, 2, -0.2f, 0.2f, -0.38f, 0.05f, -0.38f, -0.2f, 3, 0, 0.38f, -0.46f, 1, 0.6f, -0.46f, 1, 0.6f, -0.32f, 2, 0.6f, -0.16f, 0.5f, -0.07f, 0.37f, -0.06f, 0, -0.38f, -0.46f, 1, -0.6f, -0.46f, 1, -0.6f, -0.32f, 2, -0.6f, -0.16f, -0.5f, -0.07f, -0.37f, -0.06f, 0, 0, 0.2f, 1, 0, 0.6f, 0, -0.3f, 0.6f, 1, 0.3f, 0.6f,
    0, 0, -0.6f, 1, 0.165f, -0.167f, 1, 0.628f, -0.144f, 1, 0.266f, 0.147f, 1, 0.388f, 0.594f, 1, 0, 0.34f, 1, -0.388f, 0.594f, 1, -0.266f, 0.147f, 1, -0.628f, -0.144f, 1, -0.165f, -0.167f, 3,
    0, -0.64f, 0, 2, -0.38f, -0.44f, 0.38f, -0.44f, 0.64f, 0, 2, 0.38f, 0.44f, -0.38f, 0.44f, -0.64f, 0, 3, 4, 0, 0, 0.18f,
    4, 0, 0.07f, 0.52f, 0, -0.16f, -0.62f, 1, 0.16f, -0.62f, 0, 0, -0.62f, 1, 0, -0.45f, 0, 0, 0.07f, 1, 0.2f, -0.13f,
    0, 0.45f, -0.21f, 2, 0.555f, -0.028f, 0.541f, 0.2f, 0.413f, 0.367f, 2, 0.285f, 0.533f, 0.069f, 0.607f, -0.135f, 0.552f, 2, -0.338f, 0.498f, -0.488f, 0.326f, -0.516f, 0.118f, 2, -0.543f, -0.091f, -0.442f, -0.295f, -0.26f, -0.4f, 0, 0.398f, 0.085f, 1, 0.45f, -0.21f, 1, 0.732f, -0.107f
};
static const int GLYPH_START[] = {0, 46, 58, 68, 92, 127, 228, 237, 270, 282, 350, 381, 403, 425, 465};

static void drawGlyph(int kind, float cx, float cy, float s, uint32_t color) {
    const float *v = GLYPH_PATHS + GLYPH_START[kind], *end = GLYPH_PATHS + GLYPH_START[kind + 1];
    pathBegin();
    while (v < end) {
        int op = (int)*v++;
        if (op == 0) moveTo(cx + v[0] * s, cy + v[1] * s);
        else if (op == 1) lineTo(cx + v[0] * s, cy + v[1] * s);
        else if (op == 2) curveTo(cx + v[0] * s, cy + v[1] * s, cx + v[2] * s, cy + v[3] * s, cx + v[4] * s, cy + v[5] * s);
        else if (op == 3) closeFigure();
        else if (op == 4) {
            if (path) GdipStartPathFigure(path);
            circleTo(cx + v[0] * s, cy + v[1] * s, v[2] * s);
        } else {
            pathStroke(color, s * 0.18f);
            fillCircle(cx + v[0] * s, cy + v[1] * s, v[2] * s, color);
            pathBegin();
        }
        v += op == 2 ? 6 : op >= 4 ? 3 : op == 3 ? 0 : 2;
    }
    pathStroke(color, s * 0.18f);
}

static const wchar_t *localized[TEXT_TOTAL];
static const wchar_t *const *text = EN;
static wchar_t langCode[16];
static bool dark, highContrast;
static int forcedDark = -1;
static uint32_t cBg, cLine, cThick, cGiven, cEntered, cWrong, cNote, cUnit, cSame, cSelected, cKey, cKeyText, cMuted, cPanel, cDim, cAccent, cCorner, cDiag;
static uint32_t palette[7];
static float viewW, viewH;
static bool landscape;
static float boardX, boardY, boardSize, cell;
static float topX, topY, topW, topH;
static float msgX, msgY, msgW, msgH;
static float toolX[TOOLS], toolY, toolW, toolH, toolInset;
static float keyX[9], keyY[9], keyW, keyH;
static float keyDigit, keyCount, keySlopTop, keySlopBottom, keySlopSide, keyInset;
static bool menuOpen, wasGenerating, statsOpen, idle, colorMode, variantsOpen;
static int layoutN;
static int downTarget = -1;
static bool timerOn;
static float menuX, menuW, menuTop, menuRowH, menuTitleH;
static int menuRows;
static int menuItems[MENU_MAX][THEMES + 1], menuItemCount[MENU_MAX];
static float statsX, statsW, statsTop, statsRowH;
static int statsLines;
static int menuCursor, menuPage;
static bool keyboardFocus;
static bool shared;

static void invalidate() {
    if (window) InvalidateRect(window, NULL, FALSE);
}

static bool systemDark() {
    DWORD value = 1, size = sizeof value;
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"AppsUseLightTheme", RRF_RT_REG_DWORD, NULL, &value, &size) != ERROR_SUCCESS) return false;
    return value == 0;
}

static bool systemHighContrast() {
    HIGHCONTRASTW hc;
    hc.cbSize = sizeof hc;
    return SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof hc, &hc, 0) && (hc.dwFlags & HCF_HIGHCONTRASTON);
}

static void applyTitleBar() {
    if (!window) return;
    BOOL value = dark ? TRUE : FALSE;
    DwmSetWindowAttribute(window, 20, &value, sizeof value);
}

static void applyTheme() {
    bool paper = theme == PAPER;
    dark = theme == NAVY || (theme < PAPER && (forcedDark >= 0 ? forcedDark == 1 : systemDark()));
    if (dark) {
        cBg = 0xFF121212; cLine = 0xFF3A3A3A; cThick = 0xFFB0B0B0; cGiven = 0xFFF0F0F0;
        cWrong = 0xFFF28B82; cNote = 0xFFA0A0A0; cKey = 0xFF1F1F1F; cKeyText = 0xFFF0F0F0;
        cMuted = 0xFF707070; cPanel = 0xFF1F1F1F; cDim = 0x99000000; cCorner = 0xFFFFAB70; cDiag = 0xFF211D2B;
    } else {
        cBg = 0xFFFFFFFF; cLine = 0xFFD0D0D0; cThick = 0xFF303030; cGiven = 0xFF202124;
        cWrong = 0xFFD93025; cNote = 0xFF5F6368; cKey = 0xFFF1F3F4; cKeyText = 0xFF202124;
        cMuted = 0xFF9AA0A6; cPanel = 0xFFFFFFFF; cDim = 0x66000000; cCorner = 0xFFC2410C; cDiag = 0xFFF3F0FB;
    }
    if (paper) {
        cBg = PAPER_BG; cLine = 0xFFCDBC99; cThick = 0xFF3E3426; cGiven = 0xFF2A2219;
        cWrong = 0xFFB3261E; cNote = 0xFF6A5D4D; cKey = 0xFFE8DCC0; cKeyText = 0xFF2A2219;
        cMuted = 0xFF9C8E76; cPanel = 0xFFF8F1E2; cCorner = 0xFFA33B0A; cDiag = 0xFFECE0C4;
    } else if (theme == NAVY) {
        cBg = FULL_BG[1]; cLine = 0xFF2A3756; cThick = 0xFFC3CCE0; cGiven = cKeyText = 0xFFE8EDF7;
        cWrong = 0xFFFF8A80; cNote = cMuted = 0xFF97A3BB; cKey = cPanel = 0xFF1B2741; cDiag = 0xFF1E2A47;
    } else if (theme == OLIVE) {
        cBg = FULL_BG[2]; cLine = 0xFFBCC6A6; cThick = 0xFF2F3826; cGiven = cKeyText = 0xFF1F2617;
        cWrong = 0xFFB3261E; cNote = 0xFF5C6650; cKey = 0xFFDBE1CB; cMuted = 0xFF8A937C;
        cPanel = 0xFFF2F5EA; cCorner = 0xFF9A3A0A; cDiag = 0xFFDDE3CB;
    } else if (theme == PINK) {
        cBg = FULL_BG[3]; cLine = 0xFFE0BCCB; cThick = 0xFF3F2A33; cGiven = cKeyText = 0xFF2D1C23;
        cWrong = 0xFFC62828; cNote = 0xFF765A65; cKey = 0xFFF1D9E1; cMuted = 0xFFA38893;
        cPanel = 0xFFFDF3F6; cCorner = 0xFFA33B0A; cDiag = 0xFFF3DCE4;
    }
    const uint32_t *tone = dark ? THEME_DARK[theme] : THEME_LIGHT[theme];
    cAccent = tone[0];
    cEntered = shadeToward(tone[0], dark ? 0xFFFFFFFF : 0xFF000000, ENTERED_SHADE);
    highContrast = forcedDark < 0 && systemHighContrast();
    if (highContrast && dark) {
        cLine = 0xFF636363; cThick = 0xFFE0E0E0; cGiven = cKeyText = 0xFFFFFFFF;
        cWrong = 0xFFF8C4BF; cNote = 0xFFD0D0D0; cMuted = 0xFFB2B2B2; cCorner = 0xFFFFC49B;
        cEntered = cAccent = ACCENT_HC_DARK[theme];
    } else if (highContrast) {
        cLine = 0xFF929292; cThick = 0xFF000000; cGiven = cKeyText = 0xFF000000;
        cWrong = 0xFF942119; cNote = 0xFF4B4E52; cMuted = 0xFF5B5E62; cCorner = 0xFF8A2E09;
        cEntered = cAccent = ACCENT_HC_LIGHT[theme];
    }
    cSame = tone[1];
    cSelected = tone[2];
    cUnit = tone[3];
    for (int k = 1; k <= GAME_COLORS; k++) palette[k] = dark ? PALETTE_DARK[k] : paper ? PALETTE_PAPER[k] : theme == OLIVE ? PALETTE_OLIVE[k] : theme == PINK ? PALETTE_PINK[k] : PALETTE_LIGHT[k];
    applyTitleBar();
}

static void layoutWidth(float w, float h) {
    int n = game.n;
    layoutN = n;
    float left = 0, top = 0, cw = w, ch = h;
    if (cw <= 0 || ch <= 0) return;
    float pad = fminf(cw, ch) * 0.03f;
    landscape = cw > ch;
    if (landscape) {
        boardSize = fminf(ch - 2 * pad, cw * 0.55f);
        boardX = left + pad;
        boardY = top + (ch - boardSize) / 2;
        float px = boardX + boardSize + pad * 2;
        float pw = left + cw - pad - px;
        topX = px; topW = pw; topY = boardY; topH = boardSize * 0.11f;
        msgX = px; msgW = pw; msgY = topY + topH + pad; msgH = boardSize * 0.11f;
        toolW = pw / TOOLS; toolH = boardSize * 0.2f; toolY = msgY + msgH + pad; toolInset = toolW * 0.06f;
        for (int i = 0; i < TOOLS; i++) toolX[i] = px + i * toolW;
        float ky = toolY + toolH + pad;
        keyW = pw / 3; keyInset = keyW * 0.06f;
        keyH = (boardY + boardSize - ky) / (n / 3);
        for (int i = 0; i < n; i++) {
            keyX[i] = px + (i % 3) * keyW;
            keyY[i] = ky + (i / 3) * keyH;
        }
        keyDigit = keyH * 0.5f; keyCount = keyH * 0.2f;
        keySlopTop = 0; keySlopBottom = 0; keySlopSide = 0;
    } else {
        topH = cw * 0.10f; msgH = cw * 0.09f; toolH = cw * 0.17f;
        float keyMin = cw * 0.15f, keyMax = cw * 0.22f;
        float fixed = topH + msgH + toolH + keyMin;
        boardSize = fminf(cw - 2 * pad, ch - 2 * pad - fixed - 3 * pad);
        float spare = ch - 2 * pad - fixed - 3 * pad - boardSize;
        keyH = keyMin + fminf(spare, keyMax - keyMin);
        spare -= keyH - keyMin;
        boardX = left + (cw - boardSize) / 2;
        topX = boardX; topW = boardSize; topY = top + pad + spare / 3;
        boardY = topY + topH + pad;
        toolY = boardY + boardSize + pad * 2;
        msgX = boardX; msgW = boardSize; msgY = toolY + toolH;
        float edge = boardSize * 0.27f / (n * n);
        float rowX = boardX - edge, rowW = boardSize + edge * 2;
        keyInset = 0.5f;
        keyW = (rowW + keyInset * 2) / n;
        toolInset = rowW / 148;
        toolW = (rowW + toolInset * 2) / TOOLS;
        for (int i = 0; i < TOOLS; i++) toolX[i] = rowX - toolInset + i * toolW;
        for (int i = 0; i < n; i++) {
            keyX[i] = rowX - keyInset + i * keyW;
            keyY[i] = msgY + msgH;
        }
        keyDigit = fminf(keyH * 0.5f, keyW * 1.05f); keyCount = fminf(keyH * 0.2f, keyW * 0.36f);
        keySlopTop = pad / 2; keySlopBottom = fminf(keyH * 0.3f, pad + spare * 2 / 3); keySlopSide = (cw - boardSize) / 2;
    }
    cell = boardSize / n;
}

static void syncLayout() {
    if (layoutN != game.n) layoutWidth(viewW, viewH);
}

static bool overlay() {
    return menuOpen || (game.active && game.solved);
}

static bool cancellable() {
    return game.active && !game.solved;
}

static bool explainable() {
    return game.active && !game_over(&game) && game_hint_active(&game) && game.hintKind == HINT_PLACE && !variant;
}

static const wchar_t *langPath() {
    static wchar_t path[20];
    if (!langCode[0]) return L"";
    _snwprintf(path, 20, L"%ls/", langCode);
    return path;
}

static void openUrl(const wchar_t *url) {
    ShellExecuteW(window, L"open", url, NULL, NULL, SW_SHOWNORMAL);
}

typedef LONG (WINAPI *PackageFamilyNameFn)(UINT32 *, PWSTR);

static bool packageFamily(wchar_t *family, UINT32 size) {
    PackageFamilyNameFn fn = (PackageFamilyNameFn)(void *)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "GetCurrentPackageFamilyName");
    return fn && fn(&size, family) == ERROR_SUCCESS;
}

typedef HRESULT (WINAPI *ActivationFactoryFn)(HSTRING, REFIID, void **);
typedef HRESULT (WINAPI *StringCreateFn)(PCWSTR, UINT32, HSTRING *);
typedef HRESULT (WINAPI *StringDeleteFn)(HSTRING);
typedef HRESULT (WINAPI *StringDuplicateFn)(HSTRING, HSTRING *);
typedef PCWSTR (WINAPI *StringBufferFn)(HSTRING, UINT32 *);

static ActivationFactoryFn roActivationFactory;
static StringCreateFn hstringCreate;
static StringDeleteFn hstringDelete;
static StringDuplicateFn hstringDuplicate;
static StringBufferFn hstringBuffer;

static bool winrtLoad() {
    if (hstringBuffer) return true;
    HMODULE combase = LoadLibraryW(L"combase.dll");
    if (!combase) return false;
    roActivationFactory = (ActivationFactoryFn)(void *)GetProcAddress(combase, "RoGetActivationFactory");
    hstringCreate = (StringCreateFn)(void *)GetProcAddress(combase, "WindowsCreateString");
    hstringDelete = (StringDeleteFn)(void *)GetProcAddress(combase, "WindowsDeleteString");
    hstringDuplicate = (StringDuplicateFn)(void *)GetProcAddress(combase, "WindowsDuplicateString");
    StringBufferFn buffer = (StringBufferFn)(void *)GetProcAddress(combase, "WindowsGetStringRawBuffer");
    if (!roActivationFactory || !hstringCreate || !hstringDelete || !hstringDuplicate || !buffer) return false;
    hstringBuffer = buffer;
    return true;
}

static HSTRING hstringOf(const wchar_t *s) {
    HSTRING h = NULL;
    if (hstringCreate(s, (UINT32)wcslen(s), &h) != S_OK) h = NULL;
    return h;
}

static void hstringCopy(HSTRING h, wchar_t *out, size_t cap) {
    UINT32 n = 0;
    PCWSTR s = hstringBuffer(h, &n);
    if (!s || n >= cap) n = 0;
    if (n) memcpy(out, s, n * sizeof(wchar_t));
    out[n] = 0;
}

static bool hstringIs(HSTRING h, const wchar_t *s) {
    UINT32 n = 0;
    PCWSTR b = hstringBuffer(h, &n);
    return b && n == wcslen(s) && memcmp(b, s, n * sizeof(wchar_t)) == 0;
}

struct IStoreAsync : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE put_Completed(IUnknown *handler) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Completed(IUnknown **handler) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetResults(IInspectable **results) = 0;
};

struct IStringIterator : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_Current(HSTRING *current) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_HasCurrent(boolean *hasCurrent) = 0;
    virtual HRESULT STDMETHODCALLTYPE MoveNext(boolean *hasCurrent) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetMany(UINT32 capacity, HSTRING *items, UINT32 *actual) = 0;
};

struct IStringIterable : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE First(IStringIterator **first) = 0;
};

struct IStorePair : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_Key(HSTRING *key) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Value(IInspectable **value) = 0;
};

struct IStorePairIterator : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_Current(IStorePair **current) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_HasCurrent(boolean *hasCurrent) = 0;
    virtual HRESULT STDMETHODCALLTYPE MoveNext(boolean *hasCurrent) = 0;
};

struct IStorePairIterable : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE First(IStorePairIterator **first) = 0;
};

struct IStorePrice : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_FormattedBasePrice(HSTRING *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_FormattedPrice(HSTRING *value) = 0;
};

struct IStoreProduct : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_StoreId(HSTRING *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Language(HSTRING *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Title(HSTRING *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Description(HSTRING *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_ProductKind(HSTRING *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_HasDigitalDownload(boolean *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Keywords(IInspectable **value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Images(IInspectable **value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Videos(IInspectable **value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Skus(IInspectable **value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_IsInUserCollection(boolean *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Price(IStorePrice **value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_ExtendedJsonData(HSTRING *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_LinkUri(IInspectable **value) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetIsAnySkuInstalledAsync(IInspectable **operation) = 0;
    virtual HRESULT STDMETHODCALLTYPE RequestPurchaseAsync(IInspectable **operation) = 0;
    virtual HRESULT STDMETHODCALLTYPE RequestPurchaseWithPurchasePropertiesAsync(IInspectable *properties, IInspectable **operation) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_InAppOfferToken(HSTRING *value) = 0;
};

struct IStoreProductQueryResult : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_Products(IInspectable **value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_ExtendedError(HRESULT *value) = 0;
};

struct IStorePurchaseResult : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_Status(INT32 *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_ExtendedError(HRESULT *value) = 0;
};

struct IStoreLicense : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_SkuStoreId(HSTRING *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_IsActive(boolean *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_ExpirationDate(INT64 *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_ExtendedJsonData(HSTRING *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_InAppOfferToken(HSTRING *value) = 0;
};

struct IStoreAppLicense : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_SkuStoreId(HSTRING *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_IsActive(boolean *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_IsTrial(boolean *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_ExpirationDate(INT64 *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_ExtendedJsonData(HSTRING *value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_AddOnLicenses(IInspectable **value) = 0;
};

struct IStoreContext : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE get_User(IInspectable **value) = 0;
    virtual HRESULT STDMETHODCALLTYPE add_OfflineLicensesChanged(IUnknown *handler, INT64 *token) = 0;
    virtual HRESULT STDMETHODCALLTYPE remove_OfflineLicensesChanged(INT64 token) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetCustomerPurchaseIdAsync(HSTRING serviceTicket, HSTRING publisherUserId, IInspectable **operation) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetCustomerCollectionsIdAsync(HSTRING serviceTicket, HSTRING publisherUserId, IInspectable **operation) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetAppLicenseAsync(IStoreAsync **operation) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetStoreProductForCurrentAppAsync(IStoreAsync **operation) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetStoreProductsAsync(IStringIterable *productKinds, IStringIterable *storeIds, IStoreAsync **operation) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetAssociatedStoreProductsAsync(IStringIterable *productKinds, IStoreAsync **operation) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetAssociatedStoreProductsWithPagingAsync(IStringIterable *productKinds, UINT32 maxItemsToRetrievePerPage, IInspectable **operation) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetUserCollectionAsync(IStringIterable *productKinds, IStoreAsync **operation) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetUserCollectionWithPagingAsync(IStringIterable *productKinds, UINT32 maxItemsToRetrievePerPage, IInspectable **operation) = 0;
    virtual HRESULT STDMETHODCALLTYPE ReportConsumableFulfillmentAsync(HSTRING productStoreId, UINT32 quantity, GUID trackingId, IStoreAsync **operation) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetConsumableBalanceRemainingAsync(HSTRING productStoreId, IStoreAsync **operation) = 0;
    virtual HRESULT STDMETHODCALLTYPE AcquireStoreLicenseForOptionalPackageAsync(IInspectable *optionalPackage, IInspectable **operation) = 0;
    virtual HRESULT STDMETHODCALLTYPE RequestPurchaseAsync(HSTRING storeId, IStoreAsync **operation) = 0;
};

struct IStoreContextStatics : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE GetDefault(IStoreContext **value) = 0;
};

static const GUID IID_STORE_CONTEXT_STATICS = {0x9c06ee5f, 0x15c0, 0x4e72, {0x93, 0x30, 0xd6, 0x19, 0x1c, 0xeb, 0xd1, 0x9c}};
static const GUID IID_STRING_ITERABLE = {0xe2fcc7c1, 0x3bfc, 0x5a0b, {0xb2, 0xb0, 0x72, 0xe7, 0x69, 0xd1, 0xcb, 0x7e}};
static const GUID IID_STRING_ITERATOR = {0x8c304ebb, 0x6615, 0x50a4, {0x88, 0x29, 0x87, 0x9e, 0xcd, 0x44, 0x32, 0x36}};
static const GUID IID_PRODUCT_PAIRS = {0x78a33722, 0xabfb, 0x57c0, {0x85, 0x3f, 0x56, 0x16, 0xa3, 0xab, 0x8d, 0x57}};
static const GUID IID_LICENSE_PAIRS = {0xca8ba445, 0x6f4d, 0x5da9, {0x95, 0xee, 0x42, 0xcf, 0x11, 0x8d, 0xef, 0x63}};

enum { PURCHASE_SUCCEEDED = 0, PURCHASE_ALREADY_OWNED = 1, PURCHASE_NOT_PURCHASED = 2 };
enum { STORE_PRODUCTS, STORE_LICENSE, STORE_PURCHASE, STORE_FULFILL, STORE_OPS };
enum { SUPPORTER_OFFER = 0, OFFERS = TIPS + 1, KINDS = 3 };
static const wchar_t *const OFFER_IDS[OFFERS] = {L"com.baresudoku.supporter", L"com.baresudoku.tip.small", L"com.baresudoku.tip.medium", L"com.baresudoku.tip.large"};
static const wchar_t *const KIND_NAMES[KINDS] = {L"Durable", L"Consumable", L"UnmanagedConsumable"};
static const int PRICE_FETCH_CELLS_LEFT = 10;

struct Offer {
    wchar_t storeId[32];
    wchar_t price[48];
};
static Offer offers[OFFERS];
static int offerCount;
static HSTRING kindStrings[KINDS];
static IUnknown *freeThreadedMarshaler;
static IStoreContext *storeContext;
static IStoreAsync *storeOps[STORE_OPS];
static bool storeMissing, productsAsked, pricesFetched, restoring, supporter, tipped;
static int purchasing, storeStatus;

template <class Interface, const GUID &Iid>
class AgileObject : public Interface {
public:
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void **out) {
        if (riid == __uuidof(IUnknown) || riid == __uuidof(IInspectable) || riid == __uuidof(IAgileObject) || riid == Iid) {
            *out = this;
            this->AddRef();
            return S_OK;
        }
        if (riid == __uuidof(IMarshal) && freeThreadedMarshaler) return freeThreadedMarshaler->QueryInterface(riid, out);
        *out = NULL;
        return E_NOINTERFACE;
    }
    HRESULT STDMETHODCALLTYPE GetIids(ULONG *count, IID **iids) {
        *iids = (IID *)CoTaskMemAlloc(sizeof(IID));
        *count = *iids ? 1 : 0;
        if (!*iids) return E_OUTOFMEMORY;
        **iids = Iid;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetRuntimeClassName(HSTRING *name) {
        *name = NULL;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetTrustLevel(TrustLevel *level) {
        *level = BaseTrust;
        return S_OK;
    }
};

class KindIterator final : public AgileObject<IStringIterator, IID_STRING_ITERATOR> {
    LONG refs = 1;
    UINT32 at = 0;
public:
    ULONG STDMETHODCALLTYPE AddRef() { return (ULONG)InterlockedIncrement(&refs); }
    ULONG STDMETHODCALLTYPE Release() {
        LONG left = InterlockedDecrement(&refs);
        if (left == 0) free(this);
        return (ULONG)left;
    }
    HRESULT STDMETHODCALLTYPE get_Current(HSTRING *current) {
        *current = NULL;
        return at < KINDS ? hstringDuplicate(kindStrings[at], current) : E_BOUNDS;
    }
    HRESULT STDMETHODCALLTYPE get_HasCurrent(boolean *hasCurrent) {
        *hasCurrent = at < KINDS;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE MoveNext(boolean *hasCurrent) {
        if (at < KINDS) at++;
        *hasCurrent = at < KINDS;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetMany(UINT32 capacity, HSTRING *items, UINT32 *actual) {
        UINT32 n = 0;
        while (n < capacity && at < KINDS && hstringDuplicate(kindStrings[at], &items[n]) == S_OK) {
            n++;
            at++;
        }
        *actual = n;
        return S_OK;
    }
};

class KindList final : public AgileObject<IStringIterable, IID_STRING_ITERABLE> {
public:
    ULONG STDMETHODCALLTYPE AddRef() { return 1; }
    ULONG STDMETHODCALLTYPE Release() { return 1; }
    HRESULT STDMETHODCALLTYPE First(IStringIterator **first) {
        void *memory = malloc(sizeof(KindIterator));
        *first = memory ? new (memory) KindIterator() : NULL;
        return *first ? S_OK : E_OUTOFMEMORY;
    }
};
static KindList kindList;

static bool storeOpen() {
    if (storeContext) return true;
    if (storeMissing) return false;
    storeMissing = true;
    wchar_t family[256];
    if (!packageFamily(family, 256) || !winrtLoad()) return false;
    HSTRING name = hstringOf(L"Windows.Services.Store.StoreContext");
    IStoreContextStatics *statics = NULL;
    HRESULT hr = name ? roActivationFactory(name, IID_STORE_CONTEXT_STATICS, (void **)&statics) : E_FAIL;
    if (name) hstringDelete(name);
    if (hr != S_OK || !statics) return false;
    hr = statics->GetDefault(&storeContext);
    statics->Release();
    if (hr != S_OK || !storeContext) {
        storeContext = NULL;
        return false;
    }
    IInitializeWithWindow *owner = NULL;
    if (storeContext->QueryInterface(__uuidof(IInitializeWithWindow), (void **)&owner) == S_OK) {
        owner->Initialize(window);
        owner->Release();
    }
    for (int k = 0; k < KINDS; k++) kindStrings[k] = hstringOf(KIND_NAMES[k]);
    if (CoCreateFreeThreadedMarshaler(NULL, &freeThreadedMarshaler) != S_OK) freeThreadedMarshaler = NULL;
    storeMissing = false;
    return true;
}

static void storeWatch() {
    if (window) SetTimer(window, TIMER_STORE, 150, NULL);
}

static bool storeBegan(int kind, HRESULT hr) {
    if (hr != S_OK || !storeOps[kind]) {
        if (storeOps[kind]) storeOps[kind]->Release();
        storeOps[kind] = NULL;
        return false;
    }
    storeWatch();
    return true;
}

static void unlockSupporter() {
    supporter = true;
    prefSet("sp", "1");
    invalidate();
}

static void rememberTip() {
    tipped = true;
    prefSet("tp", "1");
}

static int offerOf(HSTRING token) {
    for (int k = 0; k < OFFERS; k++) if (hstringIs(token, OFFER_IDS[k])) return k;
    return -1;
}

static void forEachValue(IInspectable *map, const GUID &pairs, void (*visit)(IInspectable *)) {
    IStorePairIterable *iterable = NULL;
    if (map->QueryInterface(pairs, (void **)&iterable) != S_OK || !iterable) return;
    IStorePairIterator *it = NULL;
    if (iterable->First(&it) == S_OK && it) {
        boolean more = 0;
        if (it->get_HasCurrent(&more) != S_OK) more = 0;
        while (more) {
            IStorePair *pair = NULL;
            if (it->get_Current(&pair) == S_OK && pair) {
                IInspectable *value = NULL;
                if (pair->get_Value(&value) == S_OK && value) {
                    visit(value);
                    value->Release();
                }
                pair->Release();
            }
            if (it->MoveNext(&more) != S_OK) more = 0;
        }
        it->Release();
    }
    iterable->Release();
}

static void offerFound(IInspectable *value) {
    IStoreProduct *product = (IStoreProduct *)value;
    HSTRING token = NULL;
    if (product->get_InAppOfferToken(&token) != S_OK) return;
    int k = offerOf(token);
    hstringDelete(token);
    if (k < 0) return;
    HSTRING id = NULL;
    if (product->get_StoreId(&id) != S_OK) return;
    hstringCopy(id, offers[k].storeId, 32);
    hstringDelete(id);
    if (!offers[k].storeId[0]) return;
    offerCount++;
    IStorePrice *price = NULL;
    if (product->get_Price(&price) == S_OK && price) {
        HSTRING formatted = NULL;
        if (price->get_FormattedPrice(&formatted) == S_OK) {
            hstringCopy(formatted, offers[k].price, 48);
            hstringDelete(formatted);
        }
        price->Release();
    }
    boolean owned = 0;
    if (k == SUPPORTER_OFFER && product->get_IsInUserCollection(&owned) == S_OK && owned) unlockSupporter();
}

static void licenseFound(IInspectable *value) {
    IStoreLicense *license = (IStoreLicense *)value;
    HSTRING token = NULL;
    boolean active = 0;
    if (license->get_InAppOfferToken(&token) != S_OK) return;
    if (offerOf(token) == SUPPORTER_OFFER && license->get_IsActive(&active) == S_OK && active) unlockSupporter();
    hstringDelete(token);
}

static void productsArrived(IInspectable *result) {
    IInspectable *map = NULL;
    if (!result || ((IStoreProductQueryResult *)result)->get_Products(&map) != S_OK || !map) return;
    offerCount = 0;
    memset(offers, 0, sizeof offers);
    forEachValue(map, IID_PRODUCT_PAIRS, offerFound);
    map->Release();
}

static void licenseArrived(IInspectable *result) {
    IInspectable *map = NULL;
    if (result && ((IStoreAppLicense *)result)->get_AddOnLicenses(&map) == S_OK && map) {
        forEachValue(map, IID_LICENSE_PAIRS, licenseFound);
        map->Release();
    }
    if (!restoring) return;
    restoring = false;
    storeStatus = !result ? S_STORE_FAIL : supporter ? S_THANKS : S_NOTHING;
}

static void storeFulfill(int k) {
    GUID tracking;
    if (storeOps[STORE_FULFILL] || !offers[k].storeId[0] || CoCreateGuid(&tracking) != S_OK) return;
    HSTRING id = hstringOf(offers[k].storeId);
    if (!id) return;
    storeBegan(STORE_FULFILL, storeContext->ReportConsumableFulfillmentAsync(id, 1, tracking, &storeOps[STORE_FULFILL]));
    hstringDelete(id);
}

static void purchaseArrived(IInspectable *result) {
    INT32 status = -1;
    if (result && ((IStorePurchaseResult *)result)->get_Status(&status) != S_OK) status = -1;
    if (status == PURCHASE_SUCCEEDED || status == PURCHASE_ALREADY_OWNED) {
        if (purchasing == SUPPORTER_OFFER) {
            unlockSupporter();
        } else {
            storeFulfill(purchasing);
            rememberTip();
        }
        storeStatus = S_THANKS;
    } else {
        storeStatus = status == PURCHASE_NOT_PURCHASED ? 0 : S_STORE_FAIL;
    }
}

static void storePoll() {
    for (int kind = 0; kind < STORE_OPS; kind++) {
        IStoreAsync *op = storeOps[kind];
        if (!op) continue;
        IAsyncInfo *info = NULL;
        AsyncStatus status = Error;
        if (op->QueryInterface(__uuidof(IAsyncInfo), (void **)&info) != S_OK) info = NULL;
        if (info && info->get_Status(&status) != S_OK) status = Error;
        if (status == Started) {
            info->Release();
            continue;
        }
        IInspectable *result = NULL;
        if (status != Completed || op->GetResults(&result) != S_OK) result = NULL;
        if (info) {
            info->Close();
            info->Release();
        }
        op->Release();
        storeOps[kind] = NULL;
        if (kind == STORE_PRODUCTS) productsArrived(result);
        else if (kind == STORE_LICENSE) licenseArrived(result);
        else if (kind == STORE_PURCHASE) purchaseArrived(result);
        if (result) result->Release();
    }
    for (int kind = 0; kind < STORE_OPS; kind++) if (storeOps[kind]) storeWatch();
    invalidate();
}

static void storeLoad() {
    if (storeOps[STORE_PRODUCTS] || offerCount > 0) return;
    productsAsked = true;
    if (storeOpen()) storeBegan(STORE_PRODUCTS, storeContext->GetAssociatedStoreProductsAsync(&kindList, &storeOps[STORE_PRODUCTS]));
    invalidate();
}

static void storeCheckLicense() {
    if (storeOps[STORE_LICENSE] || !storeOpen()) return;
    storeBegan(STORE_LICENSE, storeContext->GetAppLicenseAsync(&storeOps[STORE_LICENSE]));
}

static void storeBuy(int k) {
    if (storeOps[STORE_PURCHASE]) return;
    if (!storeOpen() || !offers[k].storeId[0]) {
        storeStatus = S_STORE_OFF_ANY;
        storeLoad();
        return;
    }
    HSTRING id = hstringOf(offers[k].storeId);
    if (!id || !storeBegan(STORE_PURCHASE, storeContext->RequestPurchaseAsync(id, &storeOps[STORE_PURCHASE]))) {
        storeStatus = S_STORE_FAIL;
    } else {
        purchasing = k;
        storeStatus = S_STORE_WAIT_ANY;
    }
    if (id) hstringDelete(id);
}

static void storeRestore() {
    if (!storeOpen()) {
        storeStatus = S_STORE_OFF_ANY;
        return;
    }
    storeCheckLicense();
    restoring = storeOps[STORE_LICENSE] != NULL;
    storeStatus = restoring ? S_STORE_WAIT_ANY : S_STORE_FAIL;
}

static int cellsLeft() {
    int left = 0;
    for (int i = 0; i < game.size; i++) if (!game.value[i]) left++;
    return left;
}

static Str clockString(int64_t ms) {
    int sec = (int)(ms / 1000), min = sec / 60;
    sec %= 60;
    int hour = min / 60;
    min %= 60;
    return hour > 0 ? format(L"%d:%02d:%02d", hour, min, sec) : format(L"%d:%02d", min, sec);
}

static const wchar_t *levelName(int level) {
    return text[level < 4 ? level : S_MASTER];
}

static Str levelText() {
    const wchar_t *name = levelName(game.level);
    if (game.rating <= 0) return format(L"%ls", name);
    wchar_t sep[8] = L".";
    GetLocaleInfoEx(LOCALE_NAME_USER_DEFAULT, LOCALE_SDECIMAL, sep, 8);
    return format(L"%ls %d%ls%d", name, game.rating / 10, sep, game.rating % 10);
}

static Str dateText(const char *day) {
    Str out;
    SYSTEMTIME st;
    memset(&st, 0, sizeof st);
    int y, m, d;
    dayParts(day, &y, &m, &d);
    st.wYear = (WORD)y;
    st.wMonth = (WORD)m;
    st.wDay = (WORD)d;
    if (!GetDateFormatEx(LOCALE_NAME_USER_DEFAULT, DATE_LONGDATE, &st, NULL, out.s, 512, NULL)) out = widen(day);
    return out;
}

static Str hintMessage() {
    if (game.hintKind == HINT_WRONG) return format(L"%ls", text[S_WRONG]);
    int u = game.hintUnit;
    Str s = replaceHash(text[u == 0 ? S_ROW : u == 1 ? S_COL : u == 2 ? S_BOX : u == 4 ? S_DIAG : u == 5 ? S_REVEAL : S_NAKED], DIGITS[game.hintDigit]);
    int t = game.hintTech;
    if (t > 0) s = format(L"%ls (%ls)", s.s, text[t < 7 ? S_TECH + t - 1 : S_TECH_EXTRA + t - 7]);
    return s;
}

static bool focused() {
    return window && GetForegroundWindow() == window && !IsIconic(window);
}

static void killClock() {
    if (timerOn && window) KillTimer(window, TIMER_CLOCK);
    timerOn = false;
}

static void stopTimer() {
    killClock();
    awake_release();
}

static void run() {
    killClock();
    if (!game.running) {
        awake_release();
        return;
    }
    int64_t now = nowMs();
    if (awake_expired(now)) {
        idle = true;
        game_pause(&game, now);
        awake_release();
        saveGame();
        invalidate();
        return;
    }
    awake_hold();
    invalidate();
    if (window) timerOn = SetTimer(window, TIMER_CLOCK, 1000, NULL) != 0;
}

static void resumeIfAllowed() {
    if (!overlay() && !idle && pendingLevel < 0 && focused()) game_resume(&game, nowMs());
    run();
    invalidate();
}

static void input() {
    awake_input(nowMs());
    if (idle) {
        idle = false;
        resumeIfAllowed();
    }
}

static void shown() {
    awake_input(nowMs());
    resumeIfAllowed();
}

static void hidden() {
    game_pause(&game, nowMs());
    stopTimer();
    saveGame();
    invalidate();
}

static void focusChanged(bool isFocused) {
    if (isFocused) {
        resumeIfAllowed();
        return;
    }
    game_pause(&game, nowMs());
    stopTimer();
    saveGame();
    invalidate();
}

static void drawCages(const VariantShape *shape) {
    int n = shape->n;
    float inset = cell * 0.07f;
    float width = fmaxf(1, cell * 0.035f);
    float dashes[2] = {cell * 0.09f / width, cell * 0.06f / width};
    pathBegin();
    for (int i = 0; i < shape->size; i++) {
        int k = shape->cageOf[i];
        if (k < 0) continue;
        int row = i / n, col = i % n;
        float l = boardX + col * cell + inset, r = boardX + (col + 1) * cell - inset;
        float t = boardY + row * cell + inset, b = boardY + (row + 1) * cell - inset;
        if (row == 0 || shape->cageOf[i - n] != k) { moveTo(l, t); lineTo(r, t); }
        if (row == n - 1 || shape->cageOf[i + n] != k) { moveTo(l, b); lineTo(r, b); }
        if (col == 0 || shape->cageOf[i - 1] != k) { moveTo(l, t); lineTo(l, b); }
        if (col == n - 1 || shape->cageOf[i + 1] != k) { moveTo(r, t); lineTo(r, b); }
    }
    pathStrokeWith(cNote, width, false, dashes);
    float size = cell * 0.2f;
    for (int i = 0; i < shape->size; i++) {
        if (!variant_cage_head(shape, i)) continue;
        Str sum = format(L"%d", shape->cageSum[shape->cageOf[i]]);
        float w = textWidth(sum.s, size, 1);
        float x = boardX + (i % n) * cell + inset * 0.5f;
        float y = boardY + (i / n) * cell + inset * 0.5f;
        uint32_t back = game.color[i] != 0 ? palette[game.color[i]] : i == game.selected ? cSelected : cBg;
        fillRect(x, y, x + w + size * 0.3f, y + size * 1.15f, back, 0);
        drawText(sum.s, x + size * 0.15f + w / 2, y + size * 0.58f, size, cGiven, 1);
    }
}

static void drawCrossed(int d, float nx, float ny, float size) {
    drawText(DIGITS[d], nx, ny, size, cWrong, 1);
    float r = size * 0.43f;
    pathBegin();
    moveTo(nx - r, ny + r);
    lineTo(nx + r, ny - r);
    pathStroke(cWrong, cell * 0.03f);
}

static void drawBoard() {
    int n = game.n;
    const VariantShape *shape = variant ? &variant->shape : NULL;
    bool diagonal = shape && shape->kind == VARIANT_KIND_DIAGONAL;
    int sel = game.selected;
    int selValue = sel >= 0 && game.value[sel] != 0 ? game.value[sel] : game.sticky;
    int selBit = selValue == 0 ? 0 : sudoku_bit(selValue);
    bool crossOn = game.active && game_hint_active(&game) && game.hintKind == HINT_PLACE;
    for (int i = 0; i < game.size; i++) {
        int row = i / n, col = i % n;
        uint32_t color = 0;
        if (game.color[i] != 0) color = palette[game.color[i]];
        else if (i == sel) color = cSelected;
        else if (selValue != 0 && (game.value[i] == selValue || (game.value[i] == 0 && ((game.notes[i] | game.corner[i]) & selBit) != 0))) color = cSame;
        else if (game_lit(&game, shape, i)) color = cUnit;
        else if (diagonal && (row == col || row + col == n - 1)) color = cDiag;
        if (!color) continue;
        float x = boardX + col * cell;
        float y = boardY + row * cell;
        fillRect(x, y, x + cell, y + cell, color, 0);
    }
    int noteRows = n / 3;
    bool killer = shape && shape->kind == VARIANT_KIND_KILLER;
    float noteL = killer ? cell * 0.1f : 0, noteT = killer ? cell * 0.27f : 0;
    float noteW = killer ? cell * 0.8f : cell, noteH = killer ? cell * 0.65f : cell;
    float noteSize = killer ? cell * 0.2f : cell * 0.28f;
    for (int i = 0; i < game.size; i++) {
        float x0 = boardX + (i % n) * cell;
        float y0 = boardY + (i / n) * cell;
        int v = game.value[i];
        if (v != 0) {
            bool given = game.given[i] != 0;
            bool wrong = game_conflict(&game, i) || game_wrong(&game, i);
            drawText(DIGITS[v], x0 + cell / 2, y0 + cell / 2, cell * 0.62f, wrong ? cWrong : given ? cGiven : cEntered, given ? 1 : 3);
            if (wrong) fillRect(x0 + cell * 0.3f, y0 + cell * 0.84f, x0 + cell * 0.7f, y0 + cell * 0.9f, cWrong, cell * 0.03f);
        } else if ((game.notes[i] | game.corner[i] | (crossOn ? game.hintCross[i] : 0)) != 0) {
            int cross = crossOn ? game.hintCross[i] : 0;
            for (int d = 1; d <= n; d++) {
                int b = sudoku_bit(d);
                if (((game.notes[i] | game.corner[i] | cross) & b) == 0) continue;
                float nx = x0 + noteL + ((d - 1) % 3 + 0.5f) * noteW / 3;
                float ny = y0 + noteT + ((d - 1) / 3 + 0.5f) * noteH / noteRows;
                if (cross & b) {
                    drawCrossed(d, nx, ny, noteSize);
                    continue;
                }
                bool same = d == selValue;
                bool corner = (game.corner[i] & b) != 0;
                drawText(DIGITS[d], nx, ny, noteSize, same ? cEntered : corner ? cCorner : cNote, same || corner ? 1 : 0);
            }
        }
    }
    if (killer) drawCages(shape);
    int boxH = shape ? shape->boxH : 3, boxW = shape ? shape->boxW : 3;
    for (int pass = 0; pass < 2; pass++) {
        bool thick = pass == 1;
        float width = cell * (thick ? 0.06f : 0.02f) * 9 / n;
        uint32_t color = thick ? cThick : cLine;
        for (int k = 0; k <= n; k++) {
            float p = k * cell;
            if ((k % boxH == 0) == thick) strokeLine(boardX, boardY + p, boardX + boardSize, boardY + p, color, width);
            if ((k % boxW == 0) == thick) strokeLine(boardX + p, boardY, boardX + p, boardY + boardSize, color, width);
        }
    }
    if (sel >= 0 && (highContrast || game.color[sel] != 0)) {
        float w = cell * 0.08f;
        float x = boardX + (sel % n) * cell, y = boardY + (sel / n) * cell;
        strokeRect(x + w / 2, y + w / 2, x + cell - w / 2, y + cell - w / 2, cAccent, w);
    }
}

static void drawKeys() {
    float inset = keyInset;
    for (int d = 1; d <= game.n; d++) {
        float x = keyX[d - 1];
        float y = keyY[d - 1];
        if (colorMode) {
            bool locked = d <= 7 && game.brush == (d <= 6 ? d : 0);
            float ring = locked ? keyW * 0.08f : 0;
            if (locked) fillRect(x + inset, y + inset, x + keyW - inset, y + keyH - inset, cAccent, keyW * 0.15f);
            fillRect(x + inset + ring, y + inset + ring, x + keyW - inset - ring, y + keyH - inset - ring, d <= 6 ? palette[d] : d == 7 ? cKey : cBg, keyW * 0.15f - ring);
            if (d <= 7) drawText(d <= 6 ? DIGITS[d] : L"×", x + keyW / 2, y + keyH / 2, keyDigit * 0.84f, cKeyText, 0);
            continue;
        }
        bool on = d == game.sticky;
        fillRect(x + inset, y + inset, x + keyW - inset, y + keyH - inset, on ? cAccent : cKey, keyW * 0.15f);
        int left = game.active ? game_remaining(&game, d) : game.n;
        if (left < 0) left = 0;
        drawText(DIGITS[d], x + keyW / 2, y + keyH * 0.42f, keyDigit, on ? cBg : left > 0 ? cKeyText : cMuted, 0);
        if (left > 0) drawText(DIGITS[left], x + keyW / 2, y + keyH * 0.8f, keyCount, on ? cBg : cMuted, 0);
    }
}

enum { ROW_NONE, ROW_FINISH, ROW_REDO, ROW_TARGET = 303, REDO_KEY = 304 };

static int rowAction() {
    if (!game.active || game_over(&game) || pendingLevel >= 0 || game_hint_active(&game)) return ROW_NONE;
    if (game_finishable(&game)) return ROW_FINISH;
    return game_can_redo(&game) ? ROW_REDO : ROW_NONE;
}

static const wchar_t *rowLabel() {
    int row = rowAction();
    return row == ROW_FINISH ? text[S_FINISH] : row == ROW_REDO ? text[S_REDO] : NULL;
}

static Box rowRect() {
    const wchar_t *label = rowLabel();
    if (!label) return Box{0, 0, 0, 0};
    float h = msgH * 0.74f;
    float size = fit(label, msgH * 0.36f, msgW * 0.7f);
    float w = fminf(msgW, textWidth(label, size, 3) + h * 1.4f);
    return Box{msgX + (msgW - w) / 2, msgY + (msgH - h) / 2, w, h};
}

static void drawRowAction() {
    int row = rowAction();
    if (row == ROW_NONE) return;
    const wchar_t *label = rowLabel();
    Box r = rowRect();
    float radius = r.h / 2;
    uint32_t ink = cAccent;
    if (row == ROW_FINISH) {
        fillRect(r.x, r.y, r.x + r.w, r.y + r.h, cAccent, radius);
        ink = cBg;
    } else if (highContrast) {
        float w = fmaxf(1.5f, msgH * 0.04f);
        strokeRoundRect(r.x + w / 2, r.y + w / 2, r.x + r.w - w / 2, r.y + r.h - w / 2, radius - w / 2, cAccent, w);
    } else {
        fillRect(r.x, r.y, r.x + r.w, r.y + r.h, cSame, radius);
    }
    drawText(label, r.x + r.w / 2, r.y + r.h / 2, fit(label, msgH * 0.36f, msgW * 0.7f), ink, 3);
}

static void drawMessage() {
    if (!game.active) return;
    if (!game_hint_active(&game)) {
        drawRowAction();
        return;
    }
    Str first = hintMessage();
    float cx = msgX + msgW / 2;
    float size = msgH * 0.36f;
    if (game.hintKind != HINT_PLACE) {
        drawText(first.s, cx, msgY + msgH / 2, fit(first.s, size, msgW * 0.96f), cWrong, 0);
        return;
    }
    const wchar_t *second = text[S_AGAIN];
    drawText(first.s, cx, msgY + msgH * 0.3f, fit(first.s, size, msgW * 0.96f), cAccent, 0);
    if (!explainable()) {
        drawText(second, cx, msgY + msgH * 0.72f, fit(second, size * 0.9f, msgW * 0.96f), cMuted, 0);
        return;
    }
    Str link = format(L"  %ls ›", text[S_EXPLAIN]);
    Str both = format(L"%ls%ls", second, link.s);
    float small = fit(both.s, size * 0.9f, msgW * 0.96f);
    float w1 = textWidth(second, small, 0), w2 = textWidth(link.s, small, 0);
    float left = cx - (w1 + w2) / 2;
    drawText(second, left + w1 / 2, msgY + msgH * 0.72f, small, cMuted, 0);
    drawText(link.s, left + w1 + w2 / 2, msgY + msgH * 0.72f, small, cAccent, 0);
}

static void drawIcon(int kind, float cx, float cy, float s, uint32_t color) {
    float width = s * 0.18f;
    if (kind == 0) {
        pathBegin();
        moveTo(cx + s * 0.65f, cy);
        lineTo(cx - s * 0.6f, cy);
        moveTo(cx - s * 0.1f, cy - s * 0.5f);
        lineTo(cx - s * 0.6f, cy);
        lineTo(cx - s * 0.1f, cy + s * 0.5f);
        pathStroke(color, width);
    } else if (kind == 1) {
        pathBegin();
        moveTo(cx + s * 0.686f, cy - s * 0.234f);
        lineTo(cx + s * 0.234f, cy - s * 0.686f);
        lineTo(cx - s * 0.686f, cy + s * 0.234f);
        lineTo(cx - s * 0.234f, cy + s * 0.686f);
        closeFigure();
        moveTo(cx + s * 0.134f, cy + s * 0.318f);
        lineTo(cx - s * 0.318f, cy - s * 0.134f);
        pathStroke(color, width);
    } else if (kind == 2) {
        pathBegin();
        moveTo(cx - s * 0.3f, cy + s * 0.3f);
        lineTo(cx + s * 0.5f, cy - s * 0.5f);
        pathStroke(color, s * 0.3f);
        pathBegin();
        moveTo(cx - s * 0.3f, cy + s * 0.3f);
        lineTo(cx - s * 0.62f, cy + s * 0.62f);
        pathStroke(color, s * 0.1f);
    } else if (kind == 3) {
        for (int k = 0; k < 9; k++) fillCircle(cx + (k % 3 - 1) * s * 0.5f, cy + (k / 3 - 1) * s * 0.5f, s * 0.12f, color);
    } else if (kind == 5) {
        strokeCircle(cx, cy, s * 0.62f, color, width);
        const float dots[3][2] = {{-0.25f, -0.18f}, {0.08f, -0.32f}, {0.3f, 0.05f}};
        for (int k = 0; k < 3; k++) fillCircle(cx + dots[k][0] * s, cy + dots[k][1] * s, s * 0.11f, color);
    } else {
        strokeCircle(cx, cy - s * 0.15f, s * 0.45f, color, width);
        pathBegin();
        moveTo(cx - s * 0.22f, cy + s * 0.48f);
        lineTo(cx + s * 0.22f, cy + s * 0.48f);
        moveTo(cx - s * 0.15f, cy + s * 0.7f);
        lineTo(cx + s * 0.15f, cy + s * 0.7f);
        pathStroke(color, width);
    }
}

static const wchar_t *toolLabel(int i) {
    if (i == 5) return text[S_COLOR];
    if (i == 2 && game.noteMode && game.cornerMode) return text[S_CORNER];
    return text[S_UNDO + i];
}

static void drawTools() {
    float inset = toolInset;
    bool playable = game.active && !game_over(&game);
    if (!playable) colorMode = false;
    for (int i = 0; i < TOOLS; i++) {
        float x = toolX[i];
        bool on = (i == 2 && game.noteMode) || (i == 4 && game.active && game_hint_active(&game) && game.hintKind == HINT_PLACE) || (i == 5 && colorMode);
        bool enabled = playable && (i != 0 || game.histCount > 0);
        bool filled = on && highContrast;
        fillRect(x + inset, toolY + inset, x + toolW - inset, toolY + toolH - inset, filled ? cAccent : on ? cSame : cKey, toolW * 0.15f);
        uint32_t color = filled ? cBg : !enabled ? cMuted : i == 2 && game.cornerMode ? cCorner : on ? cAccent : cKeyText;
        drawIcon(i, x + toolW / 2, toolY + toolH * 0.38f, toolH * 0.3f, color);
        const wchar_t *label = toolLabel(i);
        drawText(label, x + toolW / 2, toolY + toolH * 0.78f, fit(label, toolH * 0.17f, toolW * 0.88f), color, 0);
    }
}

static void drawTop(bool generating) {
    int level = generating ? pendingLevel : game.active ? game.level : -1;
    float size = topH * 0.42f;
    float cy = topY + topH / 2;
    if (level >= 0) {
        Str s = generating ? format(L"%ls", levelName(level)) : levelText();
        drawText(s.s, topX + topH * 0.2f + textWidth(s.s, size, 1) / 2, cy, size, cKeyText, 1);
    }
    if (game.active && !generating && showTimer) {
        bool paused = !game.running && !game_over(&game) && !overlay();
        Str clock = clockString(game_time(&game, nowMs()));
        drawText(clock.s, topX + topW / 2, cy, size, highContrast ? (paused ? cMuted : cKeyText) : paused ? withAlpha(cMuted, 0.4f) : cMuted, 2);
    }
    if (game.active && !generating && game.limited) {
        Str count = format(L"%ls", L"");
        for (int i = 0; i < GAME_MISTAKES; i++) count = format(L"%ls%ls", count.s, i < GAME_MISTAKES - game.mistakes ? L"\u2665\uFE0E" : L"\u2661");
        float shift = showTimer ? textWidth(clockString(game_time(&game, nowMs())).s, size, 2) / 2 + size * 0.6f + textWidth(count.s, size, 2) / 2 : 0;
        drawText(count.s, topX + topW / 2 + shift, cy, size, cWrong, 2);
    }
    float mx = topX + topW - topH * 0.45f;
    pathBegin();
    for (int k = -1; k <= 1; k++) {
        moveTo(mx - topH * 0.22f, cy + k * topH * 0.17f);
        lineTo(mx + topH * 0.22f, cy + k * topH * 0.17f);
    }
    pathStroke(cKeyText, topH * 0.07f);
}

static void addMenuRow(int *n, int a, int b) {
    menuItems[*n][0] = a;
    menuItemCount[*n] = 1;
    if (b >= 0) {
        menuItems[*n][1] = b;
        menuItemCount[*n] = 2;
    }
    (*n)++;
}

static void buildMenu() {
    int n = 0;
    if (variantsOpen) {
        for (int k = 0; k < 4; k++) addMenuRow(&n, 450 + k, -1);
        menuRows = n;
        return;
    }
    bool solved = game.active && game.solved;
    bool variants = menuKind >= 0;
    if (menuPage == PAGE_LEVELS) {
        int levels = variants ? VARIANT_LEVELS : SUDOKU_LEVELS;
        if (dailyMenu) addMenuRow(&n, 415, 416);
        for (int level = 0; level < levels; level++) addMenuRow(&n, 400 + level, !variants && !dailyMenu && hasHalf(level) ? 470 + level : -1);
        if (!dailyMenu) addMenuRow(&n, variants ? MENU_CLASSIC : 417, variants ? 417 : -1);
        if (cancellable()) addMenuRow(&n, 406, -1);
        addMenuRow(&n, MENU_BACK, -1);
        menuRows = n;
        return;
    }
    if (menuPage == PAGE_SETTINGS) {
        addMenuRow(&n, 405, 408);
        addMenuRow(&n, 419, -1);
        menuItems[n][0] = 441;
        for (int k = 0; k < THEMES; k++) menuItems[n][k + 1] = 460 + k;
        menuItemCount[n++] = THEMES + 1;
        addMenuRow(&n, MENU_BACK, -1);
        menuRows = n;
        return;
    }
    addMenuRow(&n, 414, -1);
    if (solved) {
        addMenuRow(&n, 412, -1);
        if (reviewOffered) addMenuRow(&n, 413, -1);
        addMenuRow(&n, MENU_NEW, -1);
        addMenuRow(&n, 411, -1);
        menuRows = n;
        return;
    }
    addMenuRow(&n, MENU_NEW, -1);
    addMenuRow(&n, 411, -1);
    addMenuRow(&n, 409, -1);
    addMenuRow(&n, MENU_SETTINGS, -1);
    if (cancellable()) addMenuRow(&n, 407, -1);
    menuRows = n;
}

static int bestSeconds() {
    if (!game.active || !game.solved || variant) return 0;
    int a[SUDOKU_LEVELS * 4];
    loadStats(a);
    return a[game.level * 4 + 3];
}

static int titleTexts(Str *lines);

static int titleLines() {
    Str lines[TITLE_MAX];
    return titleTexts(lines);
}

static void layoutMenu() {
    float base = fminf(viewW, viewH);
    menuW = base * 0.82f;
    buildMenu();
    float titleRows = 0.4f + titleLines() * 0.6f;
    menuRowH = fminf(base * 0.095f, viewH * 0.94f / (titleRows + menuRows + 0.4f));
    menuTitleH = menuRowH * titleRows;
    float total = menuTitleH + menuRows * menuRowH + menuRowH * 0.4f;
    menuX = (viewW - menuW) / 2;
    menuTop = (viewH - total) / 2;
}

static float menuRowY(int row) {
    return menuTop + menuTitleH + row * menuRowH;
}

static Box menuRowRect(int row) {
    float side = menuRowH * 0.4f;
    return rectOf(menuX + side, menuRowY(row), menuW - 2 * side, menuRowH);
}

static float themeUnit(Box row) {
    return fminf(row.h, (row.w - row.h * 0.1f) / (THEMES + 2.2f));
}

static Box themeRect(int item, Box row) {
    float h = row.h, right = row.x + row.w - h * 0.1f, unit = themeUnit(row);
    if (item == 0) return rectOf(row.x, row.y, right - THEMES * unit - row.x, h);
    return rectOf(right - (THEMES - item + 1) * unit, row.y, unit, h);
}

static Box menuItemRect(int row, int item) {
    int n = menuItemCount[row];
    float side = menuRowH * 0.4f, gap = menuRowH * 0.12f;
    if (menuItems[row][0] == 441) return themeRect(item, menuRowRect(row));
    float w = (menuW - 2 * side - gap * (n - 1)) / n;
    return rectOf(menuX + side + item * (w + gap), menuRowY(row), w, menuRowH);
}

static uint32_t themeAccent(int k) {
    if (highContrast) return (dark ? ACCENT_HC_DARK : ACCENT_HC_LIGHT)[k];
    return (dark ? THEME_DARK : THEME_LIGHT)[k][0];
}

static void drawThemeRow(Box row) {
    float h = row.h, inset = h * 0.08f;
    fillRect(row.x, row.y + inset, row.x + row.w, row.y + row.h - inset, cKey, h * 0.25f);
    Box label = themeRect(0, row);
    Str name = format(L"%ls:", text[S_THEME]);
    drawText(name.s, label.x + label.w / 2, label.y + label.h / 2, fit(name.s, h * 0.4f, label.w * 0.9f), cKeyText, 0);
    float unit = themeUnit(row), dot = unit * 0.28f;
    for (int k = 0; k < THEMES; k++) {
        Box r = themeRect(k + 1, row);
        float x = r.x + r.w / 2, y = r.y + r.h / 2;
        if (k == theme) {
            float ring = dot + unit * 0.1f;
            fillCircle(x, y, ring, cKeyText);
            fillCircle(x, y, ring - unit * 0.045f, cKey);
        }
        fillCircle(x, y, dot, themeAccent(k));
        if (k >= PAPER) fillCircle(x, y, dot * 0.72f, FULL_BG[k - PAPER]);
    }
}

static void setTheme(int value) {
    theme = value;
    prefSetInt("th", theme);
    applyTheme();
    invalidate();
}

static Box menuRectOf(int target) {
    for (int row = 0; row < menuRows; row++) {
        for (int item = 0; item < menuItemCount[row]; item++) if (menuItems[row][item] == target) return menuItemRect(row, item);
    }
    return rectOf(0, 0, 0, 0);
}

static int menuFlatCount() {
    int n = 0;
    for (int row = 0; row < menuRows; row++) for (int item = 0; item < menuItemCount[row]; item++) if (menuItems[row][item] != 441) n++;
    return n;
}

static int menuFlatTarget(int index) {
    for (int row = 0; row < menuRows; row++) {
        for (int item = 0; item < menuItemCount[row]; item++) {
            if (menuItems[row][item] == 441) continue;
            if (index-- == 0) return menuItems[row][item];
        }
    }
    return -1;
}

static const wchar_t *gameName() {
    return variant ? text[S_VARIANT_NAME + variant->shape.kind] : L"";
}

static int titleTexts(Str *lines) {
    int count = 0;
    if (variantsOpen) {
        lines[count++] = format(L"%ls", text[S_VARIANTS]);
        return count;
    }
    if (menuPage == PAGE_SETTINGS) {
        lines[count++] = format(L"%ls", text[S_SETTINGS]);
        return count;
    }
    if (menuPage == PAGE_LEVELS) {
        if (dailyMenu) {
            lines[count++] = format(L"%ls", text[S_DAILY]);
            Str date = dateText(dailyDay);
            lines[count++] = daySolved(dailyDay) ? format(L"%ls ✓", date.s) : date;
        } else {
            lines[count++] = format(L"%ls", menuKind >= 0 ? text[S_VARIANT_NAME + menuKind] : text[S_NEW]);
        }
        return count;
    }
    bool solved = game.active && game.solved;
    Str mistakes = format(L"%ls: %d/%d", text[S_MISTAKES], game.mistakes, GAME_MISTAKES);
    lines[count++] = game.active && game_lost(&game) ? mistakes : format(L"%ls", solved ? text[S_SOLVED] : text[S_TITLE]);
    if (solved) {
        Str level = levelText(), clock = clockString(game_time(&game, 0));
        lines[count++] = variant ? format(L"%ls · %ls  %ls", gameName(), level.s, clock.s) : format(L"%ls  %ls", level.s, clock.s);
        if (dailyDate[0]) lines[count++] = dateText(dailyDate);
    }
    int best = bestSeconds();
    if (best > 0) lines[count++] = format(L"%ls: %ls", text[S_BEST], clockString((int64_t)best * 1000).s);
    if (solved && game.limited) lines[count++] = mistakes;
    return count;
}

static bool menuEnabled(int target) {
    if (target == 415) return strcmp(dailyDay, ARCHIVE_FIRST) > 0;
    if (target == 416) return strcmp(dailyDay, todayKey().s) < 0;
    return true;
}

static const wchar_t *glyphless(const wchar_t *label, int glyph) {
    const wchar_t *mark = glyph == G_HEART ? L"\u2665 " : glyph == G_STAR ? L"\u2605 " : NULL;
    return mark && wcsncmp(label, mark, 2) == 0 ? label + 2 : label;
}

static void drawLabel(const wchar_t *label, int glyph, Box r, float size, uint32_t color, int style) {
    float maxWidth = r.w * 0.9f, cy = r.y + r.h / 2;
    if (glyph != G_NONE) {
        const wchar_t *bare = glyphless(label, glyph);
        float font = fit(bare, size, maxWidth), wide = textWidth(bare, font, style);
        float s = font * 0.62f, gap = font * 0.42f, room = s * 1.3f + gap;
        float spare = maxWidth - wide;
        if (spare < room && spare >= room * 0.6f) {
            s *= spare / room;
            gap *= spare / room;
            room = spare;
        }
        if (spare >= room) {
            float left = r.x + r.w / 2 - (wide + room) / 2;
            drawGlyph(glyph, left + s * 0.65f, cy, s, color);
            drawText(bare, left + room + wide / 2, cy, font, color, style);
            return;
        }
    }
    drawText(label, r.x + r.w / 2, cy, fit(label, size, maxWidth), color, style);
}

static int menuGlyph(int target) {
    if (target == 414) return G_HEART;
    if (target == 413) return G_STAR;
    if (target == 412) return G_SHARE;
    if (target == MENU_NEW) return G_PLUS;
    if (target == 411) return G_CHART;
    if (target == 409) return G_CALENDAR;
    if (target == MENU_SETTINGS) return G_GEAR;
    if (target == 407 || target == MENU_CLASSIC) return G_PLAY;
    if (target == MENU_BACK) return G_BACK;
    if (target == 406) return G_RESTORE;
    if (target == 405) return G_EYE;
    if (target == 408) return G_CLOCK;
    if (target == 419) return G_HEART;
    return G_NONE;
}

static Str menuLabel(int target) {
    if (target < 405) return format(L"%ls", levelName(target - 400));
    if (target >= 470 && target < 470 + SUDOKU_LEVELS) return format(L"%ls", text[S_RESUME]);
    if (target == 405) return format(L"%ls: %ls", text[S_ERRORS], text[game.showErrors ? S_ON : S_OFF]);
    if (target == 408) return format(L"%ls: %ls", text[S_TIMER], text[showTimer ? S_ON : S_OFF]);
    if (target == 419) return game.limited ? format(L"%ls: %d", text[S_LIMIT], GAME_MISTAKES) : format(L"%ls: %ls", text[S_LIMIT], text[S_OFF]);
    if (target == 409) return format(L"%ls", text[S_DAILY]);
    if (target == MENU_CLASSIC) return format(L"%ls", text[S_PLAY]);
    if (target == MENU_NEW) return format(L"%ls", text[S_NEW]);
    if (target == MENU_SETTINGS) return format(L"%ls", text[S_SETTINGS]);
    if (target == MENU_BACK) return format(L"%ls", text[S_CANCEL]);
    if (target == 417) return format(L"%ls", text[S_VARIANTS]);
    if (target >= 450 && target <= 452) return format(L"%ls", text[S_VARIANT_NAME + VARIANT_ORDER[target - 450]]);
    if (target == 411) return format(L"%ls", text[S_STATS]);
    if (target == 412) return format(shared ? L"%ls ✓" : L"%ls", text[S_SHARE]);
    if (target == 413) return format(L"%ls", text[S_RATE]);
    if (target == 414) return format(L"%ls", text[supporter ? S_SUPPORTER : S_SUPPORT]);
    if (target == 441) return format(L"%ls", text[S_THEME]);
    if (target >= 460 && target < 460 + THEMES) return format(L"%ls", text[S_THEME_NAME + target - 460]);
    if (target == 415 || target == 416) return format(L"%ls", text[target == 415 ? S_PREV_DAY : S_NEXT_DAY]);
    return format(L"%ls", text[target == 406 ? S_RESTART : S_CANCEL]);
}

static void drawRing(Box r) {
    float w = fmaxf(2, menuRowH * 0.06f);
    strokeRoundRect(r.x + w * 0.6f, r.y + w * 0.6f, r.x + r.w - w * 0.6f, r.y + r.h - w * 0.6f, w * 1.5f, cAccent, w);
}

static void drawMenu() {
    fillArea(0, 0, viewW, viewH, cDim);
    layoutMenu();
    float bottom = menuRowY(menuRows) + menuRowH * 0.4f;
    fillRect(menuX, menuTop, menuX + menuW, bottom, cPanel, menuRowH * 0.3f);
    bool solved = game.active && game.solved;
    float cx = menuX + menuW / 2;
    Str lines[TITLE_MAX];
    int count = titleTexts(lines);
    float y = menuTop + menuRowH * 0.7f;
    drawText(lines[0].s, cx, y, fit(lines[0].s, menuRowH * 0.5f, menuW * 0.9f), cKeyText, 1);
    for (int k = 1; k < count; k++) {
        y += menuRowH * 0.6f;
        bool result = solved && k == 1;
        drawText(lines[k].s, cx, y, fit(lines[k].s, menuRowH * (result ? 0.38f : 0.34f), menuW * 0.9f), result ? cAccent : cMuted, 0);
    }
    float inset = menuRowH * 0.08f;
    for (int row = 0; row < menuRows; row++) {
        if (menuItems[row][0] == 441) {
            drawThemeRow(menuRowRect(row));
            continue;
        }
        for (int item = 0; item < menuItemCount[row]; item++) {
            Box r = menuItemRect(row, item);
            Str label = menuLabel(menuItems[row][item]);
            fillRect(r.x, r.y + inset, r.x + r.w, r.y + r.h - inset, cKey, menuRowH * 0.25f);
            drawLabel(label.s, menuGlyph(menuItems[row][item]), r, menuRowH * 0.4f, menuEnabled(menuItems[row][item]) ? cKeyText : cMuted, 0);
        }
    }
    if (keyboardFocus) {
        if (menuCursor > menuFlatCount() - 1) menuCursor = menuFlatCount() - 1;
        if (menuCursor < 0) menuCursor = 0;
        Box r = menuRectOf(menuFlatTarget(menuCursor));
        drawRing(rectOf(r.x, r.y + inset, r.w, r.h - 2 * inset));
    }
}

static int menuTargetAt(float px, float py) {
    layoutMenu();
    float bottom = menuRowY(menuRows) + menuRowH * 0.4f;
    if (px < menuX || px > menuX + menuW || py < menuTop || py > bottom) return 499;
    for (int row = 0; row < menuRows; row++) {
        for (int item = 0; item < menuItemCount[row]; item++) if (contains(menuItemRect(row, item), px, py)) return menuItems[row][item];
    }
    return -1;
}

static void layoutStats() {
    float base = fminf(viewW, viewH);
    statsW = base * 0.9f;
    int a[SUDOKU_LEVELS * 4];
    loadStats(a);
    statsLines = 0;
    for (int level = 0; level < SUDOKU_LEVELS; level++) if (a[level * 4] > 0 || a[level * 4 + 1] > 0) statsLines++;
    float rows = 1.4f + 1 + statsLines + 1.2f + 1.2f;
    statsRowH = fminf(base * 0.085f, viewH * 0.94f / rows);
    statsX = (viewW - statsW) / 2;
    statsTop = (viewH - statsRowH * rows) / 2;
}

static Box statsCloseRect() {
    float y = statsTop + statsRowH * (1.4f + 1 + statsLines + 1.2f);
    float side = statsRowH * 0.4f;
    return rectOf(statsX + side, y, statsW - 2 * side, statsRowH);
}

static void drawStats() {
    fillArea(0, 0, viewW, viewH, cDim);
    layoutStats();
    Box close = statsCloseRect();
    fillRect(statsX, statsTop, statsX + statsW, close.y + close.h + statsRowH * 0.4f, cPanel, statsRowH * 0.3f);
    float cx = statsX + statsW / 2;
    drawText(text[S_STATS], cx, statsTop + statsRowH * 0.75f, fit(text[S_STATS], statsRowH * 0.55f, statsW * 0.9f), cKeyText, 1);
    float colX[4] = {statsX + statsW * 0.2f, statsX + statsW * 0.45f, statsX + statsW * 0.66f, statsX + statsW * 0.86f};
    float colW = statsW * 0.2f;
    float y = statsTop + statsRowH * 1.4f + statsRowH / 2;
    const wchar_t *head[4] = {L"", text[S_PLAYED], text[S_BEST], text[S_AVERAGE]};
    for (int k = 1; k < 4; k++) drawText(head[k], colX[k], y, fit(head[k], statsRowH * 0.3f, colW), cMuted, 0);
    int a[SUDOKU_LEVELS * 4];
    loadStats(a);
    for (int level = 0; level < SUDOKU_LEVELS; level++) {
        int p = a[level * 4], s = a[level * 4 + 1], t = a[level * 4 + 2], b = a[level * 4 + 3];
        if (p == 0 && s == 0) continue;
        y += statsRowH;
        Str cells[4] = {format(L"%ls", levelName(level)), format(L"%d / %d", s, p), b > 0 ? clockString((int64_t)b * 1000) : format(L"-"), s > 0 ? clockString((int64_t)llround((double)t / s) * 1000) : format(L"-")};
        for (int k = 0; k < 4; k++) drawText(cells[k].s, colX[k], y, fit(cells[k].s, statsRowH * 0.38f, k == 0 ? statsW * 0.28f : colW), cKeyText, k == 0 ? 1 : 0);
    }
    Str streak = format(L"%ls: %d", text[S_STREAK], dailyStreak());
    drawText(streak.s, cx, y + statsRowH * 1.1f, fit(streak.s, statsRowH * 0.38f, statsW * 0.9f), cMuted, 0);
    fillRect(close.x, close.y + statsRowH * 0.08f, close.x + close.w, close.y + close.h - statsRowH * 0.08f, cKey, statsRowH * 0.25f);
    drawLabel(text[S_CANCEL], G_CLOSE, close, statsRowH * 0.4f, cKeyText, 0);
    if (keyboardFocus) drawRing(rectOf(close.x, close.y + statsRowH * 0.08f, close.w, close.h - statsRowH * 0.16f));
}

static int statsTargetAt(float px, float py) {
    layoutStats();
    Box close = statsCloseRect();
    if (contains(close, px, py)) return 431;
    if (px < statsX || px > statsX + statsW || py < statsTop || py > close.y + close.h + statsRowH * 0.4f) return 431;
    return 430;
}

static const float SUPPORT_BUTTONS_TOP = 1.4f;
static const int SUPPORT_TARGETS[] = {448, 442, 443, 444, 445, 446};
static const wchar_t *const TIP_HEARTS[TIPS] = {L"♥", L"♥♥", L"♥♥♥"};
static bool supportOpen;
static float supportX, supportW, supportTop, supportRowH;
static int supportCursor;

static float supportFirstRow() {
    return supporter ? SUPPORT_BUTTONS_TOP - 1 : SUPPORT_BUTTONS_TOP;
}

static float supportPanelRows() {
    return supportFirstRow() + 5.2f;
}

static int supportTargetCount() {
    return supporter ? 5 : 6;
}

static int supportTargetAtIndex(int index) {
    return SUPPORT_TARGETS[supporter ? index + 1 : index];
}

static void layoutSupport() {
    float base = fminf(viewW, viewH);
    supportW = base * 0.9f;
    supportRowH = fminf(base * 0.095f, viewH * 0.94f / supportPanelRows());
    supportX = (viewW - supportW) / 2;
    supportTop = (viewH - supportRowH * supportPanelRows()) / 2;
}

static Box supportRect(int target) {
    float side = supportRowH * 0.4f, gap = supportRowH * 0.12f, full = supportW - 2 * side;
    float first = supportFirstRow();
    if (target >= 442 && target < 442 + TIPS) {
        float w = (full - gap * (TIPS - 1)) / TIPS;
        return rectOf(supportX + side + (target - 442) * (w + gap), supportTop + supportRowH * (first + 1), w, supportRowH);
    }
    float row = first + (target == 448 ? 0 : target == 445 ? 2 : 3.8f);
    return rectOf(supportX + side, supportTop + supportRowH * row, full, supportRowH);
}

static Str supportLabel(int target) {
    if (target == 448) {
        const wchar_t *price = offers[SUPPORTER_OFFER].price;
        return price[0] ? format(L"%ls · %ls", text[S_BECOME], price) : format(L"%ls", text[S_BECOME]);
    }
    if (target >= 442 && target < 442 + TIPS) {
        int i = target - 442;
        const wchar_t *price = offers[i + 1].price;
        return price[0] ? format(L"%ls %ls", TIP_HEARTS[i], price) : format(L"%ls", TIP_HEARTS[i]);
    }
    return format(L"%ls", text[target == 445 ? S_RESTORE : S_CANCEL]);
}

static const wchar_t *supportStatus() {
    if (storeStatus) return text[storeStatus];
    if (storeOps[STORE_PRODUCTS]) return text[S_STORE_WAIT_ANY];
    if (productsAsked && offerCount == 0) return text[S_STORE_OFF_ANY];
    return NULL;
}

static int supportCursorClamped() {
    int last = supportTargetCount() - 1;
    return supportCursor < 0 ? 0 : supportCursor > last ? last : supportCursor;
}

static void drawSupport() {
    fillArea(0, 0, viewW, viewH, cDim);
    layoutSupport();
    float h = supportRowH;
    fillRect(supportX, supportTop, supportX + supportW, supportTop + h * supportPanelRows(), cPanel, h * 0.3f);
    float cx = supportX + supportW / 2;
    const wchar_t *title = text[supporter ? S_SUPPORTER : S_SUPPORT];
    drawText(title, cx, supportTop + h * 0.75f, fit(title, h * 0.5f, supportW * 0.9f), cKeyText, 1);
    float inset = h * 0.08f;
    for (int i = 0; i < supportTargetCount(); i++) {
        int target = supportTargetAtIndex(i);
        Box r = supportRect(target);
        bool buy = target == 448;
        fillRect(r.x, r.y + inset, r.x + r.w, r.y + r.h - inset, buy ? cAccent : cKey, h * 0.25f);
        Str label = supportLabel(target);
        int glyph = buy ? G_HEART : target == 445 ? G_RESTORE : target == 446 ? G_CLOSE : G_NONE;
        drawLabel(label.s, glyph, r, h * 0.4f, buy ? cBg : cKeyText, buy ? 1 : 0);
    }
    const wchar_t *status = supportStatus();
    if (status) drawText(status, cx, supportTop + h * (supportFirstRow() + 3.4f), fit(status, h * 0.34f, supportW * 0.9f), storeStatus == S_THANKS ? cAccent : cMuted, 0);
    if (keyboardFocus) {
        supportCursor = supportCursorClamped();
        Box r = supportRect(supportTargetAtIndex(supportCursor));
        drawRing(rectOf(r.x, r.y + inset, r.w, r.h - 2 * inset));
    }
}

static int supportTargetAt(float px, float py) {
    layoutSupport();
    if (px < supportX || px > supportX + supportW || py < supportTop || py > supportTop + supportRowH * supportPanelRows()) return 446;
    for (int i = 0; i < supportTargetCount(); i++) {
        int target = supportTargetAtIndex(i);
        if (contains(supportRect(target), px, py)) return target;
    }
    return 440;
}

static void openSupport() {
    supportOpen = true;
    supportCursor = 0;
    storeStatus = 0;
    storeLoad();
    invalidate();
}

static void closeSupport() {
    supportOpen = false;
    storeStatus = 0;
    invalidate();
}

static void supportAction(int t) {
    if (t == 448 && !supporter) storeBuy(SUPPORTER_OFFER);
    else if (t >= 442 && t < 442 + TIPS) storeBuy(t - 441);
    else if (t == 445) storeRestore();
    else if (t == 446) closeSupport();
    invalidate();
}

static void moveSupportCursor(int dir) {
    if (!keyboardFocus) keyboardFocus = true;
    else supportCursor = supportCursorClamped() + (dir == 0 || dir == 2 ? -1 : 1);
    supportCursor = supportCursorClamped();
    invalidate();
}

static void paintAll() {
    fillAll(cBg);
    textBackdrop = cBg;
    syncLayout();
    bool generating = pendingLevel >= 0;
    if (wasGenerating && !generating) {
        wasGenerating = false;
        awake_input(nowMs());
        resumeIfAllowed();
    }
    drawTop(generating);
    if (generating) drawText(text[S_PREPARING], boardX + boardSize / 2, boardY + boardSize / 2, cell * 0.55f, cMuted, 0);
    else if (game.active) drawBoard();
    drawMessage();
    drawTools();
    drawKeys();
    if (overlay()) {
        if (statsOpen) drawStats();
        else if (supportOpen) drawSupport();
        else drawMenu();
    }
}

static int targetAt(float x, float y) {
    syncLayout();
    int n = game.n;
    if (x >= boardX && x < boardX + boardSize && y >= boardY && y < boardY + boardSize) {
        int row = (int)((y - boardY) / cell), col = (int)((x - boardX) / cell);
        return (row < n - 1 ? row : n - 1) * n + (col < n - 1 ? col : n - 1);
    }
    for (int i = 0; i < n; i++) {
        float keyLeft = keyX[i] - (i == 0 ? keySlopSide : 0);
        float keyRight = keyX[i] + keyW + (i == n - 1 ? keySlopSide : 0);
        if (x >= keyLeft && x < keyRight && y >= keyY[i] - keySlopTop && y < keyY[i] + keyH + keySlopBottom) return 100 + i;
    }
    for (int i = 0; i < TOOLS; i++) {
        if (x >= toolX[i] && x < toolX[i] + toolW && y >= toolY && y < toolY + toolH) return 200 + i;
    }
    if (x >= topX && x < topX + topW && y >= topY && y < topY + topH) return 300;
    if (explainable() && x >= msgX && x < msgX + msgW && y >= msgY && y < msgY + msgH) return 302;
    if (rowAction() != ROW_NONE && x >= msgX && x < msgX + msgW && y >= msgY && y < msgY + msgH) return ROW_TARGET;
    return -1;
}

static void openMenu() {
    menuOpen = true;
    menuPage = PAGE_MAIN;
    variantsOpen = false;
    menuCursor = 0;
    shared = false;
    game_pause(&game, nowMs());
    stopTimer();
    invalidate();
}

static void closeMenu() {
    menuOpen = false;
    menuPage = PAGE_MAIN;
    statsOpen = false;
    variantsOpen = false;
    shared = false;
    idle = false;
    awake_input(nowMs());
    resumeIfAllowed();
}

static void closeStats() {
    statsOpen = false;
    invalidate();
}

static void finish(bool changed) {
    if (game.solved) {
        int64_t now = nowMs();
        game_pause(&game, now);
        stopTimer();
        if (!recorded) {
            recorded = true;
            shared = false;
            if (!variant) recordSolved(game.level, (int)(game_time(&game, now) / 1000), dailyDate, dailyArchive);
            dailyMenu = false;
            reviewOffered = reviewDue();
            storeLoad();
        }
    } else if (game.active && game_lost(&game)) {
        game_pause(&game, nowMs());
        stopTimer();
        if (changed && !menuOpen) openMenu();
    } else if (game.active && !pricesFetched && cellsLeft() <= PRICE_FETCH_CELLS_LEFT) {
        pricesFetched = true;
        storeLoad();
    }
    if (changed) saveGame();
    invalidate();
}

static void openExplain() {
    wchar_t digits[82];
    digitString(game.value, digits);
    Str url = format(L"%ls%lssolver/?p=%ls&hint=%d&tech=%d&d=%d", SITE, langPath(), digits, game.hintCell, game.hintTech, game.hintDigit);
    openUrl(url.s);
}

static void act(int t) {
    if (t >= 100 && t < 109 && t - 99 > game.n) return;
    bool changed = false;
    if (t >= 100 && t < 109 && colorMode) changed = t - 99 <= 7 && game_paint(&game, t - 99 <= 6 ? t - 99 : 0);
    else if (t >= 100 && t < 109) changed = game_key(&game, t - 99);
    else if (t == 200) changed = game_undo(&game);
    else if (t == REDO_KEY) changed = game_redo(&game);
    else if (t == ROW_TARGET) {
        int row = rowAction();
        changed = row == ROW_FINISH ? game_finish(&game) : row == ROW_REDO && game_redo(&game);
    }
    else if (t == 201) changed = colorMode ? game_paint(&game, 0) : game_erase(&game);
    else if (t == 202) {
        game_cycle_notes(&game);
        changed = true;
    } else if (t == 205) {
        colorMode = !colorMode;
        game.sticky = 0;
        game.brush = GAME_NONE;
        changed = true;
    }
    else if (t == 203) changed = game_fill_notes(&game);
    else if (t == 204) changed = variant ? game_hint_variant(&game, variant) : game_hint(&game, &engine);
    else if (t == 300) {
        openMenu();
        return;
    } else if (t == 302) {
        openExplain();
        return;
    }
    finish(changed);
}

static Str shareText() {
    Str level = levelText(), clock = clockString(game_time(&game, 0));
    Str result = format(L"%ls · %ls", level.s, clock.s);
    if (variant) return format(L"%ls · %ls\n%ls%ls", gameName(), result.s, SITE, langPath());
    if (dailyDate[0]) {
        Str date = dateText(dailyDate);
        Str query = dailyArchive ? format(L"?d=%ls", widen(dailyDate).s) : format(L"");
        return format(L"%ls %ls · %ls\n%ls%lsdaily/%ls", text[S_DAILY], date.s, result.s, SITE, langPath(), query.s);
    }
    wchar_t digits[82];
    digitString(game.given, digits);
    return format(L"%ls · %ls\n%ls%ls?p=%ls", text[S_TITLE], result.s, SITE, langPath(), digits);
}

static void share() {
    Str s = shareText();
    size_t bytes = (wcslen(s.s) + 1) * sizeof(wchar_t);
    if (!OpenClipboard(window)) return;
    EmptyClipboard();
    HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (mem) {
        memcpy(GlobalLock(mem), s.s, bytes);
        GlobalUnlock(mem);
        if (SetClipboardData(CF_UNICODETEXT, mem)) shared = true;
        else GlobalFree(mem);
    }
    CloseClipboard();
    invalidate();
}

static void rateTapped() {
    prefSetInt("rv", INT_MAX);
    reviewOffered = false;
    wchar_t family[256];
    if (packageFamily(family, 256)) openUrl(format(L"ms-windows-store://review/?PFN=%ls", family).s);
    else openUrl(SITE);
    invalidate();
}

static DWORD WINAPI generateThread(void *arg);

struct Job {
    int kind, level;
    char day[11];
    bool archive;
    int *puzzle;
    Variant *shaped;
    Sudoku *worker;
};

static void startGame(int level) {
    if (pendingLevel >= 0) return;
    menuOpen = false;
    menuPage = PAGE_MAIN;
    statsOpen = false;
    supportOpen = false;
    idle = false;
    Job *job = (Job *)calloc(1, sizeof(Job));
    job->kind = menuKind;
    job->level = level;
    if (dailyMenu && job->kind < 0) memcpy(job->day, dailyDay, 11);
    job->archive = job->day[0] && strcmp(job->day, todayKey().s) != 0;
    game_pause(&game, nowMs());
    stopTimer();
    wasGenerating = true;
    pendingLevel = level;
    invalidate();
    HANDLE thread = CreateThread(NULL, 0, generateThread, job, 0, NULL);
    if (thread) CloseHandle(thread);
    else generateThread(job);
}

static DWORD WINAPI generateThread(void *arg) {
    Job *job = (Job *)arg;
    job->puzzle = (int *)calloc(81, sizeof(int));
    if (job->kind >= 0) {
        job->shaped = (Variant *)malloc(sizeof(Variant));
        variant_init(job->shaped, job->kind, random32());
        variant_generate(job->shaped, job->level, job->puzzle);
    } else {
        job->worker = (Sudoku *)malloc(sizeof(Sudoku));
        sudoku_init(job->worker, ((uint64_t)random32() << 32) ^ random32());
        if (job->day[0]) sudoku_seed(job->worker, dailySeed(job->day, job->level));
        sudoku_generate(job->worker, job->level, job->puzzle);
    }
    PostMessageW(window, WM_GENERATED, 0, (LPARAM)job);
    return 0;
}

static void generated(Job *job) {
    stashHalf();
    if (!job->shaped && !job->day[0]) prefSet(halfKey(job->level), "");
    useVariant(job->shaped);
    game_start(&game, job->puzzle, job->shaped ? job->shaped->solution : job->worker->solution, job->level);
    game.rating = job->shaped ? 0 : job->worker->rating;
    memcpy(dailyDate, job->day, 11);
    dailyArchive = job->archive;
    recorded = false;
    reviewOffered = false;
    pricesFetched = false;
    if (!job->shaped) recordStart(job->level);
    saveGame();
    pendingLevel = -1;
    free(job->puzzle);
    free(job->worker);
    free(job);
    invalidate();
}

static void resumeHalf(int level) {
    if (!(playingHalf() && game.level == level)) {
        char *half = _strdup(prefStr(halfKey(level)));
        if (!game_half(half, level)) {
            free(half);
            prefSet(halfKey(level), "");
            invalidate();
            return;
        }
        stashHalf();
        useVariant(NULL);
        game_load_half(&game, half, level);
        free(half);
        prefSet(halfKey(level), "");
        dailyDate[0] = 0;
        dailyArchive = false;
        recorded = false;
        reviewOffered = false;
        pricesFetched = false;
        game.rating = sudoku_rate(&engine, game.given);
        saveGame();
    }
    closeMenu();
}

static void showPage(int page) {
    menuPage = page;
    menuCursor = 0;
    invalidate();
}

static void menuAction(int t) {
    if (variantsOpen) {
        if (t >= 450 && t <= 452) {
            menuKind = VARIANT_ORDER[t - 450];
            dailyMenu = false;
        }
        if ((t >= 450 && t <= 453) || t == 499) {
            variantsOpen = false;
            menuPage = PAGE_LEVELS;
            menuCursor = 0;
            invalidate();
        }
        return;
    }
    if (t == MENU_NEW || t == 409) {
        dailyMenu = t == 409;
        if (dailyMenu) {
            menuKind = -1;
            memcpy(dailyDay, todayKey().s, 11);
        }
        showPage(PAGE_LEVELS);
    } else if (t == MENU_SETTINGS) {
        showPage(PAGE_SETTINGS);
    } else if (t == MENU_BACK || (t == 499 && menuPage != PAGE_MAIN)) {
        showPage(PAGE_MAIN);
    } else if (t == MENU_CLASSIC) {
        menuKind = -1;
        showPage(PAGE_LEVELS);
    } else if (t >= 400 && t < 405) {
        startGame(t - 400);
    } else if (t >= 470 && t < 470 + SUDOKU_LEVELS && menuKind < 0 && !dailyMenu) {
        resumeHalf(t - 470);
    } else if (t == 405) {
        game.showErrors = !game.showErrors;
        saveGame();
        invalidate();
    } else if (t == 419) {
        game.limited = !game.limited;
        saveGame();
        invalidate();
    } else if (t == 408) {
        showTimer = !showTimer;
        prefSet("t", showTimer ? "1" : "0");
        invalidate();
    } else if (t == 417) {
        variantsOpen = true;
        menuCursor = 0;
        invalidate();
    } else if (t >= 460 && t < 460 + THEMES) {
        setTheme(t - 460);
    } else if (t == 411) {
        statsOpen = true;
        invalidate();
    } else if (t == 412 && game.active && game.solved) {
        share();
    } else if (t == 413 && game.active && game.solved) {
        rateTapped();
    } else if (t == 414) {
        openSupport();
    } else if ((t == 415 || t == 416) && menuEnabled(t)) {
        memcpy(dailyDay, shiftDay(dailyDay, t == 415 ? -1 : 1).s, 11);
        invalidate();
    } else if (t == 406 && cancellable()) {
        game_restart(&game);
        saveGame();
        closeMenu();
    } else if ((t == 407 || t == 499) && cancellable()) {
        closeMenu();
    }
}

static void downAt(float x, float y) {
    input();
    if (overlay()) {
        downTarget = statsOpen ? statsTargetAt(x, y) : supportOpen ? supportTargetAt(x, y) : menuTargetAt(x, y);
        return;
    }
    if (pendingLevel >= 0) return;
    int t = targetAt(x, y);
    downTarget = t;
    if (t >= 0 && t < 100) finish(game_tap(&game, t));
}

static void moveAt(float x, float y) {
    if (overlay() || pendingLevel >= 0) return;
    int t = targetAt(x, y);
    if (t >= 0 && t < 100 && t != downTarget) {
        downTarget = -1;
        if (game.active && game.selected != t) {
            game_select(&game, t);
            invalidate();
        }
    }
}

static void upAt(float x, float y) {
    if (overlay()) {
        int t = statsOpen ? statsTargetAt(x, y) : supportOpen ? supportTargetAt(x, y) : menuTargetAt(x, y);
        if (t == downTarget) {
            if (statsOpen) closeStats();
            else if (supportOpen) supportAction(downTarget);
            else menuAction(downTarget);
        }
        downTarget = -1;
        return;
    }
    int t = targetAt(x, y);
    if (t >= 100 && t == downTarget) act(t);
    downTarget = -1;
}

static void moveSelection(int dir) {
    if (!game.active || game_over(&game)) return;
    int n = game.n;
    int i = game.selected < 0 ? 0 : game.selected;
    int r = i / n, c = i % n;
    if (dir == 0) r = (r + n - 1) % n;
    else if (dir == 1) r = (r + 1) % n;
    else if (dir == 2) c = (c + n - 1) % n;
    else c = (c + 1) % n;
    game_select(&game, r * n + c);
    invalidate();
}

static void moveMenuCursor(int dir) {
    layoutMenu();
    int last = menuFlatCount() - 1;
    if (!keyboardFocus) {
        keyboardFocus = true;
    } else {
        menuCursor += dir == 0 || dir == 2 ? -1 : 1;
    }
    if (menuCursor < 0) menuCursor = 0;
    if (menuCursor > last) menuCursor = last;
    invalidate();
}

static bool handleKey(WPARAM vk) {
    int dir = -1, digit = 0, tool = 0;
    bool select = false, escape = false;
    if (vk >= '1' && vk <= '9') digit = (int)(vk - '0');
    else if (vk >= VK_NUMPAD1 && vk <= VK_NUMPAD9) digit = (int)(vk - VK_NUMPAD0);
    else if (vk == VK_UP) dir = 0;
    else if (vk == VK_DOWN) dir = 1;
    else if (vk == VK_LEFT) dir = 2;
    else if (vk == VK_RIGHT) dir = 3;
    else if (vk == VK_TAB) dir = GetKeyState(VK_SHIFT) < 0 ? 2 : 3;
    else if (vk == VK_BACK || vk == VK_DELETE || vk == '0' || vk == VK_NUMPAD0) tool = 201;
    else if ((vk == 'Y' && GetKeyState(VK_CONTROL) < 0) || ((vk == 'U' || (vk == 'Z' && GetKeyState(VK_CONTROL) < 0)) && GetKeyState(VK_SHIFT) < 0)) tool = REDO_KEY;
    else if (vk == 'U' || (vk == 'Z' && GetKeyState(VK_CONTROL) < 0)) tool = 200;
    else if (vk == 'N') tool = 202;
    else if (vk == 'F') tool = 203;
    else if (vk == 'H') tool = 204;
    else if (vk == 'C') tool = 205;
    else if (vk == VK_ESCAPE) escape = true;
    else if (vk == VK_RETURN || vk == VK_SPACE) select = true;
    else return false;
    if (pendingLevel >= 0) return true;
    input();
    if (overlay()) {
        if (statsOpen) {
            if (select || escape) closeStats();
            else if (dir >= 0) {
                keyboardFocus = true;
                invalidate();
            }
            return true;
        }
        if (supportOpen) {
            if (dir >= 0) {
                moveSupportCursor(dir);
            } else if (select && !keyboardFocus) {
                keyboardFocus = true;
                invalidate();
            } else if (select) {
                supportAction(supportTargetAtIndex(supportCursorClamped()));
            } else if (escape) {
                closeSupport();
            }
            return true;
        }
        if (dir >= 0) {
            moveMenuCursor(dir);
            return true;
        }
        if (select) {
            layoutMenu();
            if (!keyboardFocus) {
                keyboardFocus = true;
                invalidate();
                return true;
            }
            menuAction(menuFlatTarget(menuCursor));
            return true;
        }
        if (escape && variantsOpen) {
            menuAction(453);
            return true;
        }
        if (escape && menuPage != PAGE_MAIN) {
            menuAction(MENU_BACK);
            return true;
        }
        if (escape && cancellable()) {
            closeMenu();
            return true;
        }
        return true;
    }
    if (digit) {
        act(99 + digit);
        return true;
    }
    if (tool) {
        act(tool);
        return true;
    }
    if (escape) {
        if (colorMode) act(205);
        else if (game.sticky) act(99 + game.sticky);
        else {
            keyboardFocus = true;
            openMenu();
        }
        return true;
    }
    if (dir >= 0) {
        moveSelection(dir);
        return true;
    }
    if (select && game.active && !game_over(&game) && game.selected >= 0) {
        finish(game_tap(&game, game.selected));
        return true;
    }
    return false;
}

static float toDip(int px) {
    return px * 96.f / dpi;
}

static int toPx(float dip) {
    return (int)lroundf(dip * dpi / 96.f);
}

static void resized() {
    RECT rc;
    GetClientRect(window, &rc);
    viewW = toDip(rc.right - rc.left);
    viewH = toDip(rc.bottom - rc.top);
    layoutWidth(viewW, viewH);
    invalidate();
}

static void savePlacement() {
    WINDOWPLACEMENT wp;
    wp.length = sizeof wp;
    if (!GetWindowPlacement(window, &wp)) return;
    RECT r = wp.rcNormalPosition;
    char buf[96];
    snprintf(buf, sizeof buf, "%ld,%ld,%ld,%ld,%d", r.left, r.top, r.right, r.bottom, wp.showCmd == SW_SHOWMAXIMIZED ? 1 : 0);
    prefSet("wp", buf);
}

static bool restorePlacement(int show) {
    long l, t, r, b;
    int maximized;
    if (sscanf(prefStr("wp"), "%ld,%ld,%ld,%ld,%d", &l, &t, &r, &b, &maximized) != 5) return false;
    RECT rect = {l, t, r, b};
    if (r - l < 200 || b - t < 200 || !MonitorFromRect(&rect, MONITOR_DEFAULTTONULL)) return false;
    WINDOWPLACEMENT wp;
    memset(&wp, 0, sizeof wp);
    wp.length = sizeof wp;
    wp.rcNormalPosition = rect;
    wp.showCmd = maximized ? SW_SHOWMAXIMIZED : show;
    return SetWindowPlacement(window, &wp) != 0;
}

static const char *selftestMode;
static int selftestStep;
static float shotW, shotH;
static int demoDigit;

static void snapshot(const char *name) {
    const char *dir = getenv("BARESUDOKU_SHOTS");
    if (!dir) return;
    if (!wic) {
        fprintf(stderr, "snapshot %s: no WIC\n", name);
        return;
    }
    float saveW = viewW, saveH = viewH;
    if (shotW > 0) {
        viewW = shotW;
        viewH = shotH;
        layoutWidth(viewW, viewH);
    }
    UINT pw = (UINT)lroundf(viewW), ph = (UINT)lroundf(viewH);
    Canvas shot;
    memset(&shot, 0, sizeof shot);
    Canvas *saved = canvas;
    HRESULT hr = E_FAIL;
    if (canvasOpen(&shot, pw, ph, 1)) {
        canvas = &shot;
        paintAll();
        GdipFlush(shot.graphics, FlushIntentionSync);
        canvas = saved;
        hr = S_OK;
    }
    uint8_t *pixels = (uint8_t *)malloc((size_t)pw * ph * 4);
    if (hr == S_OK && pixels) {
        for (UINT y = 0; y < ph; y++) {
            memcpy(pixels + (size_t)y * pw * 4, shot.bits + (size_t)y * (size_t)shot.stride, (size_t)pw * 4);
            for (UINT x = 0; x < pw; x++) pixels[((size_t)y * pw + x) * 4 + 3] = 255;
        }
    } else {
        hr = E_FAIL;
    }
    IWICBitmap *bitmap = NULL;
    if (hr == S_OK) hr = wic->CreateBitmapFromMemory(pw, ph, GUID_WICPixelFormat32bppBGRA, pw * 4, pw * ph * 4, pixels, &bitmap);
    if (hr != S_OK) fprintf(stderr, "snapshot %s: render failed %08lx\n", name, (unsigned long)hr);
    if (hr == S_OK) {
        Str path = format(L"%ls\\%ls.png", widen(dir).s, widen(name).s);
        IWICStream *stream = NULL;
        IWICBitmapEncoder *encoder = NULL;
        IWICBitmapFrameEncode *frame = NULL;
        if (wic->CreateStream(&stream) == S_OK && stream->InitializeFromFilename(path.s, GENERIC_WRITE) == S_OK &&
            wic->CreateEncoder(GUID_ContainerFormatPng, NULL, &encoder) == S_OK && encoder->Initialize(stream, WICBitmapEncoderNoCache) == S_OK &&
            encoder->CreateNewFrame(&frame, NULL) == S_OK && frame->Initialize(NULL) == S_OK) {
            WICPixelFormatGUID pixelFormat = GUID_WICPixelFormat32bppBGRA;
            frame->SetSize(pw, ph);
            frame->SetPixelFormat(&pixelFormat);
            frame->WriteSource(bitmap, NULL);
            frame->Commit();
            encoder->Commit();
        } else {
            fprintf(stderr, "snapshot %s: png failed\n", name);
        }
        if (frame) frame->Release();
        if (encoder) encoder->Release();
        if (stream) stream->Release();
    }
    if (bitmap) bitmap->Release();
    free(pixels);
    canvasFree(&shot);
    viewW = saveW;
    viewH = saveH;
    layoutWidth(viewW, viewH);
}

static void press(float x, float y) {
    downAt(x, y);
    upAt(x, y);
}

static void pressMenu(int target) {
    layoutMenu();
    Box r = menuRectOf(target);
    if (r.w <= 0 && !variantsOpen) {
        bool levels = (target >= 400 && target < 405) || (target >= 470 && target < 475) || target == 415 || target == 416 || target == 417 || target == 406 || target == MENU_CLASSIC;
        bool settings = target == 405 || target == 408 || target == 419 || (target >= 460 && target < 460 + THEMES);
        menuPage = levels ? PAGE_LEVELS : settings ? PAGE_SETTINGS : PAGE_MAIN;
        layoutMenu();
        r = menuRectOf(target);
    }
    press(r.x + r.w / 2, r.y + r.h / 2);
}

static void pressCell(int i) {
    press(boardX + (i % game.n + 0.5f) * cell, boardY + (i / game.n + 0.5f) * cell);
}

static void pressKey(int i) {
    press(keyX[i] + keyW / 2, keyY[i] + keyH / 2);
}

static void pressTool(int i) {
    press(toolX[i] + toolW / 2, toolY + toolH / 2);
}

static void pressMenuButton() {
    press(topX + topW - topH * 0.45f, topY + topH / 2);
}

static void selftestNext(int delayMs) {
    SetTimer(window, TIMER_SELFTEST, (UINT)delayMs, NULL);
}

static void pressSupport(int target) {
    layoutSupport();
    Box r = supportRect(target);
    press(r.x + r.w / 2, r.y + r.h / 2);
}

static int supportPhase;

static void supportTest() {
    int delay = 600;
    int phase = supportPhase;
    if (phase == 0) {
        snapshot("support-0-menu");
        pressMenu(414);
    } else if (phase == 1) {
        snapshot("support-1-store-off");
    } else if (phase == 2) {
        pressSupport(448);
        pressSupport(442);
        pressSupport(444);
        pressSupport(445);
        snapshot("support-2-pressed");
    } else if (phase == 3) {
        handleKey(VK_DOWN);
        handleKey(VK_DOWN);
        snapshot("support-3-keyboard");
    } else if (phase == 4) {
        handleKey(VK_ESCAPE);
        pressMenu(400);
    } else if (phase == 5 || phase == 7 || phase == 11) {
        if (game.active && !game.solved) {
            pressTool(4);
            pressTool(4);
            delay = 20;
            supportPhase--;
        } else {
            delay = 2200;
        }
    } else if (phase == 6) {
        snapshot("support-4-card");
        pressMenu(400);
    } else if (phase == 8) {
        snapshot("support-5-rate-no-auto-open");
        unlockSupporter();
        pressMenu(414);
    } else if (phase == 9) {
        snapshot("support-6-supporter");
        handleKey(VK_ESCAPE);
        snapshot("support-7-supporter-menu");
    } else if (phase == 10) {
        pressMenu(400);
    } else if (phase == 12) {
        snapshot("support-8-paid-no-auto-open");
    }
    supportPhase++;
    const wchar_t *status = supportStatus();
    fprintf(stderr, "supporttest %d: menu=%d support=%d supporter=%d active=%d solved=%d rate=%d prices=%d asked=%d focus=%d cursor=%d status=%ls\n", phase, menuOpen, supportOpen, supporter, game.active, game.solved, reviewOffered, pricesFetched, productsAsked, keyboardFocus, supportCursor, status ? status : L"-");
    if (phase < 12) selftestNext(delay);
    else PostMessageW(window, WM_CLOSE, 0, 0);
}

static int dailyPhase;
static int dailyGivens[81];

static bool sameGivens() {
    for (int i = 0; i < 81; i++) if (game.given[i] != dailyGivens[i]) return false;
    return true;
}

static void openMenuForTest() {
    if (supportOpen) closeSupport();
    if (!menuOpen) pressMenuButton();
}

static void dailyTest() {
    int delay = 600;
    int phase = dailyPhase;
    if (phase == 0) {
        fprintf(stderr, "dailytest launch: daily=%d date=%s day=%s solved=%d\n", dailyMenu, dailyDate, dailyDay, game.active && game.solved);
        openMenuForTest();
        if (!dailyMenu) pressMenu(409);
        pressMenu(402);
    } else if (phase == 1 || phase == 4) {
        if (phase == 1 && dailyGivens[0] == 0 && dailyGivens[80] == 0) for (int i = 0; i < 81; i++) dailyGivens[i] = game.given[i];
        if (game.active && !game.solved) {
            pressTool(4);
            pressTool(4);
            delay = 20;
            dailyPhase--;
        } else {
            delay = 2200;
        }
    } else if (phase == 2) {
        fprintf(stderr, "dailytest solved: daily=%d date=%s\n", dailyMenu, dailyDate);
        openMenuForTest();
        pressMenu(402);
    } else if (phase == 3) {
        fprintf(stderr, "dailytest new game: daily=%d date=%s same=%d\n", dailyMenu, dailyDate, sameGivens());
        openMenuForTest();
        pressMenu(409);
        pressMenu(402);
    } else if (phase == 5) {
        fprintf(stderr, "dailytest saved: daily=%d date=%s same=%d solved=%d\n", dailyMenu, dailyDate, sameGivens(), game.solved);
    }
    dailyPhase++;
    if (phase < 5) selftestNext(delay);
    else PostMessageW(window, WM_CLOSE, 0, 0);
}

static int halfGivens[81];

static int filledCells() {
    int n = 0;
    for (int i = 0; i < 81; i++) if (game.value[i] != 0) n++;
    return n;
}

static void halvesTest(int step) {
    static int filled, errors;
    if (step == 0) {
        openMenuForTest();
        pressMenu(400);
    } else if (step == 1) {
        pressTool(4);
        pressTool(4);
        filled = filledCells();
        memcpy(halfGivens, game.given, sizeof halfGivens);
        openMenuForTest();
        pressMenu(401);
    } else if (step == 2) {
        fprintf(stderr, "halves medium: level=%d g0=%d g1=%d\n", game.level, prefStr("g0")[0] != 0, prefStr("g1")[0] != 0);
        openMenuForTest();
        pressMenu(405);
        errors = game.showErrors;
        layoutMenu();
        fprintf(stderr, "halves menu: row0=%d,%d row1=%d\n", menuItemCount[0], menuItems[0][1], menuItemCount[1]);
        pressMenu(470);
    } else if (step == 3) {
        bool same = memcmp(halfGivens, game.given, sizeof halfGivens) == 0;
        fprintf(stderr, "halves resumed: level=%d same=%d filled=%d/%d errors=%d/%d g0=%d g1=%d menu=%d\n", game.level, same, filledCells(), filled, game.showErrors, errors, prefStr("g0")[0] != 0, prefStr("g1")[0] != 0, menuOpen);
        openMenuForTest();
        pressMenu(400);
    } else if (step == 4) {
        bool same = memcmp(halfGivens, game.given, sizeof halfGivens) == 0;
        fprintf(stderr, "halves new easy: level=%d same=%d g0=%d g1=%d\n", game.level, same, prefStr("g0")[0] != 0, prefStr("g1")[0] != 0);
        openMenuForTest();
        pressMenu(409);
        layoutMenu();
        int pairs = 0;
        for (int row = 0; row < menuRows; row++) if (menuItemCount[row] == 2 && menuItems[row][1] >= 470 && menuItems[row][1] < 475) pairs++;
        fprintf(stderr, "halves daily menu: resume rows=%d\n", pairs);
        pressMenu(MENU_NEW);
        pressMenu(471);
    } else {
        fprintf(stderr, "halves medium again: level=%d g0=%d g1=%d menu=%d\n", game.level, prefStr("g0")[0] != 0, prefStr("g1")[0] != 0, menuOpen);
    }
    if (step < 5) selftestNext(400);
    else PostMessageW(window, WM_CLOSE, 0, 0);
}

static void selftestRun() {
    int step = selftestStep++;
    if (pendingLevel >= 0) {
        selftestStep = step;
        selftestNext(300);
        return;
    }
    if (strcmp(selftestMode, "demo") == 0) {
        int given = 0;
        while (given < 80 && game.given[given] == 0) given++;
        if (step == 0) { forcedDark = 0; applyTheme(); pressMenu(402); }
        else if (step <= 12) pressTool(4);
        else if (step == 13) { pressCell(given); snapshot("1-board"); }
        else if (step == 14) {
            demoDigit = 1;
            for (int d = 2; d <= 9; d++) if (game_remaining(&game, d) > game_remaining(&game, demoDigit)) demoDigit = d;
            pressCell(given);
            pressKey(demoDigit - 1);
            snapshot("2-lock");
        }
        else if (step == 15) { pressKey(demoDigit - 1); pressTool(4); snapshot("3-hint"); }
        else if (step == 16) { pressMenuButton(); snapshot("4-menu"); }
        else if (step == 17) pressMenu(407);
        else if (step == 18) { forcedDark = 1; applyTheme(); snapshot("5-dark"); }
        fprintf(stderr, "demo %d: sel=%d sticky=%d hint=%d menu=%d size=%.0fx%.0f\n", step, game.selected, game.sticky, game.hintKind, menuOpen, viewW, viewH);
        if (step < 18) selftestNext(400);
        else PostMessageW(window, WM_CLOSE, 0, 0);
        return;
    }
    if (strcmp(selftestMode, "solve") == 0) {
        if (step == 0) pressMenu(400);
        else if (game.active && !game.solved) {
            pressTool(4);
            pressTool(4);
        }
        fprintf(stderr, "solvetest %d: active=%d solved=%d\n", step, game.active, game.solved);
        if (game.solved) {
            snapshot("solved");
            layoutMenu();
            fprintf(stderr, "solved menu rows=%d rate=%d stats=%s\n", menuRows, reviewOffered, prefStr("st"));
            PostMessageW(window, WM_CLOSE, 0, 0);
        } else if (step < 400) selftestNext(20);
        return;
    }
    if (strcmp(selftestMode, "variants") == 0) {
        static const int menuSteps[3][2] = {{450, 401}, {451, 402}, {452, 400}};
        int round = step / 5, phase = step % 5;
        if (round < 3) {
            if (phase == 0) { if (!menuOpen) pressMenuButton(); pressMenu(417); }
            else if (phase == 1) pressMenu(menuSteps[round][0]);
            else if (phase == 2) pressMenu(menuSteps[round][1]);
            else if (phase == 3) { pressTool(4); char name[16]; snprintf(name, sizeof name, "v%d-hint", round); snapshot(name); }
            else { pressTool(4); pressTool(3); char name[16]; snprintf(name, sizeof name, "v%d-notes", round); snapshot(name); }
        }
        fprintf(stderr, "variants %d: kind=%d size=%d n=%d active=%d hint=%d menu=%d variantsOpen=%d\n", step, variant ? variant->shape.kind : -1, game.size, game.n, game.active, game.hintKind, menuOpen, variantsOpen);
        if (step < 14) selftestNext(300);
        else PostMessageW(window, WM_CLOSE, 0, 0);
        return;
    }
    if (strcmp(selftestMode, "support") == 0) {
        supportTest();
        return;
    }
    if (strcmp(selftestMode, "themes") == 0) {
        if (step == 0) pressMenu(400);
        else if (step == 1) { pressMenuButton(); snapshot("themes-main"); }
        else if (step == 2) { pressMenu(MENU_NEW); snapshot("themes-new"); }
        else if (step == 3) { pressMenu(MENU_BACK); pressMenu(MENU_SETTINGS); snapshot("themes-settings"); }
        else if (step <= 6) {
            pressMenu(460 + NAVY + step - 4);
            char name[16];
            snprintf(name, sizeof name, "themes-menu-%d", NAVY + step - 4);
            snapshot(name);
            pressMenu(MENU_BACK);
            pressMenu(407);
            pressCell(40);
            snprintf(name, sizeof name, "themes-%d", NAVY + step - 4);
            snapshot(name);
            pressMenuButton();
            pressMenu(MENU_SETTINGS);
        }
        fprintf(stderr, "themestest %d: theme=%d page=%d menu=%d rows=%d\n", step, theme, menuPage, menuOpen, menuRows);
        if (step < 6) selftestNext(500);
        else PostMessageW(window, WM_CLOSE, 0, 0);
        return;
    }
    if (strcmp(selftestMode, "daily") == 0) {
        dailyTest();
        return;
    }
    if (strcmp(selftestMode, "finish") == 0) {
        float rowX = msgX + msgW / 2, rowY = msgY + msgH / 2;
        if (step == 0) { forcedDark = 0; applyTheme(); pressMenu(400); }
        else if (step == 1) {
            int moves = 0;
            for (int i = 0; i < game.size && moves < 3; i++) {
                if (game.value[i] != 0) continue;
                game_select(&game, i);
                game_enter(&game, game.solution[i]);
                moves++;
            }
            game_select(&game, GAME_NONE);
            pressTool(0);
            pressTool(0);
            snapshot("redo");
        } else if (step == 2) { press(rowX, rowY); snapshot("redo-after"); }
        else if (step == 3) {
            for (int i = 0; i < game.size && !game_finishable(&game); i++) {
                if (game.value[i] != 0) continue;
                game_select(&game, i);
                game_enter(&game, game.solution[i]);
            }
            game_select(&game, GAME_NONE);
            finish(true);
            snapshot("finish");
        } else if (step == 4) { press(rowX, rowY); snapshot("finish-done"); }
        fprintf(stderr, "finishtest %d: row=%d redo=%d finishable=%d solved=%d hist=%d\n", step, rowAction(), game.redoCount, game_finishable(&game), game.solved, game.histCount);
        if (step < 4) selftestNext(500);
        else PostMessageW(window, WM_CLOSE, 0, 0);
        return;
    }
    if (strcmp(selftestMode, "halves") == 0) {
        halvesTest(step);
        return;
    }
    if (step == 0) pressMenu(400);
    else if (step == 1) pressKey(2);
    else if (step == 2) pressCell(0);
    else if (step == 3) pressTool(2);
    else if (step == 4) pressCell(1);
    else if (step == 5) pressTool(4);
    else if (step == 6) { pressMenuButton(); snapshot("menu"); }
    else if (step == 7) { handleKey(VK_DOWN); snapshot("menu-keyboard"); }
    else if (step == 8) pressMenu(407);
    else if (step == 9) { pressMenuButton(); pressMenu(411); snapshot("stats"); }
    else if (step == 10) { closeStats(); pressMenu(409); snapshot("daily"); }
    else if (step == 11) { pressMenu(415); pressMenu(460 + 2); snapshot("archive-purple"); }
    fprintf(stderr, "selftest %d: active=%d pending=%d sel=%d sticky=%d note=%d v0=%d given0=%d n1=%d given1=%d hint=%d menu=%d rows=%d theme=%d day=%s\n", step, game.active, pendingLevel, game.selected, game.sticky, game.noteMode, game.value[0], game.given[0], game.notes[1], game.given[1], game.hintKind, menuOpen, menuRows, theme, dailyDay);
    if (step < 11) selftestNext(400);
    else PostMessageW(window, WM_CLOSE, 0, 0);
}

static LRESULT CALLBACK windowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_SIZE:
        if (wParam == SIZE_MINIMIZED) {
            hidden();
            return 0;
        }
        resized();
        return 0;
    case WM_DPICHANGED: {
        dpi = HIWORD(wParam);
        RECT *r = (RECT *)lParam;
        SetWindowPos(hwnd, NULL, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
        resized();
        return 0;
    }
    case WM_GETMINMAXINFO: {
        MINMAXINFO *info = (MINMAXINFO *)lParam;
        info->ptMinTrackSize.x = toPx(420);
        info->ptMinTrackSize.y = toPx(480);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        if (canvasOpen(&screenCanvas, (UINT)(rc.right - rc.left), (UINT)(rc.bottom - rc.top), dpi / 96.f)) {
            canvas = &screenCanvas;
            paintAll();
            GdipFlush(screenCanvas.graphics, FlushIntentionSync);
            BitBlt(ps.hdc, 0, 0, rc.right - rc.left, rc.bottom - rc.top, screenCanvas.dc, 0, 0, SRCCOPY);
        }
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_LBUTTONDOWN:
        SetCapture(hwnd);
        if (keyboardFocus) {
            keyboardFocus = false;
            invalidate();
        }
        downAt(toDip(GET_X_LPARAM(lParam)), toDip(GET_Y_LPARAM(lParam)));
        return 0;
    case WM_MOUSEMOVE:
        if (GetCapture() == hwnd) moveAt(toDip(GET_X_LPARAM(lParam)), toDip(GET_Y_LPARAM(lParam)));
        return 0;
    case WM_LBUTTONUP:
        if (GetCapture() == hwnd) {
            upAt(toDip(GET_X_LPARAM(lParam)), toDip(GET_Y_LPARAM(lParam)));
            ReleaseCapture();
        }
        return 0;
    case WM_CAPTURECHANGED:
        downTarget = -1;
        return 0;
    case WM_KEYDOWN:
        if (handleKey(wParam)) return 0;
        break;
    case WM_TIMER:
        KillTimer(hwnd, wParam);
        if (wParam == TIMER_CLOCK) {
            timerOn = false;
            run();
        } else if (wParam == TIMER_SELFTEST && selftestMode) {
            selftestRun();
        } else if (wParam == TIMER_STORE) {
            storePoll();
        }
        return 0;
    case WM_ACTIVATE:
        focusChanged(LOWORD(wParam) != WA_INACTIVE && !HIWORD(wParam));
        break;
    case WM_SETTINGCHANGE:
        if (wParam == SPI_SETHIGHCONTRAST || (lParam && wcscmp((const wchar_t *)lParam, L"ImmersiveColorSet") == 0)) {
            applyTheme();
            invalidate();
        }
        break;
    case WM_THEMECHANGED:
        applyTheme();
        invalidate();
        break;
    case WM_GENERATED:
        generated((Job *)lParam);
        return 0;
    case WM_QUERYENDSESSION:
        game_pause(&game, nowMs());
        saveGame();
        savePlacement();
        prefsFlush();
        return TRUE;
    case WM_CLOSE:
        game_pause(&game, nowMs());
        saveGame();
        savePlacement();
        prefsFlush();
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static void languageCodeOf(const wchar_t *tag, char *code, size_t size) {
    char language[12] = "", script[12] = "", region[12] = "", piece[12];
    size_t length = 0;
    int part = 0;
    for (const wchar_t *p = tag;; p++) {
        if (*p == L'-' || *p == L'_' || *p == 0) {
            piece[length] = 0;
            if (part == 0) memcpy(language, piece, length + 1);
            else if (length == 4 && !script[0]) memcpy(script, piece, length + 1);
            else if ((length == 2 || length == 3) && !region[0]) memcpy(region, piece, length + 1);
            part++;
            length = 0;
            if (!*p) break;
            continue;
        }
        wchar_t c = *p >= L'A' && *p <= L'Z' ? *p + 32 : *p;
        if (length < sizeof(piece) - 1) piece[length++] = c < 128 ? (char)c : '?';
    }
    const char *result = language;
    if (!strcmp(language, "zh")) {
        bool traditional = script[0] ? !strcmp(script, "hant") : !strcmp(region, "tw") || !strcmp(region, "hk") || !strcmp(region, "mo");
        result = traditional ? "zh-Hant" : "zh-Hans";
    } else if (!strcmp(language, "az") && !strcmp(script, "arab")) {
        result = "azb";
    } else if (!strcmp(language, "fil")) {
        result = "tl";
    } else if (!strcmp(language, "no") || !strcmp(language, "nn")) {
        result = "nb";
    } else if (!strcmp(language, "iw")) {
        result = "he";
    } else if (!strcmp(language, "in")) {
        result = "id";
    }
    snprintf(code, size, "%s", result);
}

static wchar_t *preferredLanguageTags() {
    const char *forced = getenv("BARESUDOKU_LANG");
    if (forced) {
        size_t size = strlen(forced) + 2;
        wchar_t *tags = (wchar_t *)calloc(size, sizeof(wchar_t));
        if (tags) MultiByteToWideChar(CP_UTF8, 0, forced, -1, tags, (int)size - 1);
        return tags;
    }
    ULONG count = 0, size = 0;
    if (!GetUserPreferredUILanguages(MUI_LANGUAGE_NAME, &count, NULL, &size) || size == 0) return NULL;
    wchar_t *tags = (wchar_t *)calloc(size + 1, sizeof(wchar_t));
    if (tags && !GetUserPreferredUILanguages(MUI_LANGUAGE_NAME, &count, tags, &size)) tags[0] = 0;
    return tags;
}

static const uint8_t *findBytes(const uint8_t *data, size_t length, const char *needle, size_t needleLength) {
    for (size_t at = 0; at + needleLength <= length; at++) {
        if (memcmp(data + at, needle, needleLength) == 0) return data + at;
    }
    return NULL;
}

static void useLanguagePack(const uint8_t *raw, size_t at, const char *code) {
    size_t capacity = TEXT_RAW + TEXT_KEYS;
    wchar_t *wide = (wchar_t *)malloc(capacity * sizeof(wchar_t));
    if (!wide) return;
    size_t used = 0;
    for (int key = 0; key < TEXT_KEYS && at < TEXT_RAW; key++) {
        size_t end = at;
        while (end < TEXT_RAW && raw[end] != '\n') end++;
        int written = MultiByteToWideChar(CP_UTF8, 0, (const char *)raw + at, (int)(end - at), wide + used, (int)(capacity - used - 1));
        if (written > 0) {
            wide[used + written] = 0;
            localized[TEXT_SLOTS[key]] = wide + used;
            used += written + 1;
        }
        at = end + 1;
    }
    MultiByteToWideChar(CP_UTF8, 0, code, -1, langCode, 16);
}

static void loadTexts() {
    for (int i = 0; i < TEXT_TOTAL; i++) localized[i] = EN[i];
    text = localized;
    langCode[0] = 0;
    uint8_t *raw = (uint8_t *)malloc(TEXT_RAW);
    wchar_t *tags = preferredLanguageTags();
    if (raw && tags && inflate_raw(TEXT_PACK, sizeof(TEXT_PACK), raw, TEXT_RAW) == TEXT_RAW) {
        for (const wchar_t *tag = tags; *tag; tag += wcslen(tag) + 1) {
            char code[16], head[24];
            languageCodeOf(tag, code, sizeof(code));
            if (!strcmp(code, "en")) break;
            int headLength = snprintf(head, sizeof(head), "\x1e%s\n", code);
            const uint8_t *found = findBytes(raw, TEXT_RAW, head, headLength);
            if (!found) continue;
            useLanguagePack(raw, found - raw + headLength, code);
            break;
        }
    }
    free(tags);
    free(raw);
}

static void restoreState() {
    sudoku_init(&engine, ((uint64_t)random32() << 32) ^ random32());
    game_init(&game);
    if (restoreVariant()) game_decode(&game, prefStr("g"));
    if (!game.active) useVariant(NULL);
    if (game.active) {
        const char *dd = prefStr("dd");
        if (strlen(dd) == 10) memcpy(dailyDate, dd, 11);
    }
    dailyMenu = dailyDate[0] != 0 && !game.solved;
    menuKind = variant ? variant->shape.kind : -1;
    showTimer = strcmp(prefStr("t"), "0") != 0;
    supporter = strcmp(prefStr("sp"), "1") == 0;
    tipped = strcmp(prefStr("tp"), "1") == 0;
    theme = prefInt("th");
    if (theme < 0) theme = 0;
    if (theme > THEMES - 1) theme = THEMES - 1;
    dailyArchive = game.active && strcmp(prefStr("da"), "1") == 0;
    loadHalves();
    memcpy(dailyDay, dailyMenu ? dailyDate : todayKey().s, 11);
    recorded = game.solved;
    if (game.active && !variant) game.rating = sudoku_rate(&engine, game.given);
    menuOpen = !game.active && pendingLevel < 0;
    awake_input(nowMs());
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show) {
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    prefsOpen();
    loadTexts();
    restoreState();
    const char *font = getenv("BARESUDOKU_FONT");
    static wchar_t fontName[64];
    if (font) {
        MultiByteToWideChar(CP_UTF8, 0, font, -1, fontName, 64);
        fontFamily = fontName;
    }
    GdiplusStartupInput gdiplusInput;
    if (GdiplusStartup(&gdiplusToken, &gdiplusInput, NULL) != Ok) return 1;
    if (GdipCreateSolidFill(0xFF000000, &solid) != Ok) return 1;
    if (DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), (IUnknown **)&dwrite) != S_OK) return 1;
    if (dwrite->GetGdiInterop(&gdiInterop) != S_OK) return 1;
    if (dwrite->CreateRenderingParams(&renderingParams) != S_OK) return 1;
    CoCreateInstance(CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER, IID_IWICImagingFactory, (void **)&wic);
    if (dwrite->CreateTypography(&tabular) == S_OK) {
        DWRITE_FONT_FEATURE feature = {DWRITE_FONT_FEATURE_TAG_TABULAR_FIGURES, 1};
        tabular->AddFontFeature(feature);
    }
    loadFontMetrics();
    applyTheme();

    WNDCLASSEXW wc;
    memset(&wc, 0, sizeof wc);
    wc.cbSize = sizeof wc;
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = windowProc;
    wc.hInstance = instance;
    wc.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(1));
    wc.hIconSm = (HICON)LoadImageW(instance, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0);
    wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    wc.lpszClassName = L"BareSudoku";
    RegisterClassExW(&wc);

    selftestMode = getenv("BARESUDOKU_SELFTEST");
    const char *size = getenv("BARESUDOKU_SHOT_SIZE");
    if (size && sscanf(size, "%fx%f", &shotW, &shotH) != 2) shotW = shotH = 0;
    HDC screen = GetDC(NULL);
    dpi = (UINT)GetDeviceCaps(screen, LOGPIXELSX);
    ReleaseDC(NULL, screen);
    float clientW = shotW > 0 ? shotW : 1100, clientH = shotH > 0 ? shotH : 760;
    RECT rect = {0, 0, toPx(clientW), toPx(clientH)};
    DWORD style = WS_OVERLAPPEDWINDOW;
    AdjustWindowRectEx(&rect, style, FALSE, 0);
    window = CreateWindowExW(0, L"BareSudoku", text[S_TITLE], style, CW_USEDEFAULT, CW_USEDEFAULT, rect.right - rect.left, rect.bottom - rect.top, NULL, NULL, instance, NULL);
    if (!window) return 1;
    dpi = GetDpiForWindow(window);
    applyTitleBar();
    if (selftestMode || !restorePlacement(show)) ShowWindow(window, show);
    UpdateWindow(window);
    resized();
    shown();
    storeCheckLicense();
    if (selftestMode) selftestNext(800);

    MSG message;
    while (GetMessageW(&message, NULL, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
        prefsFlush();
    }
    prefsFlush();
    return 0;
}
