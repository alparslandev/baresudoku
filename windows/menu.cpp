#include "app.h"

static const char ARCHIVE_FIRST[] = "2025-01-01";
static const wchar_t *const GAME_URLS[] = {L"https://links.devdiscipline.com/kediyapmadi", L"https://links.devdiscipline.com/baresolitaire", L"https://links.devdiscipline.com/nowormeow"};
static const uint32_t SCENE_LIGHT[] = {0xFFFDE7CF, 0xFFD3EBDC, 0xFFE2F1D5};
static const uint32_t SCENE_LIGHT_EDGE[] = {0xFFF3D3B0, 0xFFA9D3B9, 0xFFCDE3BB};
static const uint32_t SCENE_DARK[] = {0xFF3A2815, 0xFF0F3324, 0xFF1F3018};
static const uint32_t SCENE_DARK_EDGE[] = {0xFF573E24, 0xFF1F5640, 0xFF33492A};
static const float GAME_ROW_SCALE = 2.3f;
enum { WEEK = 7 };
int menuKind = -1;

bool variantOpen(int kind) {
    return kind >= 0 && kind < VARIANT_KINDS && (supporter || variant_free_kind(kind));
}

static bool gameTarget(int target) {
    return target >= MENU_CAT && target <= MENU_MEOW;
}

static int variantOfTarget(int target) {
    for (int k = 0; k < VARIANT_KINDS; k++) if (VARIANT_ORDER_IDS[k] == target) return VARIANT_ORDER[k];
    return -1;
}

static const wchar_t *variantName(int kind) {
    return text[kind == VARIANT_KIND_TINY ? S_VARIANT_TINY : S_VARIANT_NAME + kind];
}
bool dailyMenu;
char dailyDay[11], dailyMonth[11];
bool menuOpen, variantsOpen;
static float menuX, menuW, menuTop, menuRowH, menuTitleH;
int menuRows;
int menuItems[MENU_MAX][THEMES + 1], menuItemCount[MENU_MAX];
static float menuScale[MENU_MAX];
int menuCursor;
int menuPage;

bool overlay() {
    return menuOpen || (game.active && game.solved);
}

bool cancellable() {
    return game.active && !game.solved;
}

static const float TEXT_ROW_SCALE = 0.62f;

static void addMenuRow(int *n, int a, int b) {
    menuItems[*n][0] = a;
    menuItemCount[*n] = 1;
    menuScale[*n] = a == MENU_PERKS || a == MENU_STATUS ? TEXT_ROW_SCALE : gameTarget(a) ? GAME_ROW_SCALE : a == MENU_SETTINGS ? 0 : 1;
    if (b >= 0) {
        menuItems[*n][1] = b;
        menuItemCount[*n] = 2;
    }
    (*n)++;
}

static int themeCount() {
    return supporter ? THEMES : 2;
}

static int themeAt(int slot) {
    return supporter || slot == 0 ? slot : PAPER;
}

static void addMonth(int *n) {
    addMenuRow(n, 415, MENU_MONTH);
    menuItems[*n - 1][2] = 416;
    menuItemCount[*n - 1] = 3;
    for (int first = 1, last = monthLength(); first <= last; first += WEEK) {
        int count = last - first + 1 < WEEK ? last - first + 1 : WEEK;
        addMenuRow(n, MENU_DAY + first, -1);
        for (int k = 1; k < count; k++) menuItems[*n - 1][k] = MENU_DAY + first + k;
        menuItemCount[*n - 1] = count;
    }
}

static bool monthTurns(int way) {
    if (way < 0) return strcmp(dailyMonth, ARCHIVE_FIRST) > 0;
    return strncmp(shiftDay(dailyMonth, 31).s, todayKey().s, 7) <= 0;
}

static const wchar_t *dayMark(const char *day) {
    return dayClean(day) ? L" ★" : daySolved(day) ? L" ✓" : L"";
}

