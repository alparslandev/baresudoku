#include "Game.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void game_init(Game *g) {
    memset(g, 0, sizeof(*g));
    g->showErrors = 1;
    g->selected = GAME_NONE;
    g->recent = GAME_NONE;
    g->brush = GAME_NONE;
    g->hintCell = GAME_NONE;
    game_set_shape(g, NULL);
}

void game_set_shape(Game *g, const VariantShape *shape) {
    g->size = shape == NULL ? 81 : shape->size;
    g->n = shape == NULL ? 9 : shape->n;
    g->all = shape == NULL ? SUDOKU_ALL : shape->all;
    g->shaped = shape != NULL;
    if (shape == NULL) return;
    for (int c = 0; c < shape->size; c++) {
        g->peerCount[c] = shape->peerCount[c];
        for (int k = 0; k < shape->peerCount[c]; k++) g->peers[c][k] = shape->peerCells[c * VARIANT_MAX_PEERS + k];
    }
}

static const int *peersOf(const Game *g, int cell, int *count) {
    if (!g->shaped) {
        *count = 20;
        return SUDOKU_PEERS[cell];
    }
    *count = g->peerCount[cell];
    return g->peers[cell];
}

int game_candidates(const Game *g, int cell) {
    int count;
    const int *peers = peersOf(g, cell, &count);
    int used = 0;
    for (int k = 0; k < count; k++) if (g->value[peers[k]] != 0) used |= sudoku_bit(g->value[peers[k]]);
    return g->all & ~used;
}

int game_sees(const Game *g, int a, int b) {
    int count;
    const int *peers = peersOf(g, a, &count);
    for (int k = 0; k < count; k++) if (peers[k] == b) return 1;
    return 0;
}

void game_free(Game *g) {
    free(g->hist);
    free(g->recStart);
    free(g->redo);
    free(g->redoStart);
    g->hist = NULL;
    g->recStart = NULL;
    g->redo = NULL;
    g->redoStart = NULL;
    g->histLen = g->histCap = g->histCount = g->recCap = 0;
    g->redoLen = g->redoCap = g->redoCount = g->redoRecCap = 0;
}

static void clearRedo(Game *g) {
    g->redoLen = 0;
    g->redoCount = 0;
}

static void clearHistory(Game *g) {
    g->histLen = 0;
    g->histCount = 0;
    g->recordLength = 0;
    clearRedo(g);
}

void game_restart(Game *g) {
    memcpy(g->value, g->given, sizeof(g->value));
    memset(g->notes, 0, sizeof(g->notes));
    memset(g->corner, 0, sizeof(g->corner));
    memset(g->color, 0, sizeof(g->color));
    clearHistory(g);
    g->solved = 0;
    g->mistakes = 0;
    g->slips = 0;
    g->noteMode = 0;
    g->cornerMode = 0;
    g->selected = GAME_NONE;
    g->sticky = 0;
    g->recent = GAME_NONE;
    g->brush = GAME_NONE;
    g->elapsed = 0;
    g->running = 0;
    g->hintKind = HINT_NONE;
}

void game_start(Game *g, const int *puzzle, const int *full, int level) {
    memset(g->given, 0, sizeof(g->given));
    memset(g->solution, 0, sizeof(g->solution));
    memcpy(g->given, puzzle, sizeof(int) * (size_t)g->size);
    memcpy(g->solution, full, sizeof(int) * (size_t)g->size);
    g->level = level;
    g->rating = 0;
    g->assisted = 0;
    g->active = 1;
    game_restart(g);
}

int game_lost(const Game *g) {
    return g->limited && g->mistakes >= GAME_MISTAKES;
}

int game_over(const Game *g) {
    return g->solved || game_lost(g);
}

int game_can_edit(const Game *g) {
    return g->active && !game_over(g) && g->selected >= 0 && g->given[g->selected] == 0 && !game_settled(g, g->selected);
}

void game_select(Game *g, int cell) {
    if (g->sticky == 0 && g->brush == GAME_NONE) g->selected = cell;
}

static void touch(Game *g, int cell) {
    for (int i = 0; i < g->recordLength; i += 4) if (g->record[i] == cell) return;
    g->record[g->recordLength++] = cell;
    g->record[g->recordLength++] = g->value[cell];
    g->record[g->recordLength++] = g->notes[cell];
    g->record[g->recordLength++] = g->corner[cell];
}

