#include "BoardView.h"

@implementation BoardView (BoardDrawing)

- (void)drawBoard {
    int n = game.n;
    const VariantShape *shape = variant ? &variant->shape : NULL;
    BOOL diagonal = shape && shape->kind == VARIANT_KIND_DIAGONAL;
    int sel = game.selected;
    int selValue = sel >= 0 && game.value[sel] != 0 ? game.value[sel] : game.sticky;
    int selBit = selValue == 0 ? 0 : sudoku_bit(selValue);
    BOOL crossOn = game.active && game_hint_active(&game) && game.hintKind == HINT_PLACE;
    const ExplainSection *marks = [self whySection];
    for (int i = 0; i < game.size; i++) {
        int row = i / n, col = i % n;
        UIColor *color = nil;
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
        CGFloat x = boardX + col * cell;
        CGFloat y = boardY + row * cell;
        fillRect(x, y, x + cell, y + cell, color, 0);
    }
    int noteRows = n / 3;
    BOOL killer = shape && shape->kind == VARIANT_KIND_KILLER;
    CGFloat noteL = killer ? cell * 0.1 : 0, noteT = killer ? cell * 0.27 : 0;
    CGFloat noteW = killer ? cell * 0.8 : cell, noteH = killer ? cell * 0.65 : cell;
    CGFloat noteSize = killer ? cell * 0.2 : cell * 0.28;
    for (int i = 0; i < game.size; i++) {
        CGFloat x0 = boardX + (i % n) * cell;
        CGFloat y0 = boardY + (i / n) * cell;
        int v = game.value[i];
        if (v != 0) {
            BOOL given = game.given[i] != 0;
            BOOL wrong = game_conflict(&game, i) || game_wrong(&game, i);
            drawText(DIGITS[v], x0 + cell / 2, y0 + cell / 2, cell * 0.62, wrong ? cWrong : given ? cGiven : cEntered, given ? 1 : 3);
            if (wrong) fillRect(x0 + cell * 0.3, y0 + cell * 0.84, x0 + cell * 0.7, y0 + cell * 0.9, cWrong, cell * 0.03);
        } else if (marks) {
            for (int d = 1; d <= n; d++) {
                int b = sudoku_bit(d);
                if (((marks->cands[i] | marks->elim[i]) & b) == 0) continue;
                CGFloat nx = x0 + noteL + ((d - 1) % 3 + 0.5) * noteW / 3;
                CGFloat ny = y0 + noteT + ((d - 1) / 3 + 0.5) * noteH / noteRows;
                if (marks->elim[i] & b) [self drawCrossed:d x:nx y:ny size:noteSize];
                else drawText(DIGITS[d], nx, ny, noteSize, i == marks->cell ? cEntered : cNote, i == marks->cell ? 1 : 0);
            }
        } else if ((game.notes[i] | game.corner[i] | (crossOn ? game.hintCross[i] : 0)) != 0) {
            int cross = crossOn ? game.hintCross[i] : 0;
            for (int d = 1; d <= n; d++) {
                int b = sudoku_bit(d);
                if (((game.notes[i] | game.corner[i] | cross) & b) == 0) continue;
                CGFloat nx = x0 + noteL + ((d - 1) % 3 + 0.5) * noteW / 3;
                CGFloat ny = y0 + noteT + ((d - 1) / 3 + 0.5) * noteH / noteRows;
                if (cross & b) {
                    [self drawCrossed:d x:nx y:ny size:noteSize];
                    continue;
                }
                BOOL same = d == selValue;
                BOOL corner = (game.corner[i] & b) != 0;
                drawText(DIGITS[d], nx, ny, noteSize, same ? cEntered : corner ? cCorner : cNote, same || corner ? 1 : 0);
            }
        }
    }
    if (killer) [self drawCages:shape];
    int boxH = shape ? shape->boxH : 3, boxW = shape ? shape->boxW : 3;
    CGContextRef c = UIGraphicsGetCurrentContext();
    CGContextSetLineCap(c, kCGLineCapButt);
    for (int pass = 0; pass < 2; pass++) {
        BOOL thick = pass == 1;
        CGContextSetStrokeColorWithColor(c, (thick ? cThick : cLine).CGColor);
        CGContextSetLineWidth(c, boardSize * (thick ? 0.06 : 0.02) * 9 / (n < 6 ? 36 : n * n));
        for (int k = 0; k <= n; k++) {
            CGFloat p = k * cell;
            if ((k % boxH == 0) == thick) {
                CGContextMoveToPoint(c, boardX, boardY + p);
                CGContextAddLineToPoint(c, boardX + boardSize, boardY + p);
            }
            if ((k % boxW == 0) == thick) {
                CGContextMoveToPoint(c, boardX + p, boardY);
                CGContextAddLineToPoint(c, boardX + p, boardY + boardSize);
            }
        }
        CGContextStrokePath(c);
    }
    if (sel >= 0 && !marks && (highContrast || game.color[sel] != 0)) {
        CGFloat w = MIN(cell, boardSize / 6) * 0.08;
        CGContextSetStrokeColorWithColor(c, cAccent.CGColor);
        CGContextSetLineWidth(c, w);
        CGContextStrokeRect(c, CGRectMake(boardX + (sel % n) * cell + w / 2, boardY + (sel / n) * cell + w / 2, cell - w, cell - w));
    }
}