static void buildMenu() {
    int n = 0;
    if (variantsOpen) {
        for (int k = 0; k < VARIANT_KINDS; k++) if (variantOpen(VARIANT_ORDER[k])) addMenuRow(&n, VARIANT_ORDER_IDS[k], -1);
        addMenuRow(&n, 453, -1);
        menuRows = n;
        return;
    }
    bool solved = game.active && game.solved;
    bool variants = menuKind >= 0;
    if (menuPage == PAGE_LEVELS) {
        int levels = variants ? VARIANT_LEVELS : SUDOKU_LEVELS;
        bool locked = dailyMenu && !supporter && strcmp(dailyDay, todayKey().s) != 0;
        if (dailyMenu) addMonth(&n);
        if (!locked) for (int level = 0; level < levels; level++) addMenuRow(&n, 400 + level, !variants && !dailyMenu && hasHalf(level) ? 470 + level : -1);
        if (!dailyMenu) addMenuRow(&n, variants ? MENU_CLASSIC : 417, variants ? 417 : -1);
        if (cancellable() && !locked) addMenuRow(&n, 406, -1);
        if (locked) {
            addMenuRow(&n, MENU_PERKS, -1);
            addMenuRow(&n, MENU_BUY, -1);
            if (supportStatus()) addMenuRow(&n, MENU_STATUS, -1);
        }
        addMenuRow(&n, MENU_BACK, -1);
        menuRows = n;
        return;
    }
    if (menuPage == PAGE_SETTINGS) {
        addMenuRow(&n, 405, 408);
        addMenuRow(&n, 419, -1);
        menuItems[n][0] = 441;
        for (int slot = 0; slot < themeCount(); slot++) menuItems[n][slot + 1] = 460 + themeAt(slot);
        menuScale[n] = 1;
        menuItemCount[n++] = themeCount() + 1;
        addMenuRow(&n, MENU_RESTORE, -1);
        addMenuRow(&n, MENU_BACK, -1);
        menuRows = n;
        return;
    }
    if (!supporter) {
        addMenuRow(&n, MENU_PERKS, -1);
        addMenuRow(&n, MENU_BUY, -1);
    }
    addMenuRow(&n, MENU_TIP, MENU_TIP + 1);
    menuItems[n - 1][2] = MENU_TIP + 2;
    menuItemCount[n - 1] = 3;
    if (supportStatus()) addMenuRow(&n, MENU_STATUS, -1);
    if (solved) {
        addMenuRow(&n, 412, -1);
        if (reviewOffered) addMenuRow(&n, 413, -1);
        addMenuRow(&n, MENU_NEW, -1);
        addMenuRow(&n, 411, -1);
        menuRows = n;
        return;
    }
    addMenuRow(&n, MENU_SETTINGS, -1);
    addMenuRow(&n, MENU_NEW, -1);
    addMenuRow(&n, 411, -1);
    addMenuRow(&n, 409, -1);
    if (cancellable()) addMenuRow(&n, 407, -1);
    addMenuRow(&n, MENU_MORE, -1);
    addMenuRow(&n, MENU_CAT, MENU_CARDS);
    menuItems[n - 1][2] = MENU_MEOW;
    menuItemCount[n - 1] = 3;
    menuRows = n;
}

static int titleTexts(Str *lines);

static int titleLines() {
    Str lines[TITLE_MAX];
    return titleTexts(lines);
}

void layoutMenu() {
    float base = fminf(viewW, viewH);
    menuW = base * 0.82f;
    buildMenu();
    float span = 0;
    for (int row = 0; row < menuRows; row++) span += menuScale[row];
    float titleRows = 0.4f + titleLines() * 0.6f;
    menuRowH = fminf(base * 0.095f, viewH * 0.94f / (titleRows + span + 0.4f));
    menuTitleH = menuRowH * titleRows;
    float total = menuTitleH + span * menuRowH + menuRowH * 0.4f;
    menuX = (viewW - menuW) / 2;
    menuTop = (viewH - total) / 2;
}

static float menuRowY(int row) {
    float y = menuTop + menuTitleH;
    for (int k = 0; k < row; k++) y += menuScale[k] * menuRowH;
    return y;
}

static bool menuText(int target) {
    return target == 441 || target == MENU_MONTH || target == MENU_PERKS || target == MENU_STATUS || target == MENU_MORE;
}

static Box menuRowRect(int row) {
    float side = menuRowH * 0.4f;
    return rectOf(menuX + side, menuRowY(row), menuW - 2 * side, menuRowH * menuScale[row]);
}

static float themeUnit(Box row) {
    return fminf(row.h, (row.w - row.h * 0.1f) / (themeCount() + 2.2f));
}

static Box themeRect(int item, Box row) {
    float h = row.h, right = row.x + row.w - h * 0.1f, unit = themeUnit(row);
    int n = themeCount();
    if (item == 0) return rectOf(row.x, row.y, right - n * unit - row.x, h);
    return rectOf(right - (n - item + 1) * unit, row.y, unit, h);
}