static void pushOnto(int **data, int *len, int *cap, int **start, int *count, int *startCap, const int *values, int n) {
    if (*count + 1 >= *startCap) {
        *startCap = *startCap ? *startCap * 2 : 64;
        *start = realloc(*start, sizeof(int) * (size_t)(*startCap + 1));
    }
    if (*len + n > *cap) {
        while (*len + n > *cap) *cap = *cap ? *cap * 2 : 1024;
        *data = realloc(*data, sizeof(int) * (size_t)*cap);
    }
    (*start)[*count] = *len;
    memcpy(*data + *len, values, sizeof(int) * (size_t)n);
    *len += n;
    (*count)++;
}

static void pushRecord(Game *g, const int *values, int n) {
    pushOnto(&g->hist, &g->histLen, &g->histCap, &g->recStart, &g->histCount, &g->recCap, values, n);
}

static void pushRedo(Game *g, const int *values, int n) {
    pushOnto(&g->redo, &g->redoLen, &g->redoCap, &g->redoStart, &g->redoCount, &g->redoRecCap, values, n);
}

static int commit(Game *g) {
    if (g->recordLength == 0) return 0;
    pushRecord(g, g->record, g->recordLength);
    g->recordLength = 0;
    clearRedo(g);
    return 1;
}

static void checkSolved(Game *g) {
    for (int i = 0; i < g->size; i++) if (g->value[i] != g->solution[i]) return;
    g->solved = 1;
    g->selected = GAME_NONE;
}

int game_remaining(const Game *g, int d) {
    int left = g->n;
    for (int i = 0; i < g->size; i++) if (g->value[i] == d) left--;
    return left;
}

static const int *entryOf(const Game *g, int cell, int fromEmpty, int *length) {
    for (int k = g->histCount - 1; k >= 0; k--) {
        const int *r = g->hist + g->recStart[k];
        if (r[0] != cell || (fromEmpty && r[1] != 0)) continue;
        *length = (k + 1 < g->histCount ? g->recStart[k + 1] : g->histLen) - g->recStart[k];
        return r;
    }
    return NULL;
}

static void lift(Game *g, int c) {
    int b = sudoku_bit(g->value[c]);
    int n = 0;
    const int *r = entryOf(g, c, 0, &n);
    g->value[c] = 0;
    for (int i = 4; i < n; i += 4) {
        int p = r[i];
        int notes = r[i + 2] & b & ~g->notes[p];
        int corner = r[i + 3] & b & ~g->corner[p];
        if ((notes | corner) == 0 || g->value[p] != 0 || (game_candidates(g, p) & b) == 0) continue;
        touch(g, p);
        g->notes[p] |= notes;
        g->corner[p] |= corner;
    }
    const int *own = entryOf(g, c, 1, &n);
    if (own) {
        int open = game_candidates(g, c);
        g->notes[c] = own[2] & open;
        g->corner[c] = own[3] & open;
    }
}

int game_enter(Game *g, int d) {
    if (!game_can_edit(g)) return 0;
    int c = g->selected;
    if (g->noteMode) {
        if (g->value[c] != 0) return 0;
        touch(g, c);
        if (g->cornerMode) g->corner[c] ^= sudoku_bit(d);
        else g->notes[c] ^= sudoku_bit(d);
        return commit(g);
    }
    touch(g, c);
    int was = g->value[c];
    if (was != 0) lift(g, c);
    if (was == d) return commit(g);
    g->value[c] = d;
    if (d != g->solution[c]) {
        g->slips++;
        if (g->limited) g->mistakes++;
    }
    g->notes[c] = 0;
    g->corner[c] = 0;
    int b = sudoku_bit(d);
    int count;
    const int *peers = peersOf(g, c, &count);
    for (int k = 0; k < count; k++) {
        int p = peers[k];
        if (((g->notes[p] | g->corner[p]) & b) != 0) {
            touch(g, p);
            g->notes[p] &= ~b;
            g->corner[p] &= ~b;
        }
    }
    commit(g);
    checkSolved(g);
    if (game_lost(g)) g->selected = GAME_NONE;
    if (g->sticky != 0 && (game_over(g) || game_remaining(g, g->sticky) <= 0)) g->sticky = 0;
    return 1;
}

