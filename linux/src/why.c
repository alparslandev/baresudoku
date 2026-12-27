#include "app.h"
#include "Explain.h"
#include "ExplainTexts.h"

static Explainer whyText;
static bool whyLoaded, whyOpen;
static int whyPage, whyPageCount, whyPageRoom;
static int *pageSection, *pageFirst, *pageEnd;
static int *rowStart, rowCount, rowRoom;
static char *pool;
static size_t poolUsed, poolRoom;
static float builtW = -1, builtH = -1;
static Box panel, prevBox, nextBox, closeBox, bodyBox;
static float headerH, bodySize, rowH;

static bool loadWhy(void) {
    if (whyLoaded) return whyText.block != NULL;
    whyLoaded = true;
    char *raw = malloc(EXPLAIN_RAW);
    if (!raw) return false;
    GConverter *z = G_CONVERTER(g_zlib_decompressor_new(G_ZLIB_COMPRESSOR_FORMAT_RAW));
    gsize read = 0, written = 0;
    GConverterResult result = g_converter_convert(z, EXPLAIN_PACK, sizeof(EXPLAIN_PACK), raw, EXPLAIN_RAW, G_CONVERTER_INPUT_AT_END, &read, &written, NULL);
    g_object_unref(z);
    bool ok = result == G_CONVERTER_FINISHED && written == EXPLAIN_RAW && explain_language(&whyText, raw, EXPLAIN_RAW, languageCode()) != 0;
    free(raw);
    return ok;
}

bool showWhy(void) {
    if (variant || !loadWhy()) return false;
    int n = explain_hint(&whyText, game.value, game.given);
    if (n == 0) return false;
    const ExplainSection *last = &whyText.sections[n - 1];
    if (last->cell != game.hintCell || last->digit != game.hintDigit) return false;
    whyOpen = true;
    whyPage = 0;
    whyPageCount = 0;
    builtW = builtH = -1;
    return true;
}

void hideWhy(void) {
    whyOpen = false;
    whyPageCount = 0;
}

bool whyLive(void) {
    if (whyOpen && !(game.active && game_hint_active(&game) && game.hintKind == HINT_PLACE && !variant)) hideWhy();
    return whyOpen;
}

static void measureWhy(void) {
    int n = game.n;
    float top = fminf(toolY, msgY);
    float bottom = keyY[n - 1] + keyH;
    float left = fminf(toolX[0], keyX[0]);
    float right = fmaxf(toolX[TOOLS - 1] + toolW, keyX[n - 1] + keyW);
    if (viewW > viewH) {
        left = msgX;
        right = msgX + msgW;
    }
    panel = rectOf(left + toolInset, top + toolInset, right - left - 2 * toolInset, bottom - top - 2 * toolInset);
    float unit = fminf(msgH, panel.h / 6);
    headerH = unit;
    float button = unit * 1.05f, pad = unit * 0.3f;
    bodySize = fmaxf(unit * 0.32f, 11 * cell / 40);
    rowH = bodySize * 1.32f;
    float by = panel.y + panel.h - pad * 0.6f - button;
    float bw = fminf(panel.w / 3.4f, button * 2.2f);
    prevBox = rectOf(panel.x + pad, by, bw, button);
    nextBox = rectOf(panel.x + panel.w - pad - bw, by, bw, button);
    closeBox = rectOf(panel.x + panel.w / 2 - bw / 2, by, bw, button);
    if (rightToLeft()) {
        Box swap = prevBox;
        prevBox = nextBox;
        nextBox = swap;
    }
    bodyBox = rectOf(panel.x + pad, panel.y + headerH, panel.w - 2 * pad, by - pad * 0.6f - panel.y - headerH);
}

static char *rowText(int r) {
    return rowStart[r] < 0 ? NULL : pool + rowStart[r];
}

static void addRow(const char *s, size_t len) {
    if (rowCount == rowRoom) {
        rowRoom = rowRoom ? rowRoom * 2 : 64;
        rowStart = realloc(rowStart, sizeof(int) * rowRoom);
    }
    if (!s) {
        rowStart[rowCount++] = -1;
        return;
    }
    if (poolUsed + len + 1 > poolRoom) {
        while (poolUsed + len + 1 > poolRoom) poolRoom = poolRoom ? poolRoom * 2 : 16384;
        pool = realloc(pool, poolRoom);
    }
    memcpy(pool + poolUsed, s, len);
    pool[poolUsed + len] = 0;
    rowStart[rowCount++] = (int)poolUsed;
    poolUsed += len + 1;
}