static Box menuItemRect(int row, int item) {
    int n = menuItemCount[row];
    float side = menuRowH * 0.4f, gap = menuRowH * (gameTarget(menuItems[row][0]) ? 0.24f : 0.12f);
    if (menuItems[row][0] == MENU_SETTINGS) return rectOf(menuX, menuTop, menuRowH * 1.5f, menuTitleH);
    if (menuItems[row][0] == 441) return themeRect(item, menuRowRect(row));
    if (menuItems[row][0] == 415) {
        float arrow = menuRowH * 1.4f, wide = menuW - 2 * side, x = menuX + side, y = menuRowY(row);
        return item == 0 ? rectOf(x, y, arrow, menuRowH) : item == 1 ? rectOf(x + arrow, y, wide - 2 * arrow, menuRowH) : rectOf(x + wide - arrow, y, arrow, menuRowH);
    }
    if (menuItems[row][0] > MENU_DAY) n = WEEK;
    float w = (menuW - 2 * side - gap * (n - 1)) / n;
    return rectOf(menuX + side + item * (w + gap), menuRowY(row), w, menuRowH * menuScale[row]);
}

static void drawThemeRow(Box row) {
    float h = row.h, inset = h * 0.08f;
    fillRect(row.x, row.y + inset, row.x + row.w, row.y + row.h - inset, cKey, h * 0.25f);
    Box label = themeRect(0, row);
    Str name = format(L"%ls:", text[S_THEME]);
    drawText(name.s, label.x + label.w / 2, label.y + label.h / 2, fit(name.s, h * 0.4f, label.w * 0.9f), cKeyText, 0);
    float unit = themeUnit(row), dot = unit * 0.28f;
    for (int slot = 0; slot < themeCount(); slot++) {
        int k = themeAt(slot);
        Box r = themeRect(slot + 1, row);
        float x = r.x + r.w / 2, y = r.y + r.h / 2;
        if (k == activeTheme()) {
            float ring = dot + unit * 0.1f;
            fillCircle(x, y, ring, cKeyText);
            fillCircle(x, y, ring - unit * 0.045f, cKey);
        }
        fillCircle(x, y, dot, themeAccent(k));
        if (k >= PAPER) fillCircle(x, y, dot * 0.72f, FULL_BG[k - PAPER]);
    }
}

Box menuRectOf(int target) {
    for (int row = 0; row < menuRows; row++) {
        for (int item = 0; item < menuItemCount[row]; item++) if (menuItems[row][item] == target) return menuItemRect(row, item);
    }
    return rectOf(0, 0, 0, 0);
}

int menuFlatCount() {
    int n = 0;
    for (int row = 0; row < menuRows; row++) for (int item = 0; item < menuItemCount[row]; item++) if (!menuText(menuItems[row][item])) n++;
    return n;
}

int menuFlatTarget(int index) {
    for (int row = 0; row < menuRows; row++) {
        for (int item = 0; item < menuItemCount[row]; item++) {
            if (menuText(menuItems[row][item])) continue;
            if (index-- == 0) return menuItems[row][item];
        }
    }
    return -1;
}

int menuStep(int from, int dir) {
    int next = from + (dir == 0 || dir == 2 ? -1 : 1), count = menuFlatCount();
    if (dir > 1 || !dailyMenu || menuPage != PAGE_LEVELS || variantsOpen || from < 0 || from >= count) return next;
    Box here = menuRectOf(menuFlatTarget(from));
    float nearest = 1e9f;
    next = from;
    for (int k = 0; k < count; k++) {
        Box there = menuRectOf(menuFlatTarget(k));
        float down = dir == 1 ? there.y - here.y : here.y - there.y;
        if (down < 1) continue;
        float apart = down * 1000 + fabsf(there.x + there.w / 2 - here.x - here.w / 2);
        if (apart < nearest) {
            nearest = apart;
            next = k;
        }
    }
    return next;
}