int game_key(Game *g, int d) {
    if (d < 1 || d > g->n) return 0;
    if (g->sticky != 0) {
        g->sticky = g->sticky == d || game_remaining(g, d) <= 0 ? 0 : d;
        return 0;
    }
    if (g->selected != GAME_NONE) {
        if (game_can_edit(g) && (g->noteMode ? g->value[g->selected] == 0 : g->value[g->selected] != d)) return game_enter(g, d);
        if (!g->active || game_over(g) || (g->value[g->selected] != d && !game_settled(g, g->selected))) return 0;
        g->selected = GAME_NONE;
    }
    g->sticky = game_remaining(g, d) <= 0 ? 0 : d;
    return 0;
}

int game_tap(Game *g, int cell) {
    if (!g->active || game_over(g)) return 0;
    if (g->brush != GAME_NONE) {
        g->color[cell] = g->color[cell] == g->brush ? 0 : g->brush;
        clearRedo(g);
        return 1;
    }
    if (g->sticky == 0) {
        g->selected = cell == g->selected ? GAME_NONE : cell;
        return 0;
    }
    int v = g->value[cell];
    if (v != 0 && (g->noteMode || !game_wrong(g, cell))) {
        if (game_remaining(g, v) > 0) g->sticky = v;
        return 0;
    }
    g->selected = cell;
    int changed = game_enter(g, g->sticky);
    g->selected = GAME_NONE;
    g->recent = cell;
    return changed;
}

int game_erase(Game *g) {
    if (g->selected == GAME_NONE && g->sticky != 0 && g->recent != GAME_NONE) {
        g->selected = g->recent;
        int changed = game_erase(g);
        g->selected = GAME_NONE;
        return changed;
    }
    if (g->selected == GAME_NONE && g->sticky == 0) return game_clear_notes(g);
    if (!game_can_edit(g) || (g->value[g->selected] == 0 && g->notes[g->selected] == 0 && g->corner[g->selected] == 0)) return 0;
    touch(g, g->selected);
    if (g->value[g->selected] != 0) lift(g, g->selected);
    else {
        g->notes[g->selected] = 0;
        g->corner[g->selected] = 0;
    }
    return commit(g);
}

void game_cycle_notes(Game *g) {
    if (!g->noteMode) g->noteMode = 1;
    else if (!g->cornerMode) g->cornerMode = 1;
    else {
        g->noteMode = 0;
        g->cornerMode = 0;
    }
}

int game_paint(Game *g, int k) {
    if (!g->active || game_over(g)) return 0;
    if (g->selected < 0) {
        g->brush = g->brush == k ? GAME_NONE : k;
        return 0;
    }
    g->color[g->selected] = g->color[g->selected] == k ? 0 : k;
    clearRedo(g);
    return 1;
}

int game_conflict(const Game *g, int cell) {
    int v = g->value[cell];
    if (v == 0) return 0;
    int count;
    const int *peers = peersOf(g, cell, &count);
    for (int k = 0; k < count; k++) if (g->value[peers[k]] == v) return 1;
    return 0;
}

int game_settled(const Game *g, int cell) {
    return (g->showErrors || g->limited) && g->given[cell] == 0 && g->value[cell] != 0 && g->value[cell] == g->solution[cell];
}

int game_wrong(const Game *g, int cell) {
    return (g->showErrors || g->limited) && g->given[cell] == 0 && g->value[cell] != 0 && g->value[cell] != g->solution[cell];
}

void game_resume(Game *g, int64_t now) {
    if (g->active && !game_over(g) && !g->running) {
        g->running = 1;
        g->runningSince = now;
    }
}

void game_pause(Game *g, int64_t now) {
    if (g->running) {
        g->elapsed += now - g->runningSince;
        g->running = 0;
    }
}

int64_t game_time(const Game *g, int64_t now) {
    return g->elapsed + (g->running ? now - g->runningSince : 0);
}

static int isSweep(const int *r, int n) {
    return n >= 8 && r[0] == r[n - 4];
}

static int hidesNotes(const int *r, int n) {
    for (int i = 0; i < n; i += 4) if (r[i + 2] == 0) return 0;
    return 1;
}