static void addPage(int section) {
    if (whyPageCount == whyPageRoom) {
        whyPageRoom = whyPageRoom ? whyPageRoom * 2 : 32;
        pageSection = realloc(pageSection, sizeof(int) * whyPageRoom);
        pageFirst = realloc(pageFirst, sizeof(int) * whyPageRoom);
        pageEnd = realloc(pageEnd, sizeof(int) * whyPageRoom);
    }
    pageSection[whyPageCount] = section;
    pageFirst[whyPageCount] = rowCount;
    pageEnd[whyPageCount] = rowCount;
    whyPageCount++;
}

static int pageRows(void) {
    return rowCount - pageFirst[whyPageCount - 1];
}

static void pushRow(const char *s, size_t len) {
    addRow(s, len);
    pageEnd[whyPageCount - 1] = rowCount;
}

static int wrapWhy(const char *line, float width, char (*out)[1024], int room) {
    int count = 0;
    char row[1024] = "";
    const char *p = line;
    while (*p && count < room - 1) {
        const char *space = strchr(p, ' ');
        int wordLen = space ? (int)(space - p) : (int)strlen(p);
        char joined[1024];
        if (row[0]) snprintf(joined, sizeof joined, "%s %.*s", row, wordLen, p);
        else snprintf(joined, sizeof joined, "%.*s", wordLen, p);
        const char *word = p;
        p += wordLen;
        if (*p == ' ') p++;
        if (textWidth(joined, bodySize, 0) <= width) {
            snprintf(row, sizeof row, "%s", joined);
            continue;
        }
        if (row[0]) {
            snprintf(out[count++], 1024, "%s", row);
            row[0] = 0;
        }
        char piece[1024] = "";
        int used = 0;
        for (int i = 0; i < wordLen && count < room - 1;) {
            int step = (int)(g_utf8_next_char(word + i) - (word + i));
            char next[1024];
            snprintf(next, sizeof next, "%s%.*s", piece, step, word + i);
            if (used && textWidth(next, bodySize, 0) > width) {
                snprintf(out[count++], 1024, "%s", piece);
                snprintf(piece, sizeof piece, "%.*s", step, word + i);
                used = step;
            } else {
                snprintf(piece, sizeof piece, "%s", next);
                used += step;
            }
            i += step;
        }
        snprintf(row, sizeof row, "%s", piece);
    }
    snprintf(out[count++], 1024, "%s", row);
    return count;
}

static void arrangeWhy(void) {
    measureWhy();
    if (whyPageCount && builtW == bodyBox.w && builtH == bodyBox.h) return;
    int at = whyPage < whyPageCount ? whyPage : whyPageCount - 1;
    int keep = whyPageCount ? pageSection[at] : -1, within = 0;
    for (int i = at - 1; keep >= 0 && i >= 0 && pageSection[i] == keep; i--) within++;
    builtW = bodyBox.w;
    builtH = bodyBox.h;
    whyPageCount = 0;
    rowCount = 0;
    poolUsed = 0;
    int rows = (int)(bodyBox.h / rowH);
    if (rows < 1) rows = 1;
    static char wrapped[64][1024];
    for (int i = 0; i < whyText.sectionCount; i++) {
        const ExplainSection *s = &whyText.sections[i];
        addPage(i);
        bool gap = false;
        for (int k = 0; k < s->count; k++) {
            const char *line = whyText.lines[s->first + k];
            if (!line || !line[0]) {
                gap = pageRows() > 0;
                continue;
            }
            int count = wrapWhy(line, bodyBox.w, wrapped, 64);
            if (pageRows() && pageRows() + count + (gap ? 1 : 0) > rows) {
                addPage(i);
                gap = false;
            }
            for (int w = 0; w < count; w++) {
                if (gap && w == 0) pushRow(NULL, 0);
                if (pageRows() >= rows && w > 0) addPage(i);
                pushRow(wrapped[w], strlen(wrapped[w]));
            }
            gap = false;
        }
    }
    whyPage = 0;
    for (int i = 0; keep >= 0 && i < whyPageCount; i++) {
        if (pageSection[i] == keep) {
            whyPage = i;
            while (within-- > 0 && whyPage + 1 < whyPageCount && pageSection[whyPage + 1] == keep) whyPage++;
            break;
        }
    }
}