const wchar_t *gameName() {
    return variant ? variantName(variant->shape.kind) : L"";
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
            lines[count++] = format(L"%ls%ls", date.s, dayMark(dailyDay));
        } else {
            lines[count++] = format(L"%ls", menuKind >= 0 ? variantName(menuKind) : text[S_NEW]);
        }
        return count;
    }
    bool solved = game.active && game.solved;
    Str mistakes = format(L"%ls: %d/%d", text[S_MISTAKES], game.mistakes, GAME_MISTAKES);
    lines[count++] = game.active && game_lost(&game) ? mistakes : format(L"%ls", solved ? text[S_SOLVED] : text[S_TITLE]);
    if (solved) {
        Str level = levelText(), clock = clockString(game_time(&game, 0));
        lines[count++] = variant ? format(L"%ls · %ls  %ls", gameName(), level.s, clock.s) : format(L"%ls  %ls", level.s, clock.s);
        if (dailyDate[0]) lines[count++] = format(L"%ls%ls", dateText(dailyDate).s, dayMark(dailyDate));
    }
    int best = bestSeconds();
    if (best > 0) lines[count++] = format(L"%ls: %ls", text[S_BEST], clockString((int64_t)best * 1000).s);
    if (solved) lines[count++] = game.limited ? mistakes : format(L"%ls: %d", text[S_MISTAKES], game.slips);
    return count;
}

static bool menuEnabled(int target) {
    if (target == 415) return monthTurns(-1);
    if (target == 416) return monthTurns(1);
    if (target > MENU_DAY) return strcmp(dayAt(target - MENU_DAY).s, todayKey().s) <= 0;
    return true;
}

static const wchar_t *glyphless(const wchar_t *label, int glyph) {
    const wchar_t *mark = glyph == G_HEART ? L"\u2665 " : glyph == G_STAR ? L"\u2605 " : NULL;
    return mark && wcsncmp(label, mark, 2) == 0 ? label + 2 : label;
}

void drawLabel(const wchar_t *label, int glyph, Box r, float size, uint32_t color, int style) {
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
    if (target == MENU_BUY) return G_HEART;
    if (target == MENU_RESTORE) return G_RESTORE;
    if (target == 413) return G_STAR;
    if (target == 412) return G_SHARE;
    if (target == MENU_NEW) return G_PLUS;
    if (target == 411) return G_CHART;
    if (target == 409) return G_CALENDAR;
    if (target == MENU_SETTINGS) return G_GEAR;
    if (target == MENU_CLASSIC) return G_PLAY;
    if (target == MENU_BACK || target == 407) return G_BACK;
    if (target == 406) return G_RESTORE;
    if (target == 405) return G_EYE;
    if (target == 408) return G_CLOCK;
    if (target == 419) return G_HEART;
    return G_NONE;
}

static Str menuLabel(int target) {
    if (target == MENU_BUY || target == MENU_RESTORE || (target >= MENU_TIP && target < MENU_TIP + TIPS)) return supportLabel(target);
    if (target == MENU_PERKS) return format(L"%ls", text[S_SUPPORT_PERKS]);
    if (target == MENU_STATUS) {
        const wchar_t *status = supportStatus();
        return format(L"%ls", status ? status : L"");
    }
    if (target < 405) return format(L"%ls", levelName(target - 400));
    if (target >= 470 && target < 470 + SUDOKU_LEVELS) return format(L"%ls", text[S_RESUME]);
    if (target == 405) return format(L"%ls: %ls", text[S_ERRORS], text[game.showErrors ? S_ON : S_OFF]);
    if (target == 408) return format(L"%ls: %ls", text[S_TIMER], text[showTimer ? S_ON : S_OFF]);
    if (target == 419) return game.limited ? format(L"%ls: %d", text[S_LIMIT], GAME_MISTAKES) : format(L"%ls: %ls", text[S_LIMIT], text[S_OFF]);
    if (target == 409) return format(L"%ls", text[S_DAILY]);
    if (target == MENU_CLASSIC) return format(L"%ls", text[S_PLAY]);
    if (target == MENU_NEW) return format(L"%ls", text[S_NEW]);
    if (target == MENU_SETTINGS) return format(L"%ls", text[S_SETTINGS]);
    if (target == MENU_CAT) return format(L"%ls", strcmp(languageCode(), "tr") == 0 ? L"Kedi Yapmad\u0131" : L"Cat Didn\u2019t Do It");
    if (target == MENU_CARDS) return format(L"Bare Solitaire");
    if (target == MENU_MEOW) return format(L"Now or Meow");
    if (target == MENU_MORE) return format(L"%ls", text[S_MORE]);
    if (target == MENU_BACK) return format(L"%ls", text[S_CANCEL]);
    if (target == 417) return format(L"%ls", text[S_VARIANTS]);
    if (variantOfTarget(target) >= 0) return format(L"%ls", variantName(variantOfTarget(target)));
    if (target == 411) return format(L"%ls", text[S_STATS]);
    if (target == 412) return format(shared ? L"%ls ✓" : L"%ls", text[S_SHARE]);
    if (target == 413) return format(L"%ls", text[S_RATE]);
    if (target == 441) return format(L"%ls", text[S_THEME]);
    if (target >= 460 && target < 460 + THEMES) return format(L"%ls", text[S_THEME_NAME + target - 460]);
    if (target == 415 || target == 416) return format(L"%ls", target == 415 ? L"\u2039" : L"\u203a");
    if (target == MENU_MONTH) return format(L"%ls · %d/%d", monthText(dailyMonth).s, monthSolved(), monthLength());
    if (target > MENU_DAY) return format(L"%d", target - MENU_DAY);
    return format(L"%ls", text[target == 406 ? S_RESTART : S_CANCEL]);
}