- (void)drawCages:(const VariantShape *)shape {
    int n = shape->n;
    CGFloat inset = cell * 0.07;
    CGContextRef c = UIGraphicsGetCurrentContext();
    CGContextSaveGState(c);
    CGContextSetLineCap(c, kCGLineCapButt);
    CGContextSetStrokeColorWithColor(c, cNote.CGColor);
    CGContextSetLineWidth(c, MAX(1, cell * 0.035));
    CGFloat dash[2] = {cell * 0.09, cell * 0.06};
    CGContextSetLineDash(c, 0, dash, 2);
    for (int i = 0; i < shape->size; i++) {
        int k = shape->cageOf[i];
        if (k < 0) continue;
        int row = i / n, col = i % n;
        CGFloat l = boardX + col * cell + inset, r = boardX + (col + 1) * cell - inset;
        CGFloat t = boardY + row * cell + inset, b = boardY + (row + 1) * cell - inset;
        if (row == 0 || shape->cageOf[i - n] != k) { CGContextMoveToPoint(c, l, t); CGContextAddLineToPoint(c, r, t); }
        if (row == n - 1 || shape->cageOf[i + n] != k) { CGContextMoveToPoint(c, l, b); CGContextAddLineToPoint(c, r, b); }
        if (col == 0 || shape->cageOf[i - 1] != k) { CGContextMoveToPoint(c, l, t); CGContextAddLineToPoint(c, l, b); }
        if (col == n - 1 || shape->cageOf[i + 1] != k) { CGContextMoveToPoint(c, r, t); CGContextAddLineToPoint(c, r, b); }
    }
    CGContextStrokePath(c);
    CGContextRestoreGState(c);
    CGFloat size = cell * 0.2;
    for (int i = 0; i < shape->size; i++) {
        if (!variant_cage_head(shape, i)) continue;
        NSString *sum = @(shape->cageSum[shape->cageOf[i]]).stringValue;
        CGFloat w = textWidth(sum, size, 1);
        CGFloat x = boardX + (i % n) * cell + inset * 0.5;
        CGFloat y = boardY + (i / n) * cell + inset * 0.5;
        UIColor *back = game.color[i] != 0 ? palette[game.color[i]] : i == game.selected ? cSelected : cBg;
        fillRect(x, y, x + w + size * 0.3, y + size * 1.15, back, 0);
        drawText(sum, x + size * 0.15 + w / 2, y + size * 0.58, size, cGiven, 1);
    }
}

