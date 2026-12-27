#include "Explain.h"
#include "ExplainTexts.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

_Static_assert(EXPLAIN_KEYS <= 256, "EXPLAIN_KEYS");

#define ROW SUDOKU_ROW
#define COL SUDOKU_COL
#define BOX SUDOKU_BOX
#define UNITS SUDOKU_UNITS
#define ARROW "\xe2\x86\x92 "

static const char *const FISH_NAMES[] = {"", "", "X-Wing", "Swordfish", "Jellyfish"};
static const char GROUP_NAMES[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";

typedef struct Buf {
    char *p;
    int n;
    int cap;
} Buf;

typedef struct Vals {
    int count;
    const char *name[24];
    int at[24];
    Buf buf;
} Vals;

typedef struct Fig {
    int kind;
    int digits;
    int a;
    int b;
    const int *cells;
    int cellCount;
    int elimFirst;
    int elimCount;
} Fig;

typedef struct Elims {
    int count;
    int cell[1024];
    int mask[1024];
} Elims;

typedef struct Ctx {
    int t;
    Sudoku *engine;
    int unit;
    int cell;
    int d;
    const int *values;
    const int *cands;
    const int *elimCell;
    const int *elimDigit;
    int elimCount;
    const int *removedAt;
    int rating;
} Ctx;

static void grow(Buf *b, int more) {
    if (b->n + more + 1 <= b->cap) return;
    int cap = b->cap ? b->cap : 256;
    while (cap < b->n + more + 1) cap *= 2;
    b->p = realloc(b->p, (size_t)cap);
    b->cap = cap;
}

static void put(Buf *b, const char *s, int len) {
    grow(b, len);
    memcpy(b->p + b->n, s, (size_t)len);
    b->n += len;
    b->p[b->n] = 0;
}

static void puts_(Buf *b, const char *s) {
    put(b, s, (int)strlen(s));
}

static void putInt(Buf *b, int v) {
    char tmp[16];
    snprintf(tmp, sizeof(tmp), "%d", v);
    puts_(b, tmp);
}

static void clear(Buf *b) {
    b->n = 0;
    grow(b, 0);
    b->p[0] = 0;
}

static int bit(int d) {
    return 1 << (d - 1);
}

static int popcount(int m) {
    return __builtin_popcount((unsigned)m);
}

static int only(int mask) {
    for (int d = 1; d <= 9; d++) if (mask & bit(d)) return d;
    return 0;
}

static int inUnitCells(int u, int c) {
    for (int k = 0; k < 9; k++) if (UNITS[u][k] == c) return 1;
    return 0;
}

static void cellNameTo(Buf *b, int c) {
    if (c < 0 || c > 80) {
        puts_(b, "rNaNcNaN");
        return;
    }
    puts_(b, "r");
    putInt(b, ROW[c] + 1);
    puts_(b, "c");
    putInt(b, COL[c] + 1);
}

static void cellListTo(Buf *b, const int *cells, int n) {
    for (int i = 0; i < n; i++) {
        if (i) puts_(b, ", ");
        cellNameTo(b, cells[i]);
    }
}

static void digitListTo(Buf *b, int mask) {
    int first = 1;
    for (int d = 1; d <= 9; d++) {
        if (!(mask & bit(d))) continue;
        if (!first) puts_(b, ", ");
        putInt(b, d);
        first = 0;
    }
}

static void onlyTo(Buf *b, int mask) {
    int d = only(mask);
    if (d) putInt(b, d);
    else puts_(b, "undefined");
}

static int keyIs(const char *name, const char *at, int len) {
    return (int)strlen(name) == len && memcmp(name, at, (size_t)len) == 0;
}

static void fillTo(Buf *b, const char *text, const Vals *v) {
    const char *p = text;
    while (*p) {
        if (*p == '{') {
            const char *q = p + 1;
            while ((*q >= 'A' && *q <= 'Z') || (*q >= 'a' && *q <= 'z')) q++;
            if (q > p + 1 && *q == '}') {
                int found = -1;
                if (v) {
                    for (int i = 0; i < v->count; i++) {
                        if (keyIs(v->name[i], p + 1, (int)(q - p - 1))) {
                            found = i;
                            break;
                        }
                    }
                }
                if (found >= 0) puts_(b, v->buf.p + v->at[found]);
                else put(b, p, (int)(q - p + 1));
                p = q + 1;
                continue;
            }
        }
        put(b, p, 1);
        p++;
    }
}

static void fillInt(Buf *b, const char *text, const char *name, int n) {
    Vals v = {0};
    v.count = 1;
    v.name[0] = name;
    v.at[0] = 0;
    putInt(&v.buf, n);
    fillTo(b, text, &v);
    free(v.buf.p);
}

static void unitNameTo(const Explainer *e, Buf *b, int u) {
    if (u < 0 || u > 26) puts_(b, "undefined");
    else if (u < 9) fillInt(b, e->x[X_row], "n", u + 1);
    else if (u < 18) fillInt(b, e->x[X_col], "n", u - 8);
    else puts_(b, e->x[X_boxes + u - 18]);
}

static void inUnitTo(const Explainer *e, Buf *b, int u) {
    if (u < 0 || u > 26) puts_(b, "undefined");
    else if (u < 9) fillInt(b, e->x[X_inRow], "n", u + 1);
    else if (u < 18) fillInt(b, e->x[X_inCol], "n", u - 8);
    else puts_(b, e->x[X_inBoxes + u - 18]);
}

static Buf *begin(Vals *v, const char *name) {
    v->name[v->count] = name;
    v->at[v->count] = v->buf.n;
    v->count++;
    grow(&v->buf, 0);
    return &v->buf;
}

static void end(Vals *v) {
    put(&v->buf, "", 0);
    v->buf.n++;
    grow(&v->buf, 0);
}

static void vText(Vals *v, const char *name, const char *text) {
    puts_(begin(v, name), text);
    end(v);
}

static void vInt(Vals *v, const char *name, int n) {
    putInt(begin(v, name), n);
    end(v);
}

static void vOnly(Vals *v, const char *name, int mask) {
    onlyTo(begin(v, name), mask);
    end(v);
}

static void vCell(Vals *v, const char *name, int c) {
    cellNameTo(begin(v, name), c);
    end(v);
}

static void vCells(Vals *v, const char *name, const int *cells, int n) {
    cellListTo(begin(v, name), cells, n);
    end(v);
}

static void vDigits(Vals *v, const char *name, int mask) {
    digitListTo(begin(v, name), mask);
    end(v);
}

static void vUnit(const Explainer *e, Vals *v, const char *name, int u) {
    unitNameTo(e, begin(v, name), u);
    end(v);
}

static void vIn(const Explainer *e, Vals *v, const char *name, int u) {
    inUnitTo(e, begin(v, name), u);
    end(v);
}

static void reset(Vals *v) {
    v->count = 0;
    v->buf.n = 0;
}

static unsigned decode(const unsigned char *p, int *len) {
    if (p[0] < 0x80) {
        *len = 1;
        return p[0];
    }
    if ((p[0] & 0xE0) == 0xC0 && p[1]) {
        *len = 2;
        return ((unsigned)(p[0] & 0x1F) << 6) | (p[1] & 0x3F);
    }
    if ((p[0] & 0xF0) == 0xE0 && p[1] && p[2]) {
        *len = 3;
        return ((unsigned)(p[0] & 0x0F) << 12) | ((unsigned)(p[1] & 0x3F) << 6) | (p[2] & 0x3F);
    }
    *len = 0;
    return 0;
}

static void capitalTo(const Explainer *e, Buf *b, const char *text) {
    if (text[0] == 'r' && text[1] >= '0' && text[1] <= '9') {
        puts_(b, text);
        return;
    }
    int len = 0;
    unsigned ch = text[0] ? decode((const unsigned char *)text, &len) : 0;
    if (len) {
        for (int i = 0; i < e->capCount; i++) {
            if (e->capFrom[i] == ch) {
                puts_(b, e->capTo[i]);
                puts_(b, text + len);
                return;
            }
        }
    }
    puts_(b, text);
}

static void sayTo(const Explainer *e, Buf *b, int key, const Vals *v) {
    Buf filled = {0};
    clear(&filled);
    fillTo(&filled, e->x[key], v);
    capitalTo(e, b, filled.p);
    free(filled.p);
}

static void push(Explainer *e, const char *text) {
    if (e->lineCount == e->lineRoom) {
        e->lineRoom = e->lineRoom ? e->lineRoom * 2 : 64;
        e->lines = realloc(e->lines, sizeof(char *) * (size_t)e->lineRoom);
    }
    size_t n = strlen(text) + 1;
    e->lines[e->lineCount] = malloc(n);
    memcpy(e->lines[e->lineCount], text, n);
    e->lineCount++;
}

static void say(Explainer *e, int key, const Vals *v) {
    Buf b = {0};
    clear(&b);
    sayTo(e, &b, key, v);
    push(e, b.p);
    free(b.p);
}

static void sayArrow(Explainer *e, int key, const Vals *v) {
    Buf b = {0};
    clear(&b);
    puts_(&b, ARROW);
    sayTo(e, &b, key, v);
    push(e, b.p);
    free(b.p);
}

static void keyCells(Explainer *e, const int *cells, int n) {
    for (int i = 0; i < n; i++) if (cells[i] >= 0 && cells[i] < 81) e->key[cells[i]] = 1;
}

static void unitCells(Explainer *e, int u) {
    if (u < 0 || u > 26) return;
    for (int k = 0; k < 9; k++) e->area[UNITS[u][k]] = 1;
}

static int unitOf(int kind, int cell) {
    return kind == 0 ? ROW[cell] : kind == 1 ? 9 + COL[cell] : 18 + BOX[cell];
}

static int sharedUnits(const int *cells, int n, int *units) {
    int count = 0;
    int list[3] = {ROW[cells[0]], 9 + COL[cells[0]], 18 + BOX[cells[0]]};
    for (int i = 0; i < 3; i++) {
        int all = 1;
        for (int k = 0; k < n; k++) if (!inUnitCells(list[i], cells[k])) all = 0;
        if (all) units[count++] = list[i];
    }
    return count;
}

static int firstShared(const int *cells, int n) {
    int units[3];
    return sharedUnits(cells, n, units) ? units[0] : -1;
}

static int holder(const int *values, const int *cells, int d, int skip) {
    for (int k = 0; k < 9; k++) if (cells[k] != skip && values[cells[k]] == d) return cells[k];
    return -1;
}

static int figuresOf(Sudoku *s, Fig *list) {
    int cell = 0, elim = 0;
    for (int f = 0; f < s->figCount; f++) {
        list[f].kind = s->figKind[f];
        list[f].digits = s->figDigits[f];
        list[f].a = s->figA[f];
        list[f].b = s->figB[f];
        list[f].cells = s->figCells + cell;
        list[f].cellCount = s->figCellEnd[f] - cell;
        list[f].elimFirst = elim;
        list[f].elimCount = s->figElimEnd[f] - elim;
        cell = s->figCellEnd[f];
        elim = s->figElimEnd[f];
    }
    return s->figCount;
}

static void addFigElims(const Sudoku *s, const Fig *f, Elims *out) {
    for (int k = 0; k < f->elimCount && out->count < 1024; k++) {
        out->cell[out->count] = s->figElimCell[f->elimFirst + k];
        out->mask[out->count] = s->figElimMask[f->elimFirst + k];
        out->count++;
    }
}

static void stepElims(const Ctx *ctx, Elims *out) {
    int byCell[81] = {0};
    for (int i = 0; i < ctx->elimCount; i++) byCell[ctx->elimCell[i]] |= bit(ctx->elimDigit[i]);
    out->count = 0;
    for (int c = 0; c < 81; c++) {
        if (!byCell[c]) continue;
        out->cell[out->count] = c;
        out->mask[out->count] = byCell[c];
        out->count++;
    }
}

static void removeLine(Explainer *e, const Elims *el) {
    if (!el->count) return;
    Vals v = {0};
    Buf *b = begin(&v, "list");
    for (int i = 0; i < el->count; i++) {
        if (i) puts_(b, ", ");
        cellNameTo(b, el->cell[i]);
        puts_(b, " (");
        digitListTo(b, el->mask[i]);
        puts_(b, ")");
    }
    end(&v);
    say(e, X_remove, &v);
    free(v.buf.p);
}

static void removeFig(Explainer *e, const Sudoku *s, const Fig *f) {
    Elims el;
    el.count = 0;
    addFigElims(s, f, &el);
    removeLine(e, &el);
}

static void hiddenSingle(Explainer *e, const Ctx *ctx) {
    int cell = ctx->cell, d = ctx->d;
    const int *values = ctx->values;
    int u = unitOf(ctx->unit, cell);
    Vals v = {0};
    vUnit(e, &v, "unit", u);
    vIn(e, &v, "inUnit", u);
    vInt(&v, "d", d);
    say(e, X_hiddenIntro, &v);
    unitCells(e, u);
    for (int k = 0; k < 9; k++) {
        int c = UNITS[u][k];
        if (c == cell || values[c]) continue;
        const int *reasons[3] = {UNITS[ROW[c]], UNITS[9 + COL[c]], UNITS[18 + BOX[c]]};
        const int keys[3] = {X_blockedRow, X_blockedCol, X_blockedBox};
        int said = 0;
        for (int i = 0; i < 3; i++) {
            int by = holder(values, reasons[i], d, c);
            if (by < 0) continue;
            reset(&v);
            vCell(&v, "cell", c);
            vInt(&v, "d", d);
            vCell(&v, "by", by);
            say(e, keys[i], &v);
            e->key[by] = 1;
            said = 1;
            break;
        }
        if (!said && ctx->removedAt[c * 9 + d - 1]) {
            reset(&v);
            vCell(&v, "cell", c);
            vInt(&v, "d", d);
            vInt(&v, "n", ctx->removedAt[c * 9 + d - 1]);
            say(e, X_blockedStep, &v);
        }
    }
    reset(&v);
    vCell(&v, "cell", cell);
    vInt(&v, "d", d);
    say(e, X_hiddenOnly, &v);
    free(v.buf.p);
}

static void nakedSingle(Explainer *e, const Ctx *ctx) {
    int cell = ctx->cell, d = ctx->d;
    const int *values = ctx->values;
    Vals v = {0};
    vCell(&v, "cell", cell);
    say(e, X_nakedIntro, &v);
    const int *units[3] = {UNITS[ROW[cell]], UNITS[9 + COL[cell]], UNITS[18 + BOX[cell]]};
    const int many[3] = {X_seenRow, X_seenCol, X_seenBox};
    const int one[3] = {X_seenRowOne, X_seenColOne, X_seenBoxOne};
    int done = bit(d);
    for (int i = 0; i < 3; i++) {
        int seen = 0;
        for (int x = 1; x <= 9; x++) {
            if (done & bit(x)) continue;
            int by = holder(values, units[i], x, cell);
            if (by < 0) continue;
            seen |= bit(x);
            done |= bit(x);
            e->key[by] = 1;
        }
        for (int k = 0; k < 9; k++) e->area[units[i][k]] = 1;
        if (seen) {
            reset(&v);
            vDigits(&v, "digits", seen);
            say(e, popcount(seen) == 1 ? one[i] : many[i], &v);
        }
    }
    int stepDigits[730] = {0};
    for (int x = 1; x <= 9; x++) {
        int n = ctx->removedAt[cell * 9 + x - 1];
        if ((done & bit(x)) || !n) continue;
        if (n < 730) stepDigits[n] |= bit(x);
    }
    for (int n = 1; n < 730; n++) {
        if (!stepDigits[n]) continue;
        reset(&v);
        vInt(&v, "n", n);
        vDigits(&v, "digits", stepDigits[n]);
        say(e, popcount(stepDigits[n]) == 1 ? X_seenStepOne : X_seenStep, &v);
    }
    reset(&v);
    vCell(&v, "cell", cell);
    vInt(&v, "d", d);
    say(e, X_nakedOnly, &v);
    free(v.buf.p);
}

static void canGo(Explainer *e, int u, int d, const int *cells, int n) {
    Vals v = {0};
    vIn(e, &v, "inUnit", u);
    vUnit(e, &v, "unit", u);
    vInt(&v, "d", d);
    vCells(&v, "cells", cells, n);
    say(e, X_canGo, &v);
    free(v.buf.p);
}

static void sorted2(int a, int b, int *out) {
    out[0] = a < b ? a : b;
    out[1] = a < b ? b : a;
}

static void locked(Explainer *e, const Sudoku *s, const Fig *f) {
    int d = only(f->digits);
    keyCells(e, f->cells, f->cellCount);
    unitCells(e, f->a);
    canGo(e, f->a, d, f->cells, f->cellCount);
    Vals v = {0};
    if (f->kind == SUDOKU_FIG_POINTING) {
        vIn(e, &v, "inLine", f->b);
        vUnit(e, &v, "line", f->b);
        vInt(&v, "d", d);
        say(e, X_pointing2, &v);
        say(e, X_pointing3, &v);
    } else {
        vIn(e, &v, "inBox", f->b);
        vUnit(e, &v, "box", f->b);
        vIn(e, &v, "inLine", f->a);
        vUnit(e, &v, "line", f->a);
        vInt(&v, "d", d);
        say(e, X_claiming2, &v);
        say(e, X_claiming3, &v);
    }
    free(v.buf.p);
    removeFig(e, s, f);
}

static void subset(Explainer *e, const Sudoku *s, const Fig *f) {
    keyCells(e, f->cells, f->cellCount);
    unitCells(e, f->a);
    Vals v = {0};
    vIn(e, &v, "inUnit", f->a);
    vUnit(e, &v, "unit", f->a);
    vInt(&v, "n", f->cellCount);
    vCells(&v, "cells", f->cells, f->cellCount);
    vDigits(&v, "digits", f->digits);
    if (f->kind == SUDOKU_FIG_NAKED) {
        say(e, X_naked1, &v);
        say(e, X_naked2, &v);
        say(e, X_naked3, &v);
    } else {
        say(e, X_hidden1, &v);
        say(e, X_hidden2, &v);
        say(e, X_hidden3, &v);
    }
    free(v.buf.p);
    removeFig(e, s, f);
}

static void fish(Explainer *e, const Sudoku *s, const Fig *f) {
    int d = only(f->digits), type = f->a, base = f->b & 511, cover = f->b >> 9;
    int n = popcount((base << 1) & 511);
    Vals v = {0};
    vInt(&v, "d", d);
    say(e, X_onlyDigit, &v);
    int coverUnits[9], baseUnits[9], nc = 0, nb = 0;
    for (int k = 0; k < 9; k++) if (cover & (1 << k)) coverUnits[nc++] = (1 - type) * 9 + k;
    for (int l = 0; l < 9; l++) if (base & (1 << l)) baseUnits[nb++] = type * 9 + l;
    int fins[81], nf = 0;
    for (int i = 0; i < f->cellCount; i++) {
        int in = 0;
        for (int j = 0; j < nc; j++) if (inUnitCells(coverUnits[j], f->cells[i])) in = 1;
        if (!in) fins[nf++] = f->cells[i];
    }
    for (int j = 0; j < nb; j++) {
        int part[81], np = 0;
        for (int i = 0; i < f->cellCount; i++) if (inUnitCells(baseUnits[j], f->cells[i])) part[np++] = f->cells[i];
        canGo(e, baseUnits[j], d, part, np);
    }
    keyCells(e, f->cells, f->cellCount);
    for (int j = 0; j < nc; j++) unitCells(e, coverUnits[j]);
    reset(&v);
    Buf *b = begin(&v, "covers");
    for (int j = 0; j < nc; j++) {
        if (j) puts_(b, ", ");
        unitNameTo(e, b, coverUnits[j]);
    }
    end(&v);
    vText(&v, "name", n < 5 ? FISH_NAMES[n] : "undefined");
    vInt(&v, "n", n);
    vInt(&v, "d", d);
    vCells(&v, "fins", fins, nf);
    if (!nf) {
        say(e, type == 0 ? X_fishRows : X_fishCols, &v);
        say(e, type == 0 ? X_fishFillRows : X_fishFillCols, &v);
        say(e, type == 0 ? X_fishOutRows : X_fishOutCols, &v);
    } else {
        say(e, X_finIntro, &v);
        say(e, X_finCase1, &v);
        say(e, X_finCase2, &v);
        say(e, X_finBoth, &v);
    }
    free(v.buf.p);
    removeFig(e, s, f);
}

static void wing(Explainer *e, const Sudoku *s, const Fig *f, int t) {
    int p = f->cells[0], a = f->cells[1], b = f->cells[2];
    const int *before = e->cands;
    keyCells(e, f->cells, f->cellCount);
    Vals v = {0};
    vCell(&v, "a", p);
    vCell(&v, "b", a);
    vCell(&v, "c", b);
    vOnly(&v, "x", before[a] & ~f->digits);
    vOnly(&v, "y", before[b] & ~f->digits);
    vOnly(&v, "z", f->digits);
    say(e, X_wing1, &v);
    if (t == 4) {
        say(e, X_wing2, &v);
        say(e, X_seesNote, NULL);
        say(e, X_wing3, &v);
        say(e, X_wing4, &v);
        say(e, X_wing5, &v);
        say(e, X_wing6, &v);
        say(e, X_wing7, &v);
    } else {
        say(e, X_xyz2, &v);
        say(e, X_seesNote, NULL);
        say(e, X_wing3, &v);
        say(e, X_xyz4, &v);
        say(e, X_wing4, &v);
        say(e, X_wing5, &v);
        say(e, X_xyz6, &v);
    }
    free(v.buf.p);
    removeFig(e, s, f);
}

static void skyLines(Explainer *e, const Sudoku *s, const Fig *f, const Vals *v) {
    say(e, X_sky4, v);
    say(e, X_sky5, v);
    say(e, X_sky6, v);
    say(e, X_sky7, v);
    removeFig(e, s, f);
}

static void skyscraper(Explainer *e, const Sudoku *s, const Fig *f) {
    int d = only(f->digits);
    int top1 = f->cells[0], top2 = f->cells[1], bottom1 = f->cells[2], bottom2 = f->cells[3];
    keyCells(e, f->cells, f->cellCount);
    int pair[2] = {bottom1, bottom2};
    int shared = firstShared(pair, 2);
    Vals v = {0};
    vInt(&v, "d", d);
    vCell(&v, "a", top1);
    vCell(&v, "b", top2);
    vCell(&v, "c", bottom1);
    vCell(&v, "e", bottom2);
    vIn(e, &v, "inUnit", shared);
    vUnit(e, &v, "unit", shared);
    say(e, X_onlyDigit, &v);
    int cells[2];
    sorted2(bottom1, top1, cells);
    canGo(e, f->a, d, cells, 2);
    sorted2(bottom2, top2, cells);
    canGo(e, f->b, d, cells, 2);
    skyLines(e, s, f, &v);
    free(v.buf.p);
}

static void kite(Explainer *e, const Sudoku *s, const Fig *f) {
    int d = only(f->digits);
    int rowEnd = f->cells[0], inBox = f->cells[1], boxMate = f->cells[2], colEnd = f->cells[3];
    keyCells(e, f->cells, f->cellCount);
    Vals v = {0};
    vInt(&v, "d", d);
    vCell(&v, "a", rowEnd);
    vCell(&v, "b", colEnd);
    vCell(&v, "c", inBox);
    vCell(&v, "e", boxMate);
    vIn(e, &v, "inUnit", 18 + BOX[inBox]);
    vUnit(e, &v, "unit", 18 + BOX[inBox]);
    say(e, X_onlyDigit, &v);
    int cells[2];
    sorted2(rowEnd, inBox, cells);
    canGo(e, f->a, d, cells, 2);
    sorted2(boxMate, colEnd, cells);
    canGo(e, f->b, d, cells, 2);
    skyLines(e, s, f, &v);
    free(v.buf.p);
}

static void wWing(Explainer *e, const Sudoku *s, const Fig *f) {
    int p = f->cells[0], q = f->cells[1], e1 = f->cells[2], e2 = f->cells[3];
    keyCells(e, f->cells, f->cellCount);
    Vals v = {0};
    vCell(&v, "a", p);
    vCell(&v, "b", q);
    vCell(&v, "c", e1);
    vCell(&v, "e", e2);
    vOnly(&v, "x", f->a);
    vOnly(&v, "y", f->digits & ~f->a);
    vIn(e, &v, "inUnit", f->b);
    vUnit(e, &v, "unit", f->b);
    say(e, X_ww1, &v);
    int cells[2];
    sorted2(e1, e2, cells);
    canGo(e, f->b, only(f->a), cells, 2);
    say(e, X_ww3, &v);
    say(e, X_ww4, &v);
    say(e, X_ww5, &v);
    say(e, X_ww6, &v);
    free(v.buf.p);
    removeFig(e, s, f);
}

static const Fig *findFig(const Fig *figs, int n, int kind) {
    for (int i = 0; i < n; i++) if (figs[i].kind == kind) return &figs[i];
    return NULL;
}

static void rectangle(Explainer *e, const Sudoku *s, const Fig *figs, int nfig, int t) {
    const Fig *f = findFig(figs, nfig, SUDOKU_FIG_RECTANGLE);
    const int *corners = f->cells;
    const int *before = e->cands;
    int m = f->digits;
    keyCells(e, corners, 4);
    int floors[4], roofs[4], nfl = 0, nr = 0;
    for (int i = 0; i < 4; i++) {
        if (before[corners[i]] == m) floors[nfl++] = corners[i];
        else roofs[nr++] = corners[i];
    }
    for (int i = nfl; i < 4; i++) floors[i] = -1;
    for (int i = nr; i < 4; i++) roofs[i] = -1;
    int xy[2] = {0, 0}, nxy = 0;
    for (int d = 1; d <= 9; d++) if ((m & bit(d)) && nxy < 2) xy[nxy++] = d;
    Vals v = {0};
    vCells(&v, "cells", corners, 4);
    say(e, X_ur1, &v);
    reset(&v);
    int k = f->b;
    if (t == 25) vCell(&v, "cells", corners[k & 3]);
    else vCells(&v, "cells", floors, nfl);
    if (t == 25) {
        vOnly(&v, "x", f->a);
        vOnly(&v, "y", m & ~f->a);
    } else {
        vInt(&v, "x", xy[0]);
        vInt(&v, "y", xy[1]);
    }
    say(e, X_ur2, &v);
    reset(&v);
    vInt(&v, "x", xy[0]);
    vInt(&v, "y", xy[1]);
    say(e, X_ur3, &v);
    Elims el;
    el.count = 0;
    for (int i = 0; i < nfig; i++) addFigElims(s, &figs[i], &el);
    if (t == 10) {
        reset(&v);
        vCell(&v, "cell", f->a);
        vInt(&v, "x", xy[0]);
        vInt(&v, "y", xy[1]);
        say(e, X_ur4, &v);
    } else if (t == 20 || t == 23) {
        int tops[4], nt = 0;
        for (int i = 0; i < 4; i++) if (f->b & (1 << i)) tops[nt++] = corners[i];
        reset(&v);
        vCells(&v, "cells", tops, nt);
        vOnly(&v, "z", f->a);
        say(e, X_urRoofs, &v);
        say(e, X_urSeeAll, &v);
    } else if (t == 21) {
        const Fig *sub = findFig(figs, nfig, SUDOKU_FIG_SUBSET);
        int tops[4], nt = 0;
        for (int i = 0; i < 4; i++) if (f->b & (1 << i)) tops[nt++] = corners[i];
        keyCells(e, sub->cells, sub->cellCount);
        unitCells(e, sub->a);
        reset(&v);
        vCells(&v, "cells", tops, nt);
        vDigits(&v, "digits", f->a);
        say(e, X_urExtra, &v);
        reset(&v);
        vDigits(&v, "digits", f->a);
        vIn(e, &v, "inUnit", sub->a);
        vUnit(e, &v, "unit", sub->a);
        vInt(&v, "n", sub->cellCount + 1);
        vDigits(&v, "all", sub->digits);
        vCells(&v, "cells", sub->cells, sub->cellCount);
        say(e, X_urVirtual, &v);
        reset(&v);
        vIn(e, &v, "inUnit", sub->a);
        vUnit(e, &v, "unit", sub->a);
        vDigits(&v, "digits", sub->digits);
        say(e, X_naked3, &v);
    } else if (t == 22) {
        unitCells(e, f->b);
        reset(&v);
        vIn(e, &v, "inUnit", f->b);
        vUnit(e, &v, "unit", f->b);
        vOnly(&v, "x", f->a);
        vOnly(&v, "y", m & ~f->a);
        vCell(&v, "a", roofs[0]);
        vCell(&v, "b", roofs[1]);
        say(e, X_ur4a, &v);
        say(e, X_ur4b, &v);
        say(e, X_ur4c, &v);
    } else if (t == 24) {
        reset(&v);
        vOnly(&v, "x", f->a);
        vOnly(&v, "y", m & ~f->a);
        vCell(&v, "a", floors[0]);
        vCell(&v, "b", floors[1]);
        vCell(&v, "c", roofs[0]);
        vCell(&v, "e", roofs[1]);
        say(e, f->b == 0 ? X_ur6Rows : X_ur6Cols, &v);
        say(e, X_ur6b, &v);
        say(e, X_ur6c, &v);
    } else {
        int a = corners[k & 3], d = corners[(k + 2) & 3];
        int rowMate = -1, colMate = -1;
        for (int i = 0; i < 4; i++) if (rowMate < 0 && corners[i] != d && ROW[corners[i]] == ROW[d]) rowMate = corners[i];
        for (int i = 0; i < 4; i++) if (colMate < 0 && corners[i] != d && COL[corners[i]] == COL[d]) colMate = corners[i];
        reset(&v);
        vCell(&v, "a", a);
        vCell(&v, "e", d);
        vCell(&v, "b", rowMate);
        vCell(&v, "c", colMate);
        vOnly(&v, "x", f->a);
        vOnly(&v, "y", m & ~f->a);
        vIn(e, &v, "inRow", ROW[d]);
        vUnit(e, &v, "row", ROW[d]);
        vIn(e, &v, "inCol", 9 + COL[d]);
        vUnit(e, &v, "col", 9 + COL[d]);
        say(e, X_hr3, &v);
        say(e, X_hr4, &v);
        say(e, X_hr5, &v);
    }
    free(v.buf.p);
    removeLine(e, &el);
}

static void bug(Explainer *e, const Sudoku *s, const Fig *f) {
    int tri = f->cells[0];
    keyCells(e, f->cells, f->cellCount);
    Vals v = {0};
    vCell(&v, "cell", tri);
    vDigits(&v, "digits", e->cands[tri]);
    vOnly(&v, "x", f->digits);
    say(e, X_bug1, &v);
    say(e, X_bug2, &v);
    say(e, X_bug3, &v);
    say(e, X_bug4, &v);
    free(v.buf.p);
    removeFig(e, s, f);
}

static void emptyRectangle(Explainer *e, const Sudoku *s, const Fig *f) {
    int d = only(f->digits), near = f->cells[0], far = f->cells[1], target = f->cells[2], box = f->a;
    int row = f->b / 9, col = f->b % 9;
    int boxCells[9], nbx = 0;
    for (int k = 0; k < 9; k++) if (e->cands[UNITS[box][k]] & bit(d)) boxCells[nbx++] = UNITS[box][k];
    keyCells(e, boxCells, nbx);
    int pair[2] = {near, far};
    keyCells(e, pair, 2);
    int units[3], nu = sharedUnits(pair, 2, units), link = -1;
    for (int i = 0; i < nu; i++) {
        if (units[i] < 18) {
            link = units[i];
            break;
        }
    }
    int nearLine = link >= 0 && link < 9 ? 9 + COL[near] : ROW[near];
    int crossOff = nearLine < 9 ? row : 9 + col;
    int crossOn = nearLine < 9 ? 9 + col : row;
    Vals v = {0};
    vInt(&v, "d", d);
    vCell(&v, "a", near);
    vCell(&v, "b", far);
    vCell(&v, "c", target);
    vIn(e, &v, "inLine", crossOff);
    vUnit(e, &v, "line", crossOff);
    vIn(e, &v, "inCross", crossOn);
    vUnit(e, &v, "cross", crossOn);
    vIn(e, &v, "inRow", row);
    vUnit(e, &v, "row", row);
    vIn(e, &v, "inCol", 9 + col);
    vUnit(e, &v, "col", 9 + col);
    say(e, X_onlyDigit, &v);
    canGo(e, box, d, boxCells, nbx);
    say(e, X_er2, &v);
    int cells[2];
    sorted2(near, far, cells);
    canGo(e, link, d, cells, 2);
    say(e, X_er4, &v);
    say(e, X_er5, &v);
    say(e, X_er6, &v);
    free(v.buf.p);
    removeFig(e, s, f);
}

static void remotePair(Explainer *e, const Sudoku *s, const Fig *f) {
    int xy[2] = {0, 0}, n = 0;
    for (int d = 1; d <= 9; d++) if ((f->digits & bit(d)) && n < 2) xy[n++] = d;
    keyCells(e, f->cells, f->cellCount);
    Vals v = {0};
    vInt(&v, "x", xy[0]);
    vInt(&v, "y", xy[1]);
    vCells(&v, "cells", f->cells, f->cellCount);
    vCell(&v, "a", f->cells[0]);
    vCell(&v, "b", f->cells[f->cellCount - 1]);
    say(e, X_rp1, &v);
    say(e, X_rp2, &v);
    say(e, X_rp3, &v);
    say(e, X_rp4, &v);
    free(v.buf.p);
    removeFig(e, s, f);
}

static void quad(Explainer *e, const Sudoku *s, const Fig *f) {
    keyCells(e, f->cells, f->cellCount);
    Vals v = {0};
    vCells(&v, "cells", f->cells, f->cellCount);
    vDigits(&v, "digits", f->a);
    vDigits(&v, "others", f->a & ~f->digits);
    vOnly(&v, "z", f->digits);
    say(e, X_q1, &v);
    say(e, X_seesNote, NULL);
    say(e, X_q2, &v);
    say(e, X_q3, &v);
    say(e, X_q4, &v);
    free(v.buf.p);
    removeFig(e, s, f);
}

typedef struct Node {
    int cells[3];
    int count;
    int d;
} Node;

static Node nodeInfo(const Sudoku *s, int node) {
    Node info;
    if (node < 729) {
        info.cells[0] = node / 9;
        info.count = 1;
        info.d = node % 9 + 1;
        return info;
    }
    int g = node - 729;
    info.count = s->groupSize[g];
    for (int i = 0; i < info.count && i < 3; i++) info.cells[i] = s->groupCells[g * 3 + i];
    info.d = s->groupDigit[g];
    return info;
}

static void nodeNameTo(Buf *b, const Node *info) {
    for (int i = 0; i < info->count; i++) {
        if (i) puts_(b, "/");
        cellNameTo(b, info->cells[i]);
    }
}

static void vNode(Vals *v, const char *name, const Node *info) {
    nodeNameTo(begin(v, name), info);
    end(v);
}

static int nodeHas(const Node *info, int c) {
    for (int i = 0; i < info->count; i++) if (info->cells[i] == c) return 1;
    return 0;
}

static void linkTo(Explainer *e, Buf *out, const Sudoku *s, int from, int to, const int *before) {
    Node a = nodeInfo(s, from >> 1), b = nodeInfo(s, to >> 1);
    int same = a.count == 1 && b.count == 1 && a.cells[0] == b.cells[0];
    int cells[6], n = 0;
    for (int i = 0; i < a.count; i++) cells[n++] = a.cells[i];
    for (int i = 0; i < b.count; i++) cells[n++] = b.cells[i];
    int units[3], nu = sharedUnits(cells, n, units);
    Vals v = {0};
    if (to & 1) {
        if (same) {
            vNode(&v, "a", &a);
            vInt(&v, "d", a.d);
            vInt(&v, "e", b.d);
            sayTo(e, out, X_factOnCell, &v);
            free(v.buf.p);
            return;
        }
        int unit = -1;
        for (int i = 0; i < nu && unit < 0; i++) {
            int all = 1;
            for (int k = 0; k < 9; k++) {
                int c = UNITS[units[i]][k];
                if ((before[c] & bit(a.d)) && !nodeHas(&a, c) && !nodeHas(&b, c)) all = 0;
            }
            if (all) unit = units[i];
        }
        if (unit < 0) unit = nu ? units[0] : -1;
        vNode(&v, "a", &a);
        vNode(&v, "b", &b);
        vInt(&v, "d", b.d);
        vIn(e, &v, "inUnit", unit);
        vUnit(e, &v, "unit", unit);
        sayTo(e, out, X_factOnUnit, &v);
        free(v.buf.p);
        return;
    }
    if (same) {
        vNode(&v, "a", &a);
        vInt(&v, "d", a.d);
        vInt(&v, "e", b.d);
        sayTo(e, out, X_factOffCell, &v);
        free(v.buf.p);
        return;
    }
    int unit = nu ? units[0] : -1;
    vNode(&v, "a", &a);
    vNode(&v, "b", &b);
    vInt(&v, "d", b.d);
    vIn(e, &v, "inUnit", unit);
    vUnit(e, &v, "unit", unit);
    sayTo(e, out, X_factOffSees, &v);
    free(v.buf.p);
}

static void linkLine(Explainer *e, const Sudoku *s, int from, int to, const int *before) {
    Buf b = {0};
    clear(&b);
    puts_(&b, ARROW);
    linkTo(e, &b, s, from, to, before);
    push(e, b.p);
    free(b.p);
}

static void chain(Explainer *e, const Sudoku *s, const Fig *f) {
    const int *states = f->cells;
    int n = f->cellCount;
    const int *before = e->cands;
    int grouped = 0;
    for (int i = 0; i < n; i++) {
        Node info = nodeInfo(s, states[i] >> 1);
        if (info.count > 1) grouped = 1;
        keyCells(e, info.cells, info.count);
    }
    if (grouped) say(e, X_groupNote, NULL);
    Node first = nodeInfo(s, states[0] >> 1), last = nodeInfo(s, states[n - 1] >> 1);
    say(e, X_chain0, NULL);
    Vals v = {0};
    vNode(&v, "a", &first);
    vInt(&v, "d", first.d);
    say(e, X_chainStart, &v);
    for (int i = 1; i < n; i++) linkLine(e, s, states[i - 1], states[i], before);
    reset(&v);
    vNode(&v, "a", &first);
    vInt(&v, "d", first.d);
    vNode(&v, "b", &last);
    vInt(&v, "e", last.d);
    if (f->a) {
        say(e, X_loop1, &v);
        say(e, X_loop2, NULL);
    } else {
        say(e, X_chainEnd, &v);
        int same = first.count == 1 && last.count == 1 && first.cells[0] == last.cells[0];
        if (first.d == last.d) say(e, X_chainSame, &v);
        else if (same) say(e, X_chainCell, &v);
        else say(e, X_chainCross, &v);
    }
    free(v.buf.p);
    removeFig(e, s, f);
}

static void alsLine(Explainer *e, const Fig *f, const char *name) {
    Vals v = {0};
    vText(&v, "name", name);
    vCells(&v, "cells", f->cells, f->cellCount);
    vInt(&v, "n", f->cellCount);
    vDigits(&v, "digits", f->digits);
    say(e, f->cellCount == 1 ? X_alsGroupOne : X_alsGroup, &v);
    free(v.buf.p);
}

static void groupName(char *out, int i) {
    if (i >= 0 && i < 26) {
        out[0] = GROUP_NAMES[i];
        out[1] = 0;
    } else {
        strcpy(out, "undefined");
    }
}

static int byRole(const Fig *const *list, int n, const Fig **out) {
    for (int i = 0; i < n; i++) out[i] = list[i];
    for (int i = 1; i < n; i++) {
        const Fig *g = out[i];
        int j = i - 1;
        while (j >= 0 && out[j]->a > g->a) {
            out[j + 1] = out[j];
            j--;
        }
        out[j + 1] = g;
    }
    return n;
}

static void als(Explainer *e, const Sudoku *s, const Fig *figs, int nfig, int t) {
    const Fig *groups[64] = {0};
    int ng = 0;
    for (int i = 0; i < nfig; i++) if (figs[i].kind == SUDOKU_FIG_ALS) groups[ng++] = &figs[i];
    Elims el;
    el.count = 0;
    for (int i = 0; i < nfig; i++) addFigElims(s, &figs[i], &el);
    for (int i = 0; i < ng; i++) keyCells(e, groups[i]->cells, groups[i]->cellCount);
    Vals v = {0};
    char name[16], other[16];
    if (t == 33) {
        const Fig *link = findFig(figs, nfig, SUDOKU_FIG_LINKS);
        const Fig *A = groups[0], *B = groups[1];
        alsLine(e, A, "A");
        alsLine(e, B, "B");
        say(e, X_alsKey, NULL);
        if (popcount(link->digits) == 1) {
            vOnly(&v, "x", link->digits);
            vText(&v, "a", "A");
            vText(&v, "b", "B");
            say(e, X_xz1, &v);
            reset(&v);
            vOnly(&v, "x", link->digits);
            vDigits(&v, "z", A->digits & B->digits & ~link->digits);
            say(e, X_xz2, &v);
            say(e, X_xz3, &v);
        } else {
            vDigits(&v, "digits", link->digits);
            say(e, X_xzDouble, &v);
        }
    } else if (t == 34) {
        const Fig *link = findFig(figs, nfig, SUDOKU_FIG_LINKS);
        const Fig *C = groups[0], *A = groups[1], *B = groups[2];
        alsLine(e, C, "C");
        alsLine(e, A, "A");
        alsLine(e, B, "B");
        say(e, X_alsKey, NULL);
        vOnly(&v, "x", link->digits);
        vOnly(&v, "y", link->a);
        vDigits(&v, "z", A->digits & B->digits & ~link->digits & ~link->a);
        say(e, X_xy1, &v);
        say(e, X_xy2, &v);
        say(e, X_xy3, &v);
    } else if (t == 35) {
        const Fig *stem = findFig(figs, nfig, SUDOKU_FIG_STEM);
        int cell = stem->cells[0];
        int stemDigits[9], ns = 0;
        for (int d = 1; d <= 9; d++) if (e->cands[cell] & bit(d)) stemDigits[ns++] = d;
        keyCells(e, &cell, 1);
        vCell(&v, "cell", cell);
        vDigits(&v, "digits", e->cands[cell]);
        say(e, X_db1, &v);
        say(e, X_alsKey, NULL);
        const Fig *petals[64];
        byRole(groups, ng, petals);
        for (int i = 0; i < ng; i++) {
            const Fig *g = petals[i];
            reset(&v);
            vCell(&v, "cell", cell);
            if (g->a >= 0 && g->a < ns) vInt(&v, "d", stemDigits[g->a]);
            else vText(&v, "d", "undefined");
            groupName(name, i);
            vText(&v, "name", name);
            vCells(&v, "cells", g->cells, g->cellCount);
            vOnly(&v, "z", stem->digits);
            say(e, X_db2, &v);
        }
        reset(&v);
        vCell(&v, "cell", cell);
        vOnly(&v, "z", stem->digits);
        say(e, X_db3, &v);
    } else {
        const Fig *ordered[64];
        byRole(groups, ng, ordered);
        for (int i = 0; i < ng; i++) {
            groupName(name, i);
            alsLine(e, ordered[i], name);
        }
        say(e, X_alsKey, NULL);
        for (int i = 1; i < ng; i++) {
            reset(&v);
            groupName(name, i - 1);
            groupName(other, i);
            vText(&v, "a", name);
            vText(&v, "b", other);
            vOnly(&v, "x", ordered[i]->b);
            say(e, X_acLink, &v);
        }
        int z = 0;
        for (int i = 0; i < el.count; i++) z |= el.mask[i];
        reset(&v);
        groupName(name, 0);
        groupName(other, ng - 1);
        vText(&v, "a", name);
        vText(&v, "b", other);
        vDigits(&v, "z", z);
        say(e, X_acEnd, &v);
    }
    free(v.buf.p);
    removeLine(e, &el);
}

static void sueDeCoq(Explainer *e, const Sudoku *s, const Fig *figs, int nfig) {
    const Fig *line = findFig(figs, nfig, SUDOKU_FIG_LINE), *box = findFig(figs, nfig, SUDOKU_FIG_BOX);
    const int *inter = line->cells;
    int ni = line->b;
    const int *lineCells = line->cells + line->b;
    int nl = line->cellCount - line->b;
    const int *boxCells = box->cells + box->b;
    int nbx = box->cellCount - box->b;
    keyCells(e, line->cells, line->cellCount);
    keyCells(e, boxCells, nbx);
    int interDigits = 0, lineMask = 0, boxMask = 0;
    for (int i = 0; i < ni; i++) interDigits |= e->cands[inter[i]];
    for (int i = 0; i < nl; i++) lineMask |= e->cands[lineCells[i]];
    for (int i = 0; i < nbx; i++) boxMask |= e->cands[boxCells[i]];
    Vals v = {0};
    vCells(&v, "cells", inter, ni);
    vIn(e, &v, "inLine", line->a);
    vUnit(e, &v, "line", line->a);
    vIn(e, &v, "inBox", box->a);
    vUnit(e, &v, "box", box->a);
    vDigits(&v, "digits", interDigits);
    vCells(&v, "lineCells", lineCells, nl);
    vDigits(&v, "lineDigits", lineMask);
    vCells(&v, "boxCells", boxCells, nbx);
    vDigits(&v, "boxDigits", boxMask);
    vDigits(&v, "lineKeep", line->digits);
    vDigits(&v, "boxKeep", box->digits);
    say(e, X_sdc1, &v);
    say(e, X_sdc2, &v);
    say(e, X_sdc3, &v);
    say(e, X_sdc4, &v);
    free(v.buf.p);
    Elims el;
    el.count = 0;
    addFigElims(s, line, &el);
    addFigElims(s, box, &el);
    removeLine(e, &el);
}

static Sudoku *scratchFor(Explainer *e, const Ctx *ctx) {
    if (!e->scratch) {
        e->scratch = malloc(sizeof(Sudoku));
        sudoku_init(e->scratch, 0);
    }
    memcpy(e->scratch->lv, ctx->values, sizeof(e->scratch->lv));
    memcpy(e->scratch->lc, ctx->cands, sizeof(e->scratch->lc));
    return e->scratch;
}

static int reached(const Sudoku *s, int st) {
    return s->mark[st] == s->markValue;
}

static int narrate(Explainer *e, const Sudoku *s, const int *targets, int nt, const int *before, int write) {
    static int need[SUDOKU_STATES], order[SUDOKU_STATES], inNeed[SUDOKU_STATES], inOrder[SUDOKU_STATES];
    int nn = 0, no = 0;
    memset(inNeed, 0, sizeof(inNeed));
    memset(inOrder, 0, sizeof(inOrder));
    for (int i = 0; i < nt; i++) {
        int path[SUDOKU_STATES], np = 0;
        for (int x = targets[i]; x >= 0 && np < SUDOKU_STATES; x = s->parent[x]) path[np++] = x;
        for (int j = np - 1; j >= 0; j--) {
            if (inNeed[path[j]]) continue;
            inNeed[path[j]] = 1;
            need[nn++] = path[j];
        }
    }
    for (int k = 0; k < SUDOKU_STATES && no < nn; k++) {
        int st = s->queue[k];
        if (st >= 0 && st < SUDOKU_STATES && inNeed[st] && !inOrder[st]) {
            inOrder[st] = 1;
            order[no++] = st;
        }
    }
    for (int i = 0; i < nn; i++) {
        if (inOrder[need[i]]) continue;
        inOrder[need[i]] = 1;
        order[no++] = need[i];
    }
    int count = 0;
    for (int i = 0; i < no; i++) {
        int st = order[i];
        if (s->parent[st] < 0) continue;
        count++;
        if (write) linkLine(e, s, s->parent[st], st, before);
    }
    return count;
}

static void staticConflict(Explainer *e, const Sudoku *s, const int *before) {
    Vals v = {0};
    int targets[729], nt = 0;
    if (s->conflictState >= 0) {
        int st = s->conflictState;
        int other = st ^ 1;
        Node info = nodeInfo(s, st >> 1);
        narrate(e, s, &other, 1, before, 1);
        linkLine(e, s, s->parent[st], st, before);
        vNode(&v, "a", &info);
        vInt(&v, "d", info.d);
        say(e, X_conflictBoth, &v);
    } else if (s->conflictCell >= 0) {
        int q = s->conflictCell;
        for (int d = 1; d <= 9; d++) {
            int st = (q * 9 + d - 1) * 2;
            if ((before[q] & bit(d)) && reached(s, st)) targets[nt++] = st;
        }
        narrate(e, s, targets, nt, before, 1);
        vCell(&v, "cell", q);
        say(e, X_conflictCell, &v);
    } else if (s->conflictUnit >= 0) {
        int u = s->conflictUnit;
        for (int d = 1; d <= 9; d++) {
            if (!(s->conflictDigits & bit(d))) continue;
            for (int k = 0; k < 9; k++) {
                int c = UNITS[u][k];
                int st = (c * 9 + d - 1) * 2;
                if ((before[c] & bit(d)) && reached(s, st)) targets[nt++] = st;
            }
        }
        narrate(e, s, targets, nt, before, 1);
        vIn(e, &v, "inUnit", u);
        vUnit(e, &v, "unit", u);
        vDigits(&v, "digits", s->conflictDigits);
        say(e, X_conflictUnit, &v);
    }
    free(v.buf.p);
}

static int staticEnd(Explainer *e, const Sudoku *s, int q, int x, const int *before, int write) {
    int off = (q * 9 + x - 1) * 2;
    if (reached(s, off)) return narrate(e, s, &off, 1, before, write);
    for (int f = 1; f <= 9; f++) {
        if (!(before[q] & bit(f))) continue;
        int on = (q * 9 + f - 1) * 2 + 1;
        if (f != x && reached(s, on)) {
            int count = narrate(e, s, &on, 1, before, write);
            if (write) {
                Vals v = {0};
                vCell(&v, "a", q);
                vInt(&v, "d", f);
                vInt(&v, "e", x);
                sayArrow(e, X_factOffCell, &v);
                free(v.buf.p);
            }
            return count + 1;
        }
    }
    return 0;
}

static void cellDigit(Explainer *e, int key, int c, int d) {
    Vals v = {0};
    vCell(&v, "cell", c);
    vInt(&v, "d", d);
    say(e, key, &v);
    free(v.buf.p);
}

static void cellE(Explainer *e, int key, int c, int x, int arrow) {
    Vals v = {0};
    vCell(&v, "cell", c);
    vInt(&v, "e", x);
    if (arrow) sayArrow(e, key, &v);
    else say(e, key, &v);
    free(v.buf.p);
}

static void forcingStatic(Explainer *e, const Ctx *ctx, int t) {
    Sudoku *s = scratchFor(e, ctx);
    const int *before = ctx->cands;
    sudoku_prepare_links(s);
    Elims el;
    stepElims(ctx, &el);
    if (t == 37) {
        for (int i = 0; i < el.count; i++) {
            int c = el.cell[i];
            for (int d = 1; d <= 9; d++) {
                if (!(el.mask[i] & bit(d))) continue;
                if (sudoku_reach_consistent(s, c * 9 + d - 1)) continue;
                keyCells(e, &c, 1);
                cellDigit(e, X_tryOn, c, d);
                staticConflict(e, s, before);
                cellDigit(e, X_soNot, c, d);
            }
        }
        removeLine(e, &el);
        return;
    }
    int q = el.cell[0], x = only(el.mask[0]);
    int branchCell[81], branchDigit[81], nb = 0;
    Vals v = {0};
    if (t == 38) {
        for (int c = 0; c < 81 && !nb; c++) {
            if (popcount(before[c]) < 2) continue;
            int all = 1;
            for (int d = 1; d <= 9 && all; d++) {
                if (!(before[c] & bit(d))) continue;
                if (!(!sudoku_reach_consistent(s, c * 9 + d - 1) || staticEnd(e, s, q, x, before, 0))) all = 0;
            }
            if (all) {
                for (int d = 1; d <= 9; d++) {
                    if (!(before[c] & bit(d))) continue;
                    branchCell[nb] = c;
                    branchDigit[nb++] = d;
                }
                reset(&v);
                vCell(&v, "cell", c);
                vDigits(&v, "digits", before[c]);
                say(e, X_branchCell, &v);
            }
        }
    } else {
        for (int u = 0; u < 27 && !nb; u++) {
            for (int d = 1; d <= 9 && !nb; d++) {
                int cells[9], n = 0;
                for (int k = 0; k < 9; k++) if (before[UNITS[u][k]] & bit(d)) cells[n++] = UNITS[u][k];
                if (n < 2) continue;
                int all = 1;
                for (int i = 0; i < n && all; i++) {
                    if (!(!sudoku_reach_consistent(s, cells[i] * 9 + d - 1) || staticEnd(e, s, q, x, before, 0))) all = 0;
                }
                if (all) {
                    for (int i = 0; i < n; i++) {
                        branchCell[nb] = cells[i];
                        branchDigit[nb++] = d;
                    }
                    reset(&v);
                    vIn(e, &v, "inUnit", u);
                    vUnit(e, &v, "unit", u);
                    vInt(&v, "d", d);
                    vCells(&v, "cells", cells, n);
                    say(e, X_branchUnit, &v);
                }
            }
        }
    }
    for (int i = 0; i < nb; i++) {
        int c = branchCell[i], d = branchDigit[i];
        keyCells(e, &c, 1);
        if (!sudoku_reach_consistent(s, c * 9 + d - 1)) {
            cellDigit(e, X_branchIf, c, d);
            staticConflict(e, s, before);
            continue;
        }
        cellDigit(e, X_branchIf, c, d);
        staticEnd(e, s, q, x, before, 1);
    }
    free(v.buf.p);
    cellE(e, X_branchEnd, q, x, 0);
    removeLine(e, &el);
}

static void logLines(Explainer *e, const Sudoku *s, int from) {
    Vals v = {0};
    for (int k = from; k < s->logCount; k++) {
        int c = s->logCell[k], d = s->logDigit[k], why = s->logWhy[k];
        if (why == -2) continue;
        reset(&v);
        vCell(&v, "cell", c);
        vInt(&v, "d", d);
        if (why == -1) sayArrow(e, X_netNaked, &v);
        else if (why == -3) sayArrow(e, X_netNested, &v);
        else {
            vIn(e, &v, "inUnit", why);
            vUnit(e, &v, "unit", why);
            sayArrow(e, X_netHidden, &v);
        }
    }
    free(v.buf.p);
}

static void netConflict(Explainer *e, const Sudoku *s) {
    Vals v = {0};
    if (s->conflictCell >= 0) {
        vCell(&v, "cell", s->conflictCell);
        sayArrow(e, X_conflictCell, &v);
    } else if (s->conflictCell == -2) {
        vIn(e, &v, "inUnit", s->conflictUnit);
        vUnit(e, &v, "unit", s->conflictUnit);
        vDigits(&v, "digits", s->conflictDigits);
        sayArrow(e, X_conflictTwice, &v);
    } else if (s->conflictUnit >= 0) {
        vIn(e, &v, "inUnit", s->conflictUnit);
        vUnit(e, &v, "unit", s->conflictUnit);
        vDigits(&v, "digits", s->conflictDigits);
        sayArrow(e, X_conflictUnit, &v);
    } else {
        sayArrow(e, X_conflictAny, NULL);
    }
    free(v.buf.p);
}

static int tryNet(Sudoku *s, int level, int c, int d) {
    s->logging = 1;
    s->logLevel = level;
    s->logCount = 0;
    s->conflictCell = -1;
    s->conflictUnit = -1;
    int ok = sudoku_branch(s, level, -1, c, d);
    s->logging = 0;
    return ok;
}

static int netTarget(const Sudoku *s, int level, int q, int x) {
    int at = level * 81;
    return s->sv[at + q] ? s->sv[at + q] != x : !(s->sc[at + q] & bit(x));
}

static int contradiction(Explainer *e, Sudoku *s, int level, int c, int d) {
    if (tryNet(s, level, c, d)) return 0;
    keyCells(e, &c, 1);
    cellDigit(e, X_tryOn, c, d);
    logLines(e, s, 0);
    netConflict(e, s);
    cellDigit(e, X_soNot, c, d);
    return 1;
}

static int fits(Sudoku *s, const int *cells, const int *digits, int n, int q, int x) {
    for (int i = 0; i < n; i++) {
        if (!tryNet(s, 0, cells[i], digits[i])) continue;
        if (!netTarget(s, 0, q, x)) return 0;
    }
    return 1;
}

static void forcingNet(Explainer *e, const Ctx *ctx, int t) {
    Sudoku *s = scratchFor(e, ctx);
    const int *before = ctx->cands;
    Elims el;
    stepElims(ctx, &el);
    int level = 0;
    if (t == 41) {
        level = ctx->rating - SUDOKU_TECH_BASE[41] + 1;
        if (level < 1) level = 1;
    }
    int done = 0;
    for (int i = 0; i < el.count; i++) {
        for (int d = 1; d <= 9; d++) {
            if (!(el.mask[i] & bit(d))) continue;
            if (contradiction(e, s, level, el.cell[i], d)) done = 1;
        }
    }
    if (!done) {
        int q = el.cell[0], x = only(el.mask[0]);
        int cells[81], digits[81], nb = 0, found = 0;
        Vals v = {0};
        for (int c = 0; c < 81 && !found; c++) {
            int n = 0;
            for (int d = 1; d <= 9; d++) {
                if (!(before[c] & bit(d))) continue;
                cells[n] = c;
                digits[n++] = d;
            }
            if (n >= 2 && fits(s, cells, digits, n, q, x)) {
                found = 1;
                nb = n;
                reset(&v);
                vCell(&v, "cell", c);
                vDigits(&v, "digits", before[c]);
                say(e, X_branchCell, &v);
            }
        }
        for (int u = 0; u < 27 && !found; u++) {
            for (int d = 1; d <= 9 && !found; d++) {
                int n = 0;
                for (int k = 0; k < 9; k++) {
                    int c = UNITS[u][k];
                    if (!(before[c] & bit(d))) continue;
                    cells[n] = c;
                    digits[n++] = d;
                }
                if (n >= 2 && fits(s, cells, digits, n, q, x)) {
                    found = 1;
                    nb = n;
                    reset(&v);
                    vIn(e, &v, "inUnit", u);
                    vUnit(e, &v, "unit", u);
                    vInt(&v, "d", d);
                    vCells(&v, "cells", cells, n);
                    say(e, X_branchUnit, &v);
                }
            }
        }
        for (int i = 0; i < nb; i++) {
            int c = cells[i], d = digits[i];
            keyCells(e, &c, 1);
            if (!tryNet(s, 0, c, d)) {
                cellDigit(e, X_branchIf, c, d);
                logLines(e, s, 0);
                netConflict(e, s);
                continue;
            }
            cellDigit(e, X_branchIf, c, d);
            logLines(e, s, 0);
            cellE(e, X_netOut, q, x, 1);
        }
        cellE(e, X_branchEnd, q, x, 0);
        free(v.buf.p);
    }
    removeLine(e, &el);
}

static void part(Explainer *e, int start) {
    if (e->lineCount > start) push(e, "");
}

static int eliminationStep(Explainer *e, const Ctx *ctx) {
    int t = ctx->t;
    static Fig figs[SUDOKU_FIG_MAX];
    Sudoku *s = ctx->engine;
    int nfig = figuresOf(s, figs);
    int start = e->lineCount;
    if (t >= 37 && t <= 39) {
        forcingStatic(e, ctx, t);
        return 1;
    }
    if (t == 40 || t == 41) {
        forcingNet(e, ctx, t);
        return 1;
    }
    if (!nfig) return 0;
    if (t == 1 || t == 2 || t == 11 || t == 12) {
        for (int i = 0; i < nfig; i++) {
            part(e, start);
            if (figs[i].kind == SUDOKU_FIG_POINTING || figs[i].kind == SUDOKU_FIG_CLAIMING) locked(e, s, &figs[i]);
            else subset(e, s, &figs[i]);
        }
    } else if (t == 3 || t == 5 || t == 13 || (t >= 14 && t <= 16) || t >= 42) fish(e, s, &figs[0]);
    else if (t == 4 || t == 6) wing(e, s, &figs[0], t);
    else if (t == 7) skyscraper(e, s, &figs[0]);
    else if (t == 8) kite(e, s, &figs[0]);
    else if (t == 9) wWing(e, s, &figs[0]);
    else if (t == 10 || (t >= 20 && t <= 25)) rectangle(e, s, figs, nfig, t);
    else if (t == 17) emptyRectangle(e, s, &figs[0]);
    else if (t == 18) remotePair(e, s, &figs[0]);
    else if (t == 19) quad(e, s, &figs[0]);
    else if (t == 26) bug(e, s, &figs[0]);
    else if (t >= 27 && t <= 31) chain(e, s, &figs[0]);
    else if (t == 32) sueDeCoq(e, s, figs, nfig);
    else if (t >= 33 && t <= 36) als(e, s, figs, nfig, t);
    return e->lineCount > start;
}

static int explainStep(Explainer *e, const Ctx *ctx, ExplainSection *section) {
    memset(section->key, 0, sizeof(section->key));
    memset(section->area, 0, sizeof(section->area));
    e->key = section->key;
    e->area = section->area;
    e->cands = ctx->cands;
    int start = e->lineCount;
    int ok = 1;
    if (ctx->t == 0) {
        if (ctx->unit == 3) nakedSingle(e, ctx);
        else hiddenSingle(e, ctx);
    } else {
        ok = eliminationStep(e, ctx);
    }
    if (!ok) {
        while (e->lineCount > start) free(e->lines[--e->lineCount]);
        return 0;
    }
    section->first = start;
    section->count = e->lineCount - start;
    return 1;
}

static ExplainSection *addSection(Explainer *e) {
    if (e->sectionCount == e->sectionRoom) {
        e->sectionRoom = e->sectionRoom ? e->sectionRoom * 2 : 8;
        e->sections = realloc(e->sections, sizeof(ExplainSection) * (size_t)e->sectionRoom);
    }
    ExplainSection *section = &e->sections[e->sectionCount++];
    memset(section, 0, sizeof(*section));
    return section;
}

static void clearLines(Explainer *e) {
    for (int i = 0; i < e->lineCount; i++) free(e->lines[i]);
    e->lineCount = 0;
    e->sectionCount = 0;
}

int explain_hint(Explainer *e, const int *values, const int *givens) {
    clearLines(e);
    if (!e->block) return 0;
    if (!e->engine) {
        e->engine = malloc(sizeof(Sudoku));
        sudoku_init(e->engine, 0);
    }
    Sudoku *s = e->engine;
    s->tracing = 1;
    sudoku_load(s, values);
    memset(e->removedAt, 0, sizeof(e->removedAt));
    static int elimCell[729], elimDigit[729];
    int steps = 0, single = 0;
    while (!sudoku_complete(s) && !sudoku_stuck(s)) {
        int before[81];
        memcpy(before, s->lc, sizeof(before));
        int t = sudoku_step(s);
        if (t < 0) break;
        if (t == 0) {
            single = values[s->stepCell] == 0;
            break;
        }
        int n = 0;
        ExplainSection *section = addSection(e);
        section->tech = t;
        section->unit = -1;
        section->cell = -1;
        memcpy(section->cands, before, sizeof(before));
        for (int c = 0; c < 81; c++) {
            if (s->lv[c]) continue;
            section->elim[c] = before[c] & ~s->lc[c];
            for (int d = 1; d <= 9; d++) {
                if (!(section->elim[c] & bit(d))) continue;
                elimCell[n] = c;
                elimDigit[n++] = d;
            }
        }
        steps++;
        Ctx ctx = {t, s, s->stepUnit, -1, 0, values, before, elimCell, elimDigit, n, e->removedAt, s->stepRating};
        if (!explainStep(e, &ctx, section)) {
            s->tracing = 0;
            clearLines(e);
            return 0;
        }
        for (int i = 0; i < n; i++) if (!e->removedAt[elimCell[i] * 9 + elimDigit[i] - 1]) e->removedAt[elimCell[i] * 9 + elimDigit[i] - 1] = steps;
    }
    s->tracing = 0;
    if (!single || !sudoku_hint(s, values, givens)) {
        clearLines(e);
        return 0;
    }
    ExplainSection *section = addSection(e);
    section->tech = 0;
    section->unit = s->stepUnit;
    section->cell = s->stepCell;
    section->digit = s->stepDigit;
    memcpy(section->cands, s->hintBefore, sizeof(section->cands));
    memcpy(section->elim, s->hintCross, sizeof(section->elim));
    Ctx ctx = {0, s, s->stepUnit, s->stepCell, s->stepDigit, values, s->hintBefore, elimCell, elimDigit, 0, e->removedAt, 0};
    if (!explainStep(e, &ctx, section)) {
        clearLines(e);
        return 0;
    }
    return e->sectionCount;
}

int explain_language(Explainer *e, const char *raw, size_t length, const char *code) {
    const char *at = NULL;
    for (int pass = 0; pass < 2 && !at; pass++) {
        const char *want = pass ? "en" : code;
        size_t n = strlen(want);
        for (size_t i = 0; i + n + 2 <= length; i++) {
            if (raw[i] == 0x1e && memcmp(raw + i + 1, want, n) == 0 && raw[i + 1 + n] == '\n') {
                at = raw + i + n + 2;
                break;
            }
        }
    }
    if (!at) return 0;
    const char *stop = at;
    int lines = 0;
    while (stop < raw + length && lines < EXPLAIN_KEYS) {
        if (*stop == '\n') lines++;
        stop++;
    }
    if (lines < EXPLAIN_KEYS) return 0;
    free(e->block);
    size_t size = (size_t)(stop - at);
    e->block = malloc(size + 1);
    memcpy(e->block, at, size);
    e->block[size] = 0;
    char *p = e->block;
    for (int k = 0; k < EXPLAIN_KEYS; k++) {
        e->x[k] = p;
        while (*p && *p != '\n') p++;
        if (*p) *p++ = 0;
    }
    e->capCount = 0;
    char *c = (char *)e->x[X_caps];
    while (*c && e->capCount < 64) {
        int len = 0;
        unsigned ch = decode((const unsigned char *)c, &len);
        if (!len) break;
        c += len;
        if (*c != 0x1f) break;
        *c++ = 0;
        char *to = c;
        while (*c && *c != 0x1f) c++;
        if (*c != 0x1f) break;
        *c++ = 0;
        e->capFrom[e->capCount] = ch;
        e->capTo[e->capCount] = to;
        e->capCount++;
    }
    return 1;
}

void explain_free(Explainer *e) {
    clearLines(e);
    free(e->lines);
    free(e->sections);
    free(e->block);
    free(e->engine);
    free(e->scratch);
    memset(e, 0, sizeof(*e));
}