void drawRing(Box r) {
    float w = fmaxf(2, menuRowH * 0.06f);
    strokeRoundRect(r.x + w * 0.6f, r.y + w * 0.6f, r.x + r.w - w * 0.6f, r.y + r.h - w * 0.6f, w * 1.5f, cAccent, w);
}

static void drawDay(int target, Box r, float inset) {
    Day day = dayAt(target - MENU_DAY);
    bool on = menuEnabled(target), chosen = strcmp(day.s, dailyDay) == 0, today = strcmp(day.s, todayKey().s) == 0;
    const wchar_t *mark = dayMark(day.s);
    float cx = r.x + r.w / 2, cy = r.y + r.h / 2, round = menuRowH * 0.2f;
    if (on) fillRect(r.x, r.y + inset, r.x + r.w, r.y + r.h - inset, chosen ? cAccent : cKey, round);
    if (today && !chosen) strokeRoundRect(r.x, r.y + inset, r.x + r.w, r.y + r.h - inset, round, cAccent, fmaxf(1, menuRowH * 0.04f));
    drawText(menuLabel(target).s, cx, cy - (mark[0] ? menuRowH * 0.13f : 0), menuRowH * 0.36f, chosen ? cBg : on ? cKeyText : cMuted, today ? 1 : 0);
    if (mark[0]) drawText(mark + 1, cx, cy + menuRowH * 0.22f, menuRowH * 0.27f, chosen ? cBg : cAccent, 1);
}

static void drawGame(int target, Box r) {
    int k = target - MENU_CAT;
    float radius = menuRowH * 0.3f, nameH = menuRowH * 0.68f;
    fillRect(r.x, r.y, r.x + r.w, r.y + r.h, (dark ? SCENE_DARK : SCENE_LIGHT)[k], radius);
    drawScene(k, r, r.h - nameH, radius);
    strokeRoundRect(r.x, r.y, r.x + r.w, r.y + r.h, radius, (dark ? SCENE_DARK_EDGE : SCENE_LIGHT_EDGE)[k], menuRowH * 0.03f);
    Str name = menuLabel(target);
    drawText(name.s, r.x + r.w / 2, r.y + r.h - nameH / 2, fit(name.s, menuRowH * 0.34f, r.w * 0.84f), dark ? 0xFFF1F3F5 : 0xFF191C20, 1);
}