static const int *lastSweep(const Game *g, int *length) {
    for (int k = g->histCount - 1; k >= 0; k--) {
        const int *r = g->hist + g->recStart[k];
        *length = (k + 1 < g->histCount ? g->recStart[k + 1] : g->histLen) - g->recStart[k];
        if (isSweep(r, *length)) return r;
    }
    return NULL;
}

static int commitSweep(Game *g) {
    if (g->recordLength == 0) return 0;
    for (int i = 0; i < 4; i++) g->record[g->recordLength++] = g->record[i];
    return commit(g);
}

static void snapshot(const Game *g, const int *r, int n, int *out) {
    for (int i = 0; i < n; i += 4) {
        out[i] = r[i];
        out[i + 1] = g->value[r[i]];
        out[i + 2] = g->notes[r[i]];
        out[i + 3] = g->corner[r[i]];
    }
}

static void apply(Game *g, const int *r, int n) {
    for (int i = 0; i < n; i += 4) {
        g->value[r[i]] = r[i + 1];
        g->notes[r[i]] = r[i + 2];
        g->corner[r[i]] = r[i + 3];
    }
}

int game_undo(Game *g) {
    if (!g->active || game_over(g) || g->histCount == 0) return 0;
    int start = g->recStart[g->histCount - 1];
    const int *r = g->hist + start;
    int n = g->histLen - start;
    int after[328];
    snapshot(g, r, n, after);
    pushRedo(g, after, n);
    apply(g, r, n);
    if (isSweep(r, n)) {
        g->noteMode = hidesNotes(r, n);
        g->cornerMode = 0;
    }
    if (g->sticky == 0 && g->brush == GAME_NONE) g->selected = r[0];
    g->histLen = start;
    g->histCount--;
    return 1;
}

int game_can_redo(const Game *g) {
    return g->active && !game_over(g) && g->redoCount > 0;
}

int game_redo(Game *g) {
    if (!game_can_redo(g)) return 0;
    int start = g->redoStart[g->redoCount - 1];
    const int *r = g->redo + start;
    int n = g->redoLen - start;
    int before[328];
    snapshot(g, r, n, before);
    pushRecord(g, before, n);
    apply(g, r, n);
    if (isSweep(r, n)) {
        g->noteMode = hidesNotes(r, n);
        g->cornerMode = 0;
    }
    if (g->sticky == 0 && g->brush == GAME_NONE) g->selected = r[0];
    g->redoLen = start;
    g->redoCount--;
    checkSolved(g);
    if (g->sticky != 0 && (game_over(g) || game_remaining(g, g->sticky) <= 0)) g->sticky = 0;
    return 1;
}

int game_finishable(const Game *g) {
    if (!g->active || game_over(g) || g->n < 4) return 0;
    int empty = 0;
    for (int i = 0; i < g->size; i++) {
        if (g->value[i] != 0) {
            if (g->value[i] != g->solution[i]) return 0;
            continue;
        }
        if (game_candidates(g, i) != sudoku_bit(g->solution[i])) return 0;
        empty++;
    }
    return empty > 0;
}

int game_finish(Game *g) {
    if (!game_finishable(g)) return 0;
    for (int i = 0; i < g->size; i++) {
        if (g->value[i] != 0) continue;
        touch(g, i);
        g->value[i] = g->solution[i];
        g->notes[i] = 0;
        g->corner[i] = 0;
    }
    commit(g);
    g->sticky = 0;
    g->brush = GAME_NONE;
    g->hintKind = HINT_NONE;
    checkSolved(g);
    return 1;
}

static int lacksNotes(const Game *g) {
    for (int i = 0; i < g->size; i++) if (g->value[i] == 0 && g->notes[i] == 0 && game_candidates(g, i) != 0) return 1;
    return 0;
}

static void showNotes(Game *g) {
    int n = 0;
    const int *sweep = lastSweep(g, &n);
    int hidden = sweep && hidesNotes(sweep, n);
    int kept[81] = {0};
    for (int i = 0; hidden && i < n; i += 4) kept[sweep[i]] = sweep[i + 2];
    for (int i = 0; i < g->size; i++) {
        if (g->value[i] != 0) continue;
        int open = game_candidates(g, i);
        int m = !sweep ? open : hidden ? (g->notes[i] | kept[i]) & open : g->notes[i];
        if (m == 0) m = open;
        if (g->notes[i] == m) continue;
        touch(g, i);
        g->notes[i] = m;
    }
}

