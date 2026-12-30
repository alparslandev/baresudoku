#ifndef APP_H
#define APP_H

#include <adwaita.h>
#include <gtk/gtk.h>
#include <pango/pangocairo.h>
#include <limits.h>
#include <math.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "Sudoku.h"
#include "Game.h"
#include "Variant.h"
#include "Awake.h"
#include "linux_texts.h"

enum { MENU_MAX = 20, TOOLS = 6, TITLE_MAX = 6 };

typedef struct { char s[1024]; } Str;
typedef struct { char s[11]; } Day;
typedef struct { float x, y, w, h; } Box;

static inline Box rectOf(float x, float y, float w, float h) {
    Box r = {x, y, w, h};
    return r;
}

static inline bool contains(Box r, float px, float py) {
    return px >= r.x && px < r.x + r.w && py >= r.y && py < r.y + r.h;
}

enum { G_NONE = -1, G_HEART, G_PLUS, G_PLAY, G_CHART, G_CALENDAR, G_GEAR, G_BACK, G_SHARE, G_CLOSE, G_TROPHY, G_STAR, G_EYE, G_CLOCK, G_RESTORE };

enum { ROW_NONE, ROW_FINISH, ROW_REDO, ROW_TARGET = 303, REDO_KEY = 304 };
enum { WHY_PREV = 310, WHY_NEXT, WHY_CLOSE, WHY_BODY };

typedef struct Job {
    int kind, level;
    char day[11];
    bool archive;
    int *puzzle;
    Variant *shaped;
    Sudoku *worker;
} Job;

const char *prefStr(const char *key);
int prefInt(const char *key);
void prefSet(const char *key, const char *value);
void prefSetInt(const char *key, int value);
void prefDropOldest(const char *prefix, const char *kept, int most);
void prefsOpen(void);
void prefsFlush(void);

extern const char *const DIGITS[];
Str format(const char *f, ...) G_GNUC_PRINTF(1, 2);
void digitString(const int *values, char *out);
Str clockString(int64_t ms);
const char *levelName(int level);
Str levelText(void);
Str dateText(const char *day);
Str monthText(const char *day);
Str hintMessage(void);

Day todayKey(void);
void dayParts(const char *day, int *y, int *m, int *d);
Day shiftDay(const char *day, int days);
int dailySeed(const char *day, int level);
void logDay(const char *key, const char *day);
bool daySolved(const char *day);
bool dayClean(const char *day);
void selectDay(const char *day);
int monthLength(void);
Day dayAt(int number);
int monthSolved(void);
int dailyStreak(void);

void recordStart(int level);
void recordSolved(int level, int seconds, const char *day, bool archive, bool clean);
extern bool statsOpen;
int bestSeconds(void);
void drawStats(void);
int statsTargetAt(float px, float py);
void closeStats(void);

void saveGame(void);
typedef struct HalfKey { char s[24]; } HalfKey;
HalfKey halfKey(int kind, const char *day, int level);
HalfKey menuKey(int level);
bool playingHalf(int level);
bool hasHalf(int level);
void stashHalf(void);
bool loadHalf(int kind, const char *half, int level);
void restoreState(void);

uint32_t random32(void);
extern Game game;
extern Sudoku engine;
extern Variant *variant;
extern int pendingLevel;
extern char dailyDate[11];
extern bool recorded;
extern bool dailyArchive;
void useVariant(Variant *next);
extern bool wasGenerating;
extern bool shared;
void finish(bool changed);
void openExplain(void);
void share(void);
void startGame(int level);
void resumeHalf(int level);

extern cairo_t *cr;
uint32_t withAlpha(uint32_t argb, float alpha);
uint32_t shadeToward(uint32_t color, uint32_t target, float amount);
float textWidth(const char *s, float size, int style);
float fit(const char *s, float size, float maxWidth);
void canvasBegin(cairo_t *target);
void drawText(const char *s, float cx, float cy, float size, uint32_t color, int style);
void fillAll(uint32_t color);
void fillArea(float l, float t, float r, float b, uint32_t color);
void fillRect(float l, float t, float r, float b, uint32_t color, float radius);
void fillCircle(float cx, float cy, float r, uint32_t color);
void strokeLine(float x1, float y1, float x2, float y2, uint32_t color, float width);
void strokeRect(float l, float t, float r, float b, uint32_t color, float width);
void strokeRoundRect(float l, float t, float r, float b, float radius, uint32_t color, float width);
void drawScene(int k, Box r, float h, float radius);
void strokeCircle(float cx, float cy, float r, uint32_t color, float width);
void pathBegin(void);
void moveTo(float x, float y);
void lineTo(float x, float y);
void closeFigure(void);
void pathStrokeWith(uint32_t color, float width, bool round, const float *dashes);
void pathStroke(uint32_t color, float width);
void curveTo(float x1, float y1, float x2, float y2, float x, float y);
void circleTo(float cx, float cy, float r);
void graphicsOpen(void);

