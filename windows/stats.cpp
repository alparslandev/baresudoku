#include "app.h"

static const int REVIEW_EVERY = 2;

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

void recordStart(int level) {
    int a[SUDOKU_LEVELS * 4];
    loadStats(a);
    a[level * 4]++;
    storeStats(a);
}

static int priorLevel = -1, priorBest;

void recordSolved(int level, int seconds, const char *day, bool archive, bool clean) {
    int a[SUDOKU_LEVELS * 4];
    loadStats(a);
    a[level * 4 + 1]++;
    a[level * 4 + 2] += seconds;
    priorLevel = level;
    priorBest = a[level * 4 + 3];
    if (a[level * 4 + 3] == 0 || seconds < a[level * 4 + 3]) a[level * 4 + 3] = seconds;
    storeStats(a);
    if (day[0]) logDay(archive ? "dx" : "dl", day);
    if (day[0] && clean) logDay("ds", day);
}

bool reviewDue() {
    int a[SUDOKU_LEVELS * 4];
    loadStats(a);
    int total = 0;
    for (int level = 0; level < SUDOKU_LEVELS; level++) total += a[level * 4 + 1];
    int asked = prefInt("rv");
    if (asked == INT_MAX || total < REVIEW_EVERY || total - asked < REVIEW_EVERY) return false;
    prefSetInt("rv", total);
    return true;
}

bool statsOpen;
static float statsX, statsW, statsTop, statsRowH;
static int statsLines;

int bestSeconds() {
    if (!game.active || !game.solved || variant) return 0;
    int a[SUDOKU_LEVELS * 4];
    loadStats(a);
    return game.level == priorLevel ? priorBest : a[game.level * 4 + 3];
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

void drawStats() {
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
    drawLabel(text[S_CANCEL], G_BACK, close, statsRowH * 0.4f, cKeyText, 0);
    if (keyboardFocus) drawRing(rectOf(close.x, close.y + statsRowH * 0.08f, close.w, close.h - statsRowH * 0.16f));
}

int statsTargetAt(float px, float py) {
    layoutStats();
    Box close = statsCloseRect();
    if (contains(close, px, py)) return 431;
    if (px < statsX || px > statsX + statsW || py < statsTop || py > close.y + close.h + statsRowH * 0.4f) return 431;
    return 430;
}

void closeStats() {
    statsOpen = false;
    invalidate();
}
