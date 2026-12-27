package com.baresudoku;

import android.graphics.Canvas;
import android.graphics.DashPathEffect;
import android.graphics.Paint;
import android.graphics.Typeface;

import static com.baresudoku.Words.*;

final class Grid {
    final Game game;
    final Pen pen;
    final Colors colors;
    final Layout layout;
    DashPathEffect cageDash;
    float cageDashCell;

    final Why why;

    Grid(BoardView view) {
        why = view.why;
        game = view.game;
        pen = view.pen;
        colors = view.colors;
        layout = view.layout;
    }

    private static boolean unitHas(int[] cells, int from, int count, int cell) {
        for (int k = 0; k < count; k++) if (cells[from + k] == cell) return true;
        return false;
    }

    private boolean lit(int i, int sel, int focus, Variant.Shape shape) {
        if (focus < 0) return game.sees(sel, i);
        if (shape == null) {
            if (focus == 0) return Sudoku.ROW[i] == Sudoku.ROW[sel];
            if (focus == 1) return Sudoku.COL[i] == Sudoku.COL[sel];
            if (focus == 2) return Sudoku.BOX[i] == Sudoku.BOX[sel];
            return game.sees(sel, i);
        }
        for (int u = 0; u < shape.unitCount; u++) {
            if (shape.unitType[u] == focus && unitHas(shape.unitCells, u * 9, shape.n, sel) && unitHas(shape.unitCells, u * 9, shape.n, i)) return true;
        }
        return false;
    }

    void draw(Canvas c) {
        int n = game.n;
        float cell = layout.cell;
        Variant variant = MainActivity.variant;
        Variant.Shape shape = variant == null ? null : variant.shape;
        boolean diagonal = shape != null && shape.kind == Variant.KIND_DIAGONAL;
        boolean killer = shape != null && shape.kind == Variant.KIND_KILLER;
        int sel = game.selected;
        int selValue = sel >= 0 && game.value[sel] != 0 ? game.value[sel] : game.sticky;
        int selBit = selValue == 0 ? 0 : Sudoku.bit(selValue);
        boolean crossOn = game.active && game.hintActive() && game.hintKind == Game.HINT_PLACE;
        int focus = crossOn && game.hintUnit != Variant.UNIT_NAKED && game.hintUnit != Variant.UNIT_REVEAL ? game.hintUnit : -1;
        Explain.Section marks = why.section();
        for (int i = 0; i < game.size; i++) {
            int row = i / n, col = i % n;
            int color = 0;
            if (marks != null) {
                if (i == marks.cell) color = colors.selected;
                else if (marks.key[i]) color = colors.same;
                else if (marks.area[i]) color = colors.unit;
            } else if (game.color[i] != 0) color = colors.palette[game.color[i]];
            else if (i == sel) color = colors.selected;
            else if (selValue != 0 && (game.value[i] == selValue || (game.value[i] == 0 && ((game.notes[i] | game.corner[i]) & selBit) != 0))) color = colors.same;
            else if (sel >= 0 && lit(i, sel, focus, shape)) color = colors.unit;
            else if (diagonal && (row == col || row + col == n - 1)) color = colors.diag;
            if (color == 0) continue;
            float x = layout.boardX + col * cell;
            float y = layout.boardY + row * cell;
            pen.fillRect(c, x, y, x + cell, y + cell, color, 0);
        }
        int noteRows = n / 3;
        float noteL = killer ? cell * 0.1f : 0, noteT = killer ? cell * 0.27f : 0;
        float noteW = killer ? cell * 0.8f : cell, noteH = killer ? cell * 0.65f : cell;
        float noteSize = killer ? cell * 0.2f : cell * 0.28f;
        for (int i = 0; i < game.size; i++) {
            float x0 = layout.boardX + (i % n) * cell;
            float y0 = layout.boardY + (i / n) * cell;
            float cx = x0 + cell / 2;
            float cy = y0 + cell / 2;
            int v = game.value[i];
            if (v != 0) {
                boolean given = game.given[i] != 0;
                boolean wrong = game.conflict(i) || game.wrong(i);
                pen.drawText(c, DIGITS[v], cx, cy, cell * 0.62f, wrong ? colors.wrong : given ? colors.given : colors.entered, given ? Typeface.DEFAULT_BOLD : Pen.ENTERED_FACE);
                if (wrong) pen.fillRect(c, cx - cell * 0.2f, cy + cell * 0.34f, cx + cell * 0.2f, cy + cell * 0.4f, colors.wrong, cell * 0.03f);
            } else if (marks != null) {
                for (int d = 1; d <= n; d++) {
                    int b = Sudoku.bit(d);
                    if (((marks.cands[i] | marks.elim[i]) & b) == 0) continue;
                    float nx = x0 + noteL + ((d - 1) % 3 + 0.5f) * noteW / 3;
                    float ny = y0 + noteT + ((d - 1) / 3 + 0.5f) * noteH / noteRows;
                    if ((marks.elim[i] & b) != 0) drawCrossed(c, d, nx, ny, noteSize);
                    else pen.drawText(c, DIGITS[d], nx, ny, noteSize, i == marks.cell ? colors.entered : colors.note, i == marks.cell ? Typeface.DEFAULT_BOLD : Typeface.DEFAULT);
                }
            } else if ((game.notes[i] | game.corner[i] | (crossOn ? game.hintCross[i] : 0)) != 0) {
                int cross = crossOn ? game.hintCross[i] : 0;
                for (int d = 1; d <= n; d++) {
                    int b = Sudoku.bit(d);
                    if (((game.notes[i] | game.corner[i] | cross) & b) == 0) continue;
                    float nx = x0 + noteL + ((d - 1) % 3 + 0.5f) * noteW / 3;
                    float ny = y0 + noteT + ((d - 1) / 3 + 0.5f) * noteH / noteRows;
                    if ((cross & b) != 0) {
                        drawCrossed(c, d, nx, ny, noteSize);
                        continue;
                    }
                    boolean same = d == selValue;
                    boolean corner = (game.corner[i] & b) != 0;
                    pen.drawText(c, DIGITS[d], nx, ny, noteSize, same ? colors.entered : corner ? colors.corner : colors.note, same || corner ? Typeface.DEFAULT_BOLD : Typeface.DEFAULT);
                }
            }
        }
        if (killer) drawCages(c, shape);
        int boxH = shape == null ? 3 : shape.boxH;
        int boxW = shape == null ? 3 : shape.boxW;
        pen.paint.setStyle(Paint.Style.STROKE);
        pen.paint.setStrokeCap(Paint.Cap.BUTT);
        for (int pass = 0; pass < 2; pass++) {
            boolean thick = pass == 1;
            pen.paint.setColor(thick ? colors.thick : colors.line);
            pen.paint.setStrokeWidth(layout.boardSize * (thick ? 0.06f : 0.02f) * 9 / (n < 6 ? 36 : n * n));
            for (int k = 0; k <= n; k++) {
                float p = k * cell;
                if ((k % boxH == 0) == thick) c.drawLine(layout.boardX, layout.boardY + p, layout.boardX + layout.boardSize, layout.boardY + p, pen.paint);
                if ((k % boxW == 0) == thick) c.drawLine(layout.boardX + p, layout.boardY, layout.boardX + p, layout.boardY + layout.boardSize, pen.paint);
            }
        }
        if (sel >= 0 && marks == null && (colors.highContrast || game.color[sel] != 0)) {
            float w = Math.min(cell, layout.boardSize / 6) * 0.08f;
            float x = layout.boardX + (sel % n) * cell;
            float y = layout.boardY + (sel / n) * cell;
            pen.paint.setColor(colors.accent);
            pen.paint.setStrokeWidth(w);
            c.drawRect(x + w / 2, y + w / 2, x + cell - w / 2, y + cell - w / 2, pen.paint);
        }
        pen.paint.setStyle(Paint.Style.FILL);
    }