static void hideNotes(Game *g) {
    for (int i = 0; i < g->size; i++) {
        if (g->value[i] != 0 || g->notes[i] == 0) continue;
        touch(g, i);
        g->notes[i] = 0;
    }
}

int game_clear_notes(Game *g) {
    if (!g->active || game_over(g)) return 0;
    for (int i = 0; i < 81; i++) {
        if (g->value[i] != 0 || (g->notes[i] == 0 && g->corner[i] == 0)) continue;
        touch(g, i);
        g->notes[i] = 0;
        g->corner[i] = 0;
    }
    return commitSweep(g);
}

int game_fill_notes(Game *g) {
    if (!g->active || game_over(g)) return 0;
    int show = lacksNotes(g);
    if (show) showNotes(g);
    else hideNotes(g);
    if (!commitSweep(g)) return 0;
    g->noteMode = show;
    g->cornerMode = 0;
    return 1;
}

int game_hint_active(const Game *g) {
    return g->hintKind != HINT_NONE && g->active && !game_over(g) && g->histCount == g->hintMoves && g->selected == g->hintCell;
}

static int unitHas(const int *cells, int count, int cell) {
    for (int k = 0; k < count; k++) if (cells[k] == cell) return 1;
    return 0;
}

int game_lit(const Game *g, const VariantShape *shape, int cell) {
    int sel = g->selected;
    if (sel < 0) return 0;
    int unit = g->hintUnit;
    if (g->hintKind != HINT_PLACE || !game_hint_active(g) || unit == VARIANT_UNIT_NAKED || unit == VARIANT_UNIT_REVEAL) return game_sees(g, sel, cell);
    if (!shape) {
        for (int u = unit * 9; u < unit * 9 + 9; u++) {
            if (unitHas(SUDOKU_UNITS[u], 9, sel) && unitHas(SUDOKU_UNITS[u], 9, cell)) return 1;
        }
        return 0;
    }
    for (int u = 0; u < shape->unitCount; u++) {
        const int *cells = shape->unitCells + u * 9;
        if (shape->unitType[u] == unit && unitHas(cells, shape->n, sel) && unitHas(cells, shape->n, cell)) return 1;
    }
    return 0;
}

#define HINT_ASK (-1)

static int hintBeforeSolver(Game *g) {
    if (!g->active || game_over(g)) return 0;
    g->sticky = 0;
    g->brush = GAME_NONE;
    if (game_hint_active(g) && g->hintKind == HINT_PLACE && g->value[g->hintCell] == 0) {
        g->noteMode = 0;
        g->cornerMode = 0;
        g->hintKind = HINT_NONE;
        return game_enter(g, g->hintDigit);
    }
    g->hintKind = HINT_NONE;
    for (int i = 0; i < g->size; i++) {
        if (g->given[i] == 0 && g->value[i] != 0 && g->value[i] != g->solution[i]) {
            g->hintKind = HINT_WRONG;
            g->hintCell = i;
            g->selected = i;
            g->hintMoves = g->histCount;
            return 1;
        }
    }
    return HINT_ASK;
}

static int showHint(Game *g, int cell, int digit, int tech, int unit, const int *cross) {
    g->hintKind = HINT_PLACE;
    for (int i = 0; i < 81; i++) g->hintCross[i] = cross ? cross[i] : 0;
    g->hintCell = cell;
    g->hintDigit = digit;
    g->hintTech = tech;
    g->hintUnit = unit;
    g->selected = g->hintCell;
    g->hintMoves = g->histCount;
    return 1;
}

static int aided(Game *g, int done) {
    if (done) g->assisted = 1;
    return done;
}

int game_hint(Game *g, Sudoku *engine) {
    int done = hintBeforeSolver(g);
    if (done != HINT_ASK) return aided(g, done);
    return aided(g, sudoku_hint(engine, g->value, g->given) && showHint(g, engine->stepCell, engine->stepDigit, engine->hintTech, engine->stepUnit, engine->hintCross));
}

int game_hint_variant(Game *g, Variant *v) {
    int done = hintBeforeSolver(g);
    if (done != HINT_ASK) return aided(g, done);
    return aided(g, variant_hint(v, g->value, g->given) && showHint(g, v->stepCell, v->stepDigit, v->hintTech, v->stepUnit, NULL));
}

