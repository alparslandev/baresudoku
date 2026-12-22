package com.baresudoku;

import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Typeface;

import static com.baresudoku.Words.*;

final class Grid {
    final Game game;
    final Pen pen;
    final Colors colors;
    final Layout layout;

    Grid(BoardView view) {
        game = view.game;
        pen = view.pen;
        colors = view.colors;
        layout = view.layout;
    }

    private static boolean lit(int i, int sel, int focus) {
        if (focus == 0) return Sudoku.ROW[i] == Sudoku.ROW[sel];
        if (focus == 1) return Sudoku.COL[i] == Sudoku.COL[sel];
        if (focus == 2) return Sudoku.BOX[i] == Sudoku.BOX[sel];
        return Sudoku.sees(i, sel);
    }

    void draw(Canvas c) {
        int sel = game.selected;
        int selValue = sel >= 0 && game.value[sel] != 0 ? game.value[sel] : game.sticky;
        int selBit = selValue == 0 ? 0 : Sudoku.bit(selValue);
        boolean crossOn = game.active && game.hintActive() && game.hintKind == Game.HINT_PLACE;
        int focus = crossOn && game.hintUnit <= 2 ? game.hintUnit : -1;
        for (int i = 0; i < 81; i++) {
            int color = 0;
            if (game.color[i] != 0) color = colors.palette[game.color[i]];
            else if (i == sel) color = colors.selected;
            else if (selValue != 0 && (game.value[i] == selValue || (game.value[i] == 0 && ((game.notes[i] | game.corner[i]) & selBit) != 0))) color = colors.same;
            else if (sel >= 0 && lit(i, sel, focus)) color = colors.unit;
            if (color == 0) continue;
            float x = layout.boardX + Sudoku.COL[i] * layout.cell;
            float y = layout.boardY + Sudoku.ROW[i] * layout.cell;
            pen.fillRect(c, x, y, x + layout.cell, y + layout.cell, color, 0);
        }
        for (int i = 0; i < 81; i++) {
            float cx = layout.boardX + (Sudoku.COL[i] + 0.5f) * layout.cell;
            float cy = layout.boardY + (Sudoku.ROW[i] + 0.5f) * layout.cell;
            int v = game.value[i];
            if (v != 0) {
                boolean given = game.given[i] != 0;
                boolean wrong = game.conflict(i) || game.wrong(i);
                pen.drawText(c, DIGITS[v], cx, cy, layout.cell * 0.62f, wrong ? colors.wrong : given ? colors.given : colors.entered, given ? Typeface.DEFAULT_BOLD : Pen.ENTERED_FACE);
                if (wrong) pen.fillRect(c, cx - layout.cell * 0.2f, cy + layout.cell * 0.34f, cx + layout.cell * 0.2f, cy + layout.cell * 0.4f, colors.wrong, layout.cell * 0.03f);
            } else if ((game.notes[i] | game.corner[i] | (crossOn ? game.hintCross[i] : 0)) != 0) {
                float x0 = layout.boardX + Sudoku.COL[i] * layout.cell;
                float y0 = layout.boardY + Sudoku.ROW[i] * layout.cell;
                int cross = crossOn ? game.hintCross[i] : 0;
                for (int d = 1; d <= 9; d++) {
                    int b = Sudoku.bit(d);
                    if (((game.notes[i] | game.corner[i] | cross) & b) == 0) continue;
                    float nx = x0 + ((d - 1) % 3 + 0.5f) * layout.cell / 3;
                    float ny = y0 + ((d - 1) / 3 + 0.5f) * layout.cell / 3;
                    if ((cross & b) != 0) {
                        drawCrossed(c, d, nx, ny);
                        continue;
                    }
                    boolean same = d == selValue;
                    boolean corner = (game.corner[i] & b) != 0;
                    pen.drawText(c, DIGITS[d], nx, ny, layout.cell * 0.28f, same ? colors.entered : corner ? colors.corner : colors.note, same || corner ? Typeface.DEFAULT_BOLD : Typeface.DEFAULT);
                }
            }
        }
        pen.paint.setStyle(Paint.Style.STROKE);
        pen.paint.setStrokeCap(Paint.Cap.BUTT);
        for (int k = 0; k <= 9; k++) {
            boolean thick = k % 3 == 0;
            pen.paint.setColor(thick ? colors.thick : colors.line);
            pen.paint.setStrokeWidth(layout.cell * (thick ? 0.06f : 0.02f));
            float p = k * layout.cell;
            c.drawLine(layout.boardX, layout.boardY + p, layout.boardX + layout.boardSize, layout.boardY + p, pen.paint);
            c.drawLine(layout.boardX + p, layout.boardY, layout.boardX + p, layout.boardY + layout.boardSize, pen.paint);
        }
        if (sel >= 0 && (colors.highContrast || game.color[sel] != 0)) {
            float w = layout.cell * 0.08f;
            float x = layout.boardX + Sudoku.COL[sel] * layout.cell;
            float y = layout.boardY + Sudoku.ROW[sel] * layout.cell;
            pen.paint.setColor(colors.accent);
            pen.paint.setStrokeWidth(w);
            c.drawRect(x + w / 2, y + w / 2, x + layout.cell - w / 2, y + layout.cell - w / 2, pen.paint);
        }
    }

    private void drawCrossed(Canvas c, int d, float nx, float ny) {
        pen.drawText(c, DIGITS[d], nx, ny, layout.cell * 0.28f, colors.wrong, Typeface.DEFAULT_BOLD);
        float r = layout.cell * 0.12f;
        pen.paint.setStyle(Paint.Style.STROKE);
        pen.paint.setStrokeCap(Paint.Cap.ROUND);
        pen.paint.setStrokeWidth(layout.cell * 0.03f);
        pen.paint.setColor(colors.wrong);
        c.drawLine(nx - r, ny + r, nx + r, ny - r, pen.paint);
        pen.paint.setStyle(Paint.Style.FILL);
    }
}