void drawMenu() {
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
            int target = menuItems[row][item];
            Box r = menuItemRect(row, item);
            Str label = menuLabel(target);
            if (target > MENU_DAY) {
                drawDay(target, r, inset);
                continue;
            }
            if (target == MENU_SETTINGS) {
                drawGlyph(G_GEAR, menuX + menuRowH * 0.7f, menuTop + menuRowH * 0.7f, menuRowH * 0.34f, cKeyText);
                continue;
            }
            if (gameTarget(target)) {
                drawGame(target, r);
                continue;
            }
            if (target == MENU_MORE) {
                drawText(label.s, cx, r.y + r.h / 2, fit(label.s, menuRowH * 0.4f, r.w), cKeyText, 0);
                continue;
            }
            if (target == MENU_MONTH) {
                drawText(label.s, cx, r.y + r.h / 2, fit(label.s, menuRowH * 0.4f, r.w), cKeyText, 1);
                continue;
            }
            if (target == MENU_PERKS) {
                drawText(label.s, cx, r.y + r.h / 2, fit(label.s, menuRowH * 0.36f, menuW * 0.9f), cKeyText, 0);
                continue;
            }
            if (target == MENU_STATUS) {
                drawText(label.s, cx, r.y + r.h / 2, fit(label.s, r.h * 0.5f, menuW * 0.9f), storeStatus == S_THANKS ? cAccent : cMuted, 0);
                continue;
            }
            bool buy = target == MENU_BUY;
            fillRect(r.x, r.y + inset, r.x + r.w, r.y + r.h - inset, buy ? cAccent : cKey, menuRowH * 0.25f);
            drawLabel(label.s, menuGlyph(target), r, menuRowH * 0.4f, buy ? cBg : menuEnabled(target) ? cKeyText : cMuted, buy ? 1 : 0);
        }
    }
    if (keyboardFocus) {
        if (menuCursor > menuFlatCount() - 1) menuCursor = menuFlatCount() - 1;
        if (menuCursor < 0) menuCursor = 0;
        Box r = menuRectOf(menuFlatTarget(menuCursor));
        drawRing(rectOf(r.x, r.y + inset, r.w, r.h - 2 * inset));
    }
}

int menuTargetAt(float px, float py) {
    layoutMenu();
    float bottom = menuRowY(menuRows) + menuRowH * 0.4f;
    if (px < menuX || px > menuX + menuW || py < menuTop || py > bottom) return 499;
    for (int row = 0; row < menuRows; row++) {
        for (int item = 0; item < menuItemCount[row]; item++) if (contains(menuItemRect(row, item), px, py)) return menuItems[row][item];
    }
    return -1;
}

void openMenu() {
    menuOpen = true;
    menuPage = PAGE_MAIN;
    variantsOpen = false;
    menuCursor = 0;
    shared = false;
    storeStatus = 0;
    storeLoad();
    game_pause(&game, nowMs());
    stopTimer();
    invalidate();
}

void closeMenu() {
    menuOpen = false;
    storeStatus = 0;
    menuPage = PAGE_MAIN;
    statsOpen = false;
    variantsOpen = false;
    shared = false;
    idle = false;
    awake_input(nowMs());
    resumeIfAllowed();
}

static void showPage(int page) {
    menuPage = page;
    menuCursor = 0;
    invalidate();
}

void menuAction(int t) {
    if (variantsOpen) {
        int kind = variantOfTarget(t);
        if (variantOpen(kind)) {
            menuKind = kind;
            dailyMenu = false;
        }
        if (kind >= 0 || t == 453 || t == 499) {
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
            selectDay(todayKey().s);
        }
        showPage(PAGE_LEVELS);
        if (dailyMenu) menuCursor = atoi(dailyDay + 8) + 1;
    } else if (t == MENU_SETTINGS) {
        showPage(PAGE_SETTINGS);
    } else if (gameTarget(t)) {
        openUrl(GAME_URLS[t - MENU_CAT]);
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
    } else if (t == 417 && !dailyMenu) {
        variantsOpen = true;
        menuCursor = 0;
        invalidate();
    } else if (t >= 460 && t < 460 + THEMES && themeOpen(t - 460)) {
        setTheme(t - 460);
    } else if (t == 411) {
        statsOpen = true;
        invalidate();
    } else if (t == 412 && game.active && game.solved) {
        share();
    } else if (t == 413 && game.active && game.solved) {
        rateTapped();
    } else if (t == MENU_BUY && !supporter) {
        storeBuy(SUPPORTER_OFFER);
        invalidate();
    } else if (t >= MENU_TIP && t < MENU_TIP + TIPS) {
        storeBuy(t - MENU_TIP + 1);
        invalidate();
    } else if (t == MENU_RESTORE) {
        storeRestore();
        invalidate();
    } else if ((t == 415 || t == 416) && dailyMenu && menuEnabled(t)) {
        memcpy(dailyMonth, shiftDay(dailyMonth, t == 415 ? -1 : 31).s, 8);
        invalidate();
    } else if (t > MENU_DAY && dailyMenu && menuEnabled(t)) {
        memcpy(dailyDay, dayAt(t - MENU_DAY).s, 11);
        invalidate();
    } else if (t == 406 && cancellable()) {
        game_restart(&game);
        saveGame();
        closeMenu();
    } else if ((t == 407 || t == 499) && cancellable()) {
        closeMenu();
    }
}