const ExplainSection *whySection(void) {
    if (!whyLive() || whyText.sectionCount == 0) return NULL;
    arrangeWhy();
    return &whyText.sections[whyPageCount ? pageSection[whyPage] : 0];
}

static void turnWhy(int step) {
    arrangeWhy();
    int to = whyPage + step;
    if (to >= 0 && to < whyPageCount) whyPage = to;
}

static Str whyTitle(const ExplainSection *s) {
    if (s->tech == 0) return hintMessage();
    int t = s->tech;
    return format("%s", text[t < 7 ? S_TECH + t - 1 : S_TECH_EXTRA + t - 7]);
}

static void whyButton(Box r, const char *mark, bool enabled) {
    fillRect(r.x, r.y, r.x + r.w, r.y + r.h, cBg, r.h * 0.3f);
    drawText(mark, r.x + r.w / 2, r.y + r.h / 2, r.h * 0.62f, enabled ? cAccent : cMuted, 1);
}

void drawWhy(void) {
    const ExplainSection *s = whySection();
    if (!s) return;
    fillRect(panel.x, panel.y, panel.x + panel.w, panel.y + panel.h, cKey, toolW * 0.15f);
    bool flip = rightToLeft();
    Str head = whyTitle(s);
    Str count = format("%d/%d", whyPage + 1, whyPageCount);
    float countSize = headerH * 0.34f, countW = textWidth(count.s, countSize, 0);
    float headSize = fit(head.s, headerH * 0.4f, bodyBox.w - countW - headerH * 0.4f);
    float headW = textWidth(head.s, headSize, 1);
    float hy = panel.y + headerH * 0.55f;
    float bl = bodyBox.x, br = bodyBox.x + bodyBox.w;
    drawText(head.s, flip ? br - headW / 2 : bl + headW / 2, hy, headSize, cAccent, 1);
    drawText(count.s, flip ? bl + countW / 2 : br - countW / 2, hy, countSize, cMuted, 0);
    float y = bodyBox.y;
    for (int r = pageFirst[whyPage]; r < pageEnd[whyPage]; r++) {
        const char *row = rowText(r);
        if (!row) {
            y += rowH * 0.5f;
            continue;
        }
        float w = textWidth(row, bodySize, 0);
        drawText(row, flip ? br - w / 2 : bl + w / 2, y + rowH * 0.5f, bodySize, cKeyText, 0);
        y += rowH;
    }
    whyButton(prevBox, flip ? "\u203a" : "\u2039", whyPage > 0);
    whyButton(nextBox, flip ? "\u2039" : "\u203a", whyPage < whyPageCount - 1);
    fillRect(closeBox.x, closeBox.y, closeBox.x + closeBox.w, closeBox.y + closeBox.h, cBg, closeBox.h * 0.3f);
    drawGlyph(G_CLOSE, closeBox.x + closeBox.w / 2, closeBox.y + closeBox.h / 2, closeBox.h * 0.32f, cKeyText);
}

int whyTargetAt(float x, float y) {
    if (!whyLive()) return -1;
    arrangeWhy();
    if (contains(prevBox, x, y)) return WHY_PREV;
    if (contains(nextBox, x, y)) return WHY_NEXT;
    if (contains(closeBox, x, y)) return WHY_CLOSE;
    if (contains(panel, x, y)) return WHY_BODY;
    return -1;
}

void whyAct(int t) {
    if (t == WHY_PREV || t == WHY_NEXT) turnWhy(t == WHY_PREV ? -1 : 1);
    else if (t == WHY_CLOSE) hideWhy();
    invalidate();
}

int whyPageNumber(void) {
    return whyPage;
}

int whyPages(void) {
    arrangeWhy();
    return whyPageCount;
}