static void appendDigits(char **p, const int *a, int size) {
    for (int i = 0; i < size; i++) *(*p)++ = (char)('0' + a[i]);
}

static void appendMasks(char **p, const int *masks, int size) {
    for (int i = 0; i < size; i++) {
        int m = masks[i];
        *(*p)++ = (char)('0' + (m >> 6));
        *(*p)++ = (char)('0' + ((m >> 3) & 7));
        *(*p)++ = (char)('0' + (m & 7));
    }
}

char *game_encode(const Game *g, int64_t now) {
    size_t cap = 1200 + (size_t)g->histLen * 5 + (size_t)g->histCount * 2;
    char *out = malloc(cap);
    char *p = out;
    p += sprintf(p, "%d|%d|%d|%d|%d|%d|%lld|", g->active ? 1 : 0, g->level, g->solved ? 1 : 0,
        g->showErrors ? 1 : 0, g->noteMode ? 1 : 0, g->selected, (long long)game_time(g, now));
    appendDigits(&p, g->given, g->size);
    *p++ = '|';
    appendDigits(&p, g->solution, g->size);
    *p++ = '|';
    appendDigits(&p, g->value, g->size);
    *p++ = '|';
    appendMasks(&p, g->notes, g->size);
    p += sprintf(p, "|%d", g->histCount);
    for (int r = 0; r < g->histCount; r++) {
        int start = g->recStart[r];
        int end = r + 1 < g->histCount ? g->recStart[r + 1] : g->histLen;
        *p++ = '|';
        for (int i = start; i < end; i++) {
            if (i > start) *p++ = ',';
            p += sprintf(p, "%d", g->hist[i]);
        }
    }
    *p++ = '|';
    appendMasks(&p, g->corner, g->size);
    *p++ = '|';
    appendDigits(&p, g->color, g->size);
    p += sprintf(p, "|%d|%d|%d|%d|%d", g->cornerMode ? 1 : 0, g->limited ? 1 : 0, g->mistakes, g->assisted ? 1 : 0, g->slips);
    *p = 0;
    return out;
}

static int readMasks(const Game *g, const char *s, int *masks) {
    if (strlen(s) != (size_t)g->size * 3) return 0;
    memset(masks, 0, sizeof(int) * 81);
    for (int i = 0; i < g->size; i++) {
        int m = 0;
        for (int k = 0; k < 3; k++) {
            int o = s[i * 3 + k] - '0';
            if (o < 0 || o > 7) return 0;
            m = (m << 3) | o;
        }
        masks[i] = m & g->all;
    }
    return 1;
}

static int parseInt(const char *s, int *out) {
    if (*s == 0) return 0;
    char *end;
    long v = strtol(s, &end, 10);
    if (*end != 0 || v < -1000000 || v > 1000000) return 0;
    *out = (int)v;
    return 1;
}

static int readDigits(const Game *g, const char *s, int *a) {
    if (strlen(s) != (size_t)g->size) return 0;
    memset(a, 0, sizeof(int) * 81);
    for (int i = 0; i < g->size; i++) {
        int v = s[i] - '0';
        if (v < 0 || v > 9) return 0;
        a[i] = v;
    }
    return 1;
}

