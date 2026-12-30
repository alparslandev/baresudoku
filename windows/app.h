#ifndef APP_H
#define APP_H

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

enum { MENU_MAX = 20, TOOLS = 6, TITLE_MAX = 6 };
enum { WM_GENERATED = WM_APP + 1 };
enum { TIMER_CLOCK = 1, TIMER_SELFTEST = 2, TIMER_STORE = 3 };

struct Str { wchar_t s[512]; };
struct Day { char s[11]; };
struct Box { float x, y, w, h; };

inline Box rectOf(float x, float y, float w, float h) {
    Box r = {x, y, w, h};
    return r;
}

inline bool contains(Box r, float px, float py) {
    return px >= r.x && px < r.x + r.w && py >= r.y && py < r.y + r.h;
}

using namespace Gdiplus;
using namespace Gdiplus::DllExports;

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

enum { G_NONE = -1, G_HEART, G_PLUS, G_PLAY, G_CHART, G_CALENDAR, G_GEAR, G_BACK, G_SHARE, G_CLOSE, G_TROPHY, G_STAR, G_EYE, G_CLOCK, G_RESTORE };

enum { SUPPORTER_OFFER = 0, OFFERS = TIPS + 1, KINDS = 3 };

static const int PRICE_FETCH_CELLS_LEFT = 10;

enum { ROW_NONE, ROW_FINISH, ROW_REDO, ROW_TARGET = 303, REDO_KEY = 304 };
enum { WHY_PREV = 310, WHY_NEXT, WHY_CLOSE, WHY_BODY };

struct Job {
    int kind, level;
    char day[11];
    bool archive;
    int *puzzle;
    Variant *shaped;
    Sudoku *worker;
};

const char *prefStr(const char *key);
int prefInt(const char *key);
void prefSet(const char *key, const char *value);
void prefSetInt(const char *key, int value);
void prefDropOldest(const char *prefix, const char *kept, int most);
void prefsOpen();
void prefsFlush();

extern const wchar_t *const DIGITS[];
Str format(const wchar_t *f, ...);
Str widen(const char *s);
void digitString(const int *values, wchar_t *out);
Str clockString(int64_t ms);
const wchar_t *levelName(int level);
Str levelText();
Str dateText(const char *day);
Str monthText(const char *day);
Str hintMessage();

Day todayKey();
void dayParts(const char *day, int *y, int *m, int *d);
Day shiftDay(const char *day, int days);
int dailySeed(const char *day, int level);
void logDay(const char *key, const char *day);
bool daySolved(const char *day);
bool dayClean(const char *day);
void selectDay(const char *day);
int monthLength();
Day dayAt(int number);
int monthSolved();
int dailyStreak();

void recordStart(int level);
void recordSolved(int level, int seconds, const char *day, bool archive, bool clean);
bool reviewDue();
extern bool statsOpen;
int bestSeconds();
void drawStats();
int statsTargetAt(float px, float py);
void closeStats();

void saveGame();
typedef struct HalfKey { char s[24]; } HalfKey;
HalfKey halfKey(int kind, const char *day, int level);
HalfKey menuKey(int level);
bool playingHalf(int level);
bool hasHalf(int level);
void stashHalf();
bool loadHalf(int kind, const char *half, int level);
void restoreState();

uint32_t random32();
extern Game game;
extern Sudoku engine;
extern Variant *variant;
extern int pendingLevel;
extern char dailyDate[11];
extern bool recorded;
extern bool reviewOffered;
extern bool dailyArchive;
void useVariant(Variant *next);
extern bool wasGenerating;
extern bool shared;
void finish(bool changed);
void openExplain();
void share();
void rateTapped();
void startGame(int level);
void generated(Job *job);
void resumeHalf(int level);