- (void)drawKeys {
    CGFloat inset = keyInset;
    for (int d = 1; d <= game.n; d++) {
        CGFloat x = keyX[d - 1];
        CGFloat y = keyY[d - 1];
        if (colorMode) {
            BOOL locked = d <= 7 && game.brush == (d <= 6 ? d : 0);
            CGFloat ring = locked ? keyW * 0.08 : 0;
            if (locked) fillRect(x + inset, y + inset, x + keyW - inset, y + keyH - inset, cAccent, keyW * 0.15);
            fillRect(x + inset + ring, y + inset + ring, x + keyW - inset - ring, y + keyH - inset - ring, d <= 6 ? palette[d] : d == 7 ? cKey : cBg, keyW * 0.15 - ring);
            if (d <= 7) drawText(d <= 6 ? DIGITS[d] : @"\u00d7", x + keyW / 2, y + keyH / 2, keyDigit * 0.84, cKeyText, 0);
            continue;
        }
        BOOL on = d == game.sticky;
        fillRect(x + inset, y + inset, x + keyW - inset, y + keyH - inset, on ? cAccent : cKey, keyW * 0.15);
        int left = game.active ? MAX(0, game_remaining(&game, d)) : game.n;
        drawText(DIGITS[d], x + keyW / 2, y + keyH * 0.42, keyDigit, on ? cBg : left > 0 ? cKeyText : cMuted, 0);
        if (left > 0) drawText(DIGITS[left], x + keyW / 2, y + keyH * 0.8, keyCount, on ? cBg : cMuted, 0);
    }
}

- (void)drawCrossed:(int)d x:(CGFloat)nx y:(CGFloat)ny size:(CGFloat)size {
    drawText(DIGITS[d], nx, ny, size, cWrong, 1);
    CGContextRef c = UIGraphicsGetCurrentContext();
    CGFloat r = size * 0.43;
    strokeSetup(c, cWrong, cell * 0.03);
    CGContextMoveToPoint(c, nx - r, ny + r);
    CGContextAddLineToPoint(c, nx + r, ny - r);
    CGContextStrokePath(c);
}

- (NSString *)hintMessage {
    if (game.hintKind == HINT_WRONG) return text[S_WRONG];
    int u = game.hintUnit;
    NSString *s = [text[u == 0 ? S_ROW : u == 1 ? S_COL : u == 2 ? S_BOX : u == 4 ? S_DIAG : u == 5 ? S_REVEAL : S_NAKED] stringByReplacingOccurrencesOfString:@"#" withString:DIGITS[game.hintDigit]];
    int t = game.hintTech;
    if (t > 0) s = [NSString stringWithFormat:@"%@ (%@)", s, text[t < 7 ? S_TECH + t - 1 : S_TECH_EXTRA + t - 7]];
    return s;
}

- (void)drawRowAction {
    int row = [self rowAction];
    if (row == ROW_NONE) return;
    NSString *label = [self rowLabel];
    CGRect r = [self rowRect];
    CGFloat radius = r.size.height / 2;
    UIColor *ink = cAccent;
    if (row == ROW_FINISH) {
        fillRect(r.origin.x, r.origin.y, CGRectGetMaxX(r), CGRectGetMaxY(r), cAccent, radius);
        ink = cBg;
    } else if (highContrast) {
        CGContextRef c = UIGraphicsGetCurrentContext();
        CGFloat w = MAX(1.5, msgH * 0.04);
        strokeSetup(c, cAccent, w);
        CGContextAddPath(c, [UIBezierPath bezierPathWithRoundedRect:CGRectInset(r, w / 2, w / 2) cornerRadius:radius - w / 2].CGPath);
        CGContextStrokePath(c);
    } else {
        fillRect(r.origin.x, r.origin.y, CGRectGetMaxX(r), CGRectGetMaxY(r), cSame, radius);
    }
    drawText(label, CGRectGetMidX(r), CGRectGetMidY(r), fit(label, msgH * 0.36, msgW * 0.7), ink, 3);
}