void drawGlyph(int kind, float cx, float cy, float s, uint32_t color);
void drawIcon(int kind, float cx, float cy, float s, uint32_t color);

extern const char *const *text;
const char *langPath(void);
const char *languageCode(void);
bool rightToLeft(void);
void loadTexts(void);

extern int theme;
extern bool dark, highContrast;
extern int forcedDark;
extern uint32_t cBg, cLine, cThick, cGiven, cEntered, cWrong, cNote, cUnit, cSame, cSelected, cKey, cKeyText, cMuted, cPanel, cDim, cAccent, cCorner, cDiag;
extern uint32_t palette[7];
void applyTheme(void);
int activeTheme(void);
uint32_t themeAccent(int k);
void setTheme(int value);
void themeChanged(void);
void windowColors(void);

extern float viewW, viewH;
extern float boardX, boardY, boardSize, cell;
extern float topX, topY, topW, topH;
extern float msgX, msgY, msgW, msgH;
extern float toolX[TOOLS], toolY, toolW, toolH, toolInset;
extern float keyX[9], keyY[9], keyW, keyH;
extern float keyDigit, keyCount, keySlopTop, keySlopBottom, keySlopSide, keyInset;
void layoutWidth(float w, float h);
void syncLayout(void);

int64_t nowMs(void);
extern bool showTimer;
extern bool idle;
void stopTimer(void);
void run(void);
void resumeIfAllowed(void);
void input(void);
void shown(void);
void hidden(void);
void focusChanged(bool isFocused);
bool focused(void);
void inhibitIdle(bool on);

bool explainable(void);
struct ExplainSection;
bool showWhy(void);
void hideWhy(void);
bool whyLive(void);
const struct ExplainSection *whySection(void);
void drawWhy(void);
int whyTargetAt(float x, float y);
void whyAct(int t);
int whyPageNumber(void);
int whyPages(void);
int rowAction(void);
void paintAll(void);

extern int menuKind;
bool variantOpen(int kind);
extern bool dailyMenu;
extern char dailyDay[11], dailyMonth[11];
extern bool menuOpen, variantsOpen;
extern int menuRows;
extern int menuItems[MENU_MAX][THEMES + 1], menuItemCount[MENU_MAX];
extern int menuCursor;
extern int menuPage;
bool overlay(void);
bool cancellable(void);
void layoutMenu(void);
Box menuRectOf(int target);
int menuFlatCount(void);
int menuFlatTarget(int index);
int menuStep(int from, int dir);
const char *gameName(void);
void drawLabel(const char *label, int glyph, Box r, float size, uint32_t color, int style);
void drawRing(Box r);
void drawMenu(void);
int menuTargetAt(float px, float py);
void openMenu(void);
void closeMenu(void);
void menuAction(int t);

enum { KEY_NONE, KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_TAB, KEY_BACKTAB, KEY_ERASE, KEY_UNDO, KEY_REDO, KEY_NOTES, KEY_FILL, KEY_HINT, KEY_COLOR, KEY_ESCAPE, KEY_SELECT, KEY_DIGIT };
extern bool colorMode;
extern int downTarget;
extern bool keyboardFocus;
void downAt(float x, float y);
void moveAt(float x, float y);
void upAt(float x, float y);
bool handleKey(int key, int digit);

void invalidate(void);
#define SPONSOR_URL "https://github.com/sponsors/alparslandev"
void openUrl(const char *url);
void copyText(const char *s);
void closeWindow(void);
void runLater(int delayMs, GSourceFunc fn, void *data);

extern const char *selftestMode;
extern float shotW, shotH, shotScale;
void selftestNext(int delayMs);
void selftestStart(void);

#endif
