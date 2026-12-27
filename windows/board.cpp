#include "app.h"
extern "C" {
#include "Explain.h"
}

bool explainable() {
    return game.active && !game_over(&game) && game_hint_active(&game) && game.hintKind == HINT_PLACE && !variant;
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
    const ExplainSection *marks = whySection();
    for (int i = 0; i < game.size; i++) {
        int row = i / n, col = i % n;
        uint32_t color = 0;
        if (marks) {
            if (i == marks->cell) color = cSelected;
            else if (marks->key[i]) color = cSame;
            else if (marks->area[i]) color = cUnit;
        } else if (game.color[i] != 0) color = palette[game.color[i]];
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
        } else if (marks) {
            for (int d = 1; d <= n; d++) {
                int b = sudoku_bit(d);
                if (((marks->cands[i] | marks->elim[i]) & b) == 0) continue;
                float nx = x0 + noteL + ((d - 1) % 3 + 0.5f) * noteW / 3;
                float ny = y0 + noteT + ((d - 1) / 3 + 0.5f) * noteH / noteRows;
                if (marks->elim[i] & b) drawCrossed(d, nx, ny, noteSize);
                else drawText(DIGITS[d], nx, ny, noteSize, i == marks->cell ? cEntered : cNote, i == marks->cell ? 1 : 0);
            }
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
        float width = boardSize * (thick ? 0.06f : 0.02f) * 9 / (n < 6 ? 36 : n * n);
        uint32_t color = thick ? cThick : cLine;
        for (int k = 0; k <= n; k++) {
            float p = k * cell;
            if ((k % boxH == 0) == thick) strokeLine(boardX, boardY + p, boardX + boardSize, boardY + p, color, width);
            if ((k % boxW == 0) == thick) strokeLine(boardX + p, boardY, boardX + p, boardY + boardSize, color, width);
        }
    }
    if (sel >= 0 && !marks && (highContrast || game.color[sel] != 0)) {
        float w = fminf(cell, boardSize / 6) * 0.08f;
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

int rowAction() {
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

void paintAll() {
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
    if (!generating && whyLive()) drawWhy();
    else {
        drawMessage();
        drawTools();
        drawKeys();
    }
    if (overlay()) {
        if (statsOpen) drawStats();
        else drawMenu();
    }
}