- (void)drawMessage {
    if (!game.active) return;
    if (!game_hint_active(&game)) {
        [self drawRowAction];
        return;
    }
    NSString *first = [self hintMessage];
    CGFloat cx = msgX + msgW / 2;
    CGFloat size = msgH * 0.36;
    if (game.hintKind != HINT_PLACE) {
        drawText(first, cx, msgY + msgH / 2, fit(first, size, msgW * 0.96), cWrong, 0);
        return;
    }
    NSString *second = text[S_AGAIN];
    drawText(first, cx, msgY + msgH * 0.3, fit(first, size, msgW * 0.96), cAccent, 0);
    if (![self explainable]) {
        drawText(second, cx, msgY + msgH * 0.72, fit(second, size * 0.9, msgW * 0.96), cMuted, 0);
        return;
    }
    NSString *link = [NSString stringWithFormat:@"  %@ \u203a", text[S_EXPLAIN]];
    CGFloat small = fit([second stringByAppendingString:link], size * 0.9, msgW * 0.96);
    CGFloat w1 = textWidth(second, small, 0), w2 = textWidth(link, small, 0);
    CGFloat left = cx - (w1 + w2) / 2;
    drawText(second, left + w1 / 2, msgY + msgH * 0.72, small, cMuted, 0);
    drawText(link, left + w1 + w2 / 2, msgY + msgH * 0.72, small, cAccent, 0);
}

- (void)drawIcon:(int)kind cx:(CGFloat)cx cy:(CGFloat)cy size:(CGFloat)s color:(UIColor *)color {
    CGContextRef c = UIGraphicsGetCurrentContext();
    strokeSetup(c, color, s * 0.18);
    if (kind == 0) {
        CGContextMoveToPoint(c, cx + s * 0.65, cy);
        CGContextAddLineToPoint(c, cx - s * 0.6, cy);
        CGContextMoveToPoint(c, cx - s * 0.1, cy - s * 0.5);
        CGContextAddLineToPoint(c, cx - s * 0.6, cy);
        CGContextAddLineToPoint(c, cx - s * 0.1, cy + s * 0.5);
    } else if (kind == 1) {
        CGContextMoveToPoint(c, cx + s * 0.686, cy - s * 0.234);
        CGContextAddLineToPoint(c, cx + s * 0.234, cy - s * 0.686);
        CGContextAddLineToPoint(c, cx - s * 0.686, cy + s * 0.234);
        CGContextAddLineToPoint(c, cx - s * 0.234, cy + s * 0.686);
        CGContextClosePath(c);
        CGContextMoveToPoint(c, cx + s * 0.134, cy + s * 0.318);
        CGContextAddLineToPoint(c, cx - s * 0.318, cy - s * 0.134);
    } else if (kind == 2) {
        CGContextSetLineWidth(c, s * 0.3);
        CGContextMoveToPoint(c, cx - s * 0.3, cy + s * 0.3);
        CGContextAddLineToPoint(c, cx + s * 0.5, cy - s * 0.5);
        CGContextStrokePath(c);
        CGContextSetLineWidth(c, s * 0.1);
        CGContextMoveToPoint(c, cx - s * 0.3, cy + s * 0.3);
        CGContextAddLineToPoint(c, cx - s * 0.62, cy + s * 0.62);
    } else if (kind == 3) {
        [color setFill];
        for (int k = 0; k < 9; k++) {
            CGFloat r = s * 0.12;
            [[UIBezierPath bezierPathWithOvalInRect:CGRectMake(cx + (k % 3 - 1) * s * 0.5 - r, cy + (k / 3 - 1) * s * 0.5 - r, 2 * r, 2 * r)] fill];
        }
        return;
    } else if (kind == 5) {
        CGContextAddEllipseInRect(c, CGRectMake(cx - s * 0.62, cy - s * 0.62, s * 1.24, s * 1.24));
        CGContextStrokePath(c);
        [color setFill];
        CGFloat dots[3][2] = {{-0.25, -0.18}, {0.08, -0.32}, {0.3, 0.05}};
        for (int k = 0; k < 3; k++) {
            CGFloat r = s * 0.11;
            [[UIBezierPath bezierPathWithOvalInRect:CGRectMake(cx + dots[k][0] * s - r, cy + dots[k][1] * s - r, 2 * r, 2 * r)] fill];
        }
        return;
    } else {
        CGContextAddEllipseInRect(c, CGRectMake(cx - s * 0.45, cy - s * 0.15 - s * 0.45, s * 0.9, s * 0.9));
        CGContextStrokePath(c);
        CGContextMoveToPoint(c, cx - s * 0.22, cy + s * 0.48);
        CGContextAddLineToPoint(c, cx + s * 0.22, cy + s * 0.48);
        CGContextMoveToPoint(c, cx - s * 0.15, cy + s * 0.7);
        CGContextAddLineToPoint(c, cx + s * 0.15, cy + s * 0.7);
    }
    CGContextStrokePath(c);
}