extern IDWriteFactory *dwrite;
extern IWICImagingFactory *wic;
extern Canvas screenCanvas;
extern Canvas *canvas;
uint32_t withAlpha(uint32_t argb, float alpha);
uint32_t shadeToward(uint32_t color, uint32_t target, float amount);
float textWidth(const wchar_t *s, float size, int style);
float fit(const wchar_t *s, float size, float maxWidth);
void canvasFree(Canvas *c);
bool canvasOpen(Canvas *c, UINT width, UINT height, float scale);
extern uint32_t textBackdrop;
void drawText(const wchar_t *s, float cx, float cy, float size, uint32_t color, int style);
void fillAll(uint32_t color);
void fillArea(float l, float t, float r, float b, uint32_t color);
void fillRect(float l, float t, float r, float b, uint32_t color, float radius);
void fillCircle(float cx, float cy, float r, uint32_t color);
void strokeLine(float x1, float y1, float x2, float y2, uint32_t color, float width);
void strokeRect(float l, float t, float r, float b, uint32_t color, float width);
void strokeRoundRect(float l, float t, float r, float b, float radius, uint32_t color, float width);
void drawScene(int k, Box r, float h, float radius);
void strokeCircle(float cx, float cy, float r, uint32_t color, float width);
extern GpPath *path;
void pathBegin();
void moveTo(float x, float y);
void lineTo(float x, float y);
void closeFigure();
void pathStrokeWith(uint32_t color, float width, bool round, const float *dashes);
void pathStroke(uint32_t color, float width);
void curveTo(float x1, float y1, float x2, float y2, float x, float y);
void circleTo(float cx, float cy, float r);
bool graphicsOpen();

void drawGlyph(int kind, float cx, float cy, float s, uint32_t color);
void drawIcon(int kind, float cx, float cy, float s, uint32_t color);

extern const wchar_t *const *text;
const wchar_t *langPath();
const char *languageCode();
bool rightToLeft();
void loadTexts();

extern int theme;
extern bool dark, highContrast;
extern int forcedDark;
extern uint32_t cBg, cLine, cThick, cGiven, cEntered, cWrong, cNote, cUnit, cSame, cSelected, cKey, cKeyText, cMuted, cPanel, cDim, cAccent, cCorner, cDiag;
extern uint32_t palette[7];
void applyTitleBar();
void applyTheme();
bool themeOpen(int k);
int activeTheme();
uint32_t themeAccent(int k);
void setTheme(int value);

extern float viewW, viewH;
extern float boardX, boardY, boardSize, cell;
extern float topX, topY, topW, topH;
extern float msgX, msgY, msgW, msgH;
extern float toolX[TOOLS], toolY, toolW, toolH, toolInset;
extern float keyX[9], keyY[9], keyW, keyH;
extern float keyDigit, keyCount, keySlopTop, keySlopBottom, keySlopSide, keyInset;
void layoutWidth(float w, float h);
void syncLayout();

int64_t nowMs();
extern bool showTimer;
extern bool idle;
extern bool timerOn;
void stopTimer();
void run();
void resumeIfAllowed();
void input();
void shown();
void hidden();
void focusChanged(bool isFocused);

bool packageFamily(wchar_t *family, UINT32 size);
extern bool productsAsked, pricesFetched, supporter, tipped;
extern int storeStatus;
void unlockSupporter();
void storePoll();
void storeLoad();
void storeCheckLicense();
void storeBuy(int k);
void storeRestore();
Str supportLabel(int target);
const wchar_t *supportStatus();

bool explainable();
struct ExplainSection;
bool showWhy();
void hideWhy();
bool whyLive();
const ExplainSection *whySection();
void drawWhy();
int whyTargetAt(float x, float y);
void whyAct(int t);
int whyPageNumber();
int whyPages();
int rowAction();
void paintAll();

extern int menuKind;
bool variantOpen(int kind);
extern bool dailyMenu;
extern char dailyDay[11], dailyMonth[11];
extern bool menuOpen, variantsOpen;
extern int menuRows;
extern int menuItems[MENU_MAX][THEMES + 1], menuItemCount[MENU_MAX];
extern int menuCursor;
extern int menuPage;
bool overlay();
bool cancellable();
void layoutMenu();
Box menuRectOf(int target);
int menuFlatCount();
int menuFlatTarget(int index);
int menuStep(int from, int dir);
const wchar_t *gameName();
void drawLabel(const wchar_t *label, int glyph, Box r, float size, uint32_t color, int style);
void drawRing(Box r);
void drawMenu();
int menuTargetAt(float px, float py);
void openMenu();
void closeMenu();
void menuAction(int t);

extern bool colorMode;
extern int downTarget;
extern bool keyboardFocus;
void downAt(float x, float y);
void moveAt(float x, float y);
void upAt(float x, float y);
bool handleKey(WPARAM vk);

extern HWND window;
void invalidate();
void openUrl(const wchar_t *url);

extern const char *selftestMode;
extern float shotW, shotH;
void selftestNext(int delayMs);
void selftestRun();

#endif