    private void drawCages(Canvas c, Variant.Shape shape) {
        int n = shape.n;
        float cell = layout.cell;
        float inset = cell * 0.07f;
        if (cageDash == null || cageDashCell != cell) {
            cageDash = new DashPathEffect(new float[] {cell * 0.09f, cell * 0.06f}, 0);
            cageDashCell = cell;
        }
        pen.paint.setStyle(Paint.Style.STROKE);
        pen.paint.setStrokeCap(Paint.Cap.BUTT);
        pen.paint.setStrokeWidth(Math.max(1, cell * 0.035f));
        pen.paint.setColor(colors.note);
        pen.paint.setPathEffect(cageDash);
        for (int i = 0; i < shape.size; i++) {
            int k = shape.cageOf[i];
            if (k < 0) continue;
            int row = i / n, col = i % n;
            float l = layout.boardX + col * cell + inset, r = layout.boardX + (col + 1) * cell - inset;
            float t = layout.boardY + row * cell + inset, b = layout.boardY + (row + 1) * cell - inset;
            if (row == 0 || shape.cageOf[i - n] != k) c.drawLine(l, t, r, t, pen.paint);
            if (row == n - 1 || shape.cageOf[i + n] != k) c.drawLine(l, b, r, b, pen.paint);
            if (col == 0 || shape.cageOf[i - 1] != k) c.drawLine(l, t, l, b, pen.paint);
            if (col == n - 1 || shape.cageOf[i + 1] != k) c.drawLine(r, t, r, b, pen.paint);
        }
        pen.paint.setPathEffect(null);
        pen.paint.setStyle(Paint.Style.FILL);
        float size = cell * 0.2f;
        for (int i = 0; i < shape.size; i++) {
            if (!shape.cageHead(i)) continue;
            String sum = Integer.toString(shape.cageSum[shape.cageOf[i]]);
            float w = pen.width(sum, size, Typeface.DEFAULT_BOLD);
            float x = layout.boardX + (i % n) * cell + inset * 0.5f;
            float y = layout.boardY + (i / n) * cell + inset * 0.5f;
            int back = game.color[i] != 0 ? colors.palette[game.color[i]] : i == game.selected ? colors.selected : colors.bg;
            pen.fillRect(c, x, y, x + w + size * 0.3f, y + size * 1.15f, back, 0);
            pen.drawText(c, sum, x + size * 0.15f + w / 2, y + size * 0.58f, size, colors.given, Typeface.DEFAULT_BOLD);
        }
    }

    private void drawCrossed(Canvas c, int d, float nx, float ny, float size) {
        pen.drawText(c, DIGITS[d], nx, ny, size, colors.wrong, Typeface.DEFAULT_BOLD);
        float r = size * 0.43f;
        pen.paint.setStyle(Paint.Style.STROKE);
        pen.paint.setStrokeCap(Paint.Cap.ROUND);
        pen.paint.setStrokeWidth(layout.cell * 0.03f);
        pen.paint.setColor(colors.wrong);
        c.drawLine(nx - r, ny + r, nx + r, ny - r, pen.paint);
        pen.paint.setStyle(Paint.Style.FILL);
    }
}