- (NSString *)toolLabel:(int)i {
    if (i == 5) return text[S_COLOR];
    if (i == 2 && game.noteMode && game.cornerMode) return text[S_CORNER];
    return text[S_UNDO + i];
}

- (void)drawTools {
    CGFloat inset = toolInset;
    BOOL playable = game.active && !game_over(&game);
    if (!playable) colorMode = NO;
    for (int i = 0; i < TOOLS; i++) {
        CGFloat x = toolX[i];
        BOOL on = (i == 2 && game.noteMode) || (i == 4 && game.active && game_hint_active(&game) && game.hintKind == HINT_PLACE) || (i == 5 && colorMode);
        BOOL enabled = playable && (i != 0 || game.histCount > 0);
        BOOL filled = on && highContrast;
        fillRect(x + inset, toolY + inset, x + toolW - inset, toolY + toolH - inset, filled ? cAccent : on ? cSame : cKey, toolW * 0.15);
        UIColor *color = filled ? cBg : !enabled ? cMuted : i == 2 && game.cornerMode ? cCorner : on ? cAccent : cKeyText;
        [self drawIcon:i cx:x + toolW / 2 cy:toolY + toolH * 0.38 size:toolH * 0.3 color:color];
        NSString *label = [self toolLabel:i];
        drawText(label, x + toolW / 2, toolY + toolH * 0.78, fit(label, toolH * 0.17, toolW * 0.88), color, 0);
    }
}

- (void)drawTop:(BOOL)generating {
    int level = generating ? pendingLevel : game.active ? game.level : -1;
    CGFloat size = topH * 0.42;
    CGFloat cy = topY + topH / 2;
    if (level >= 0) {
        NSString *s = generating ? [self levelName:level] : [self levelText];
        drawText(s, topX + topH * 0.2 + textWidth(s, size, 1) / 2, cy, size, cKeyText, 1);
    }
    if (game.active && !generating && showTimer) {
        BOOL paused = !game.running && !game_over(&game) && ![self overlay];
        drawText([self clockString:game_time(&game, nowMs())], topX + topW / 2, cy, size, highContrast ? (paused ? cMuted : cKeyText) : paused ? [cMuted colorWithAlphaComponent:0.4] : cMuted, 2);
    }
    if (game.active && !generating && game.limited) {
        NSString *count = [self mistakeCount];
        CGFloat clock = showTimer ? textWidth([self clockString:game_time(&game, nowMs())], size, 2) / 2 + size * 0.6 + textWidth(count, size, 2) / 2 : 0;
        drawText(count, topX + topW / 2 + clock, cy, size, cWrong, 2);
    }
    CGFloat mx = topX + topW - topH * 0.45;
    CGContextRef c = UIGraphicsGetCurrentContext();
    strokeSetup(c, cKeyText, topH * 0.07);
    for (int k = -1; k <= 1; k++) {
        CGContextMoveToPoint(c, mx - topH * 0.22, cy + k * topH * 0.17);
        CGContextAddLineToPoint(c, mx + topH * 0.22, cy + k * topH * 0.17);
    }
    CGContextStrokePath(c);
}

@end