int game_decode(Game *g, const char *text) {
    g->active = 0;
    if (text == NULL) return 0;
    char *copy = strdup(text);
    int fieldCount = 1;
    for (const char *c = text; *c; c++) if (*c == '|') fieldCount++;
    char **f = malloc(sizeof(char *) * (size_t)fieldCount);
    char *cursor = copy;
    int n = 0;
    char *tok;
    while ((tok = strsep(&cursor, "|")) != NULL) f[n++] = tok;
    int ok = 0;
    int lvl = 0, sel = 0, count = 0, lapses = 0, slips = 0;
    long long time = 0;
    if (n < 12) goto done;
    int stated = -1;
    int counted = parseInt(f[11], &stated) && stated >= 0 && n == 19 + stated;
    int tagged = counted || (parseInt(f[11], &stated) && stated >= 0 && n == 18 + stated);
    g->showErrors = strcmp(f[3], "1") == 0;
    g->limited = n >= 17 && strcmp(f[n - (counted ? 4 : tagged ? 3 : 2)], "1") == 0;
    if (strcmp(f[0], "1") != 0) {
        ok = 1;
        goto done;
    }
    if (!parseInt(f[1], &lvl) || !parseInt(f[5], &sel)) goto done;
    {
        char *end;
        time = strtoll(f[6], &end, 10);
        if (*f[6] == 0 || *end != 0) goto done;
    }
    if (lvl < 0 || lvl >= SUDOKU_LEVELS || sel < GAME_NONE || sel >= g->size || time < 0) goto done;
    if (!readDigits(g, f[7], g->given) || !readDigits(g, f[8], g->solution) || !readDigits(g, f[9], g->value)) goto done;
    if (!readMasks(g, f[10], g->notes)) goto done;
    if (!parseInt(f[11], &count) || count < 0) goto done;
    int lives = n == 17 + count || tagged;
    int extended = n == 15 + count || lives;
    if (!extended && n != 12 + count) goto done;
    int width = extended ? 4 : 3;
    clearHistory(g);
    for (int k = 0; k < count; k++) {
        int values[328];
        int quads[328];
        int len = 0;
        char *rec = f[12 + k];
        char *part;
        while ((part = strsep(&rec, ",")) != NULL) {
            int v;
            if (len >= 328 || !parseInt(part, &v)) goto done;
            values[len++] = v;
        }
        if (len == 0 || len % width != 0) goto done;
        int qlen = 0;
        for (int i = 0; i < len; i += width) {
            int cornerMask = extended ? values[i + 3] : 0;
            if (values[i] < 0 || values[i] >= g->size || values[i + 1] < 0 || values[i + 1] > g->n || values[i + 2] < 0 || values[i + 2] > g->all || cornerMask < 0 || cornerMask > g->all || qlen + 4 > 328) goto done;
            quads[qlen++] = values[i];
            quads[qlen++] = values[i + 1];
            quads[qlen++] = values[i + 2];
            quads[qlen++] = cornerMask;
        }
        pushRecord(g, quads, qlen);
    }
    memset(g->corner, 0, sizeof(g->corner));
    memset(g->color, 0, sizeof(g->color));
    g->cornerMode = 0;
    if (extended) {
        if (!readMasks(g, f[12 + count], g->corner) || !readDigits(g, f[13 + count], g->color)) goto done;
        for (int i = 0; i < g->size; i++) if (g->color[i] > GAME_COLORS) goto done;
        g->cornerMode = strcmp(f[14 + count], "1") == 0;
    }
    if (lives && (!parseInt(f[16 + count], &lapses) || lapses < 0)) goto done;
    slips = lapses;
    if (counted && (!parseInt(f[18 + count], &slips) || slips < 0)) goto done;
    g->recordLength = 0;
    g->level = lvl;
    g->rating = 0;
    g->solved = strcmp(f[2], "1") == 0;
    g->mistakes = lapses;
    g->slips = slips;
    g->assisted = tagged && strcmp(f[17 + count], "1") == 0;
    g->noteMode = strcmp(f[4], "1") == 0;
    g->cornerMode = g->noteMode && g->cornerMode;
    g->selected = sel;
    g->sticky = 0;
    g->brush = GAME_NONE;
    g->elapsed = time;
    g->running = 0;
    g->hintKind = HINT_NONE;
    g->active = 1;
    ok = 1;
done:
    if (!ok) {
        g->active = 0;
        clearHistory(g);
    }
    free(f);
    free(copy);
    return ok;
}

int game_half(const char *text, int level, const VariantShape *shape) {
    if (text == NULL || *text == 0) return 0;
    Game *probe = malloc(sizeof(Game));
    game_init(probe);
    game_set_shape(probe, shape);
    int ok = game_decode(probe, text) && probe->active && !game_over(probe) && probe->level == level;
    game_free(probe);
    free(probe);
    return ok;
}

int game_load_half(Game *g, const char *text, int level, const VariantShape *shape) {
    if (!game_half(text, level, shape)) return 0;
    game_set_shape(g, shape);
    int showErrors = g->showErrors, limited = g->limited;
    int ok = game_decode(g, text);
    g->showErrors = showErrors;
    g->limited = limited;
    return ok;
}
