package com.baresudoku;

import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.RectF;
import android.graphics.Typeface;
import android.os.SystemClock;

import static com.baresudoku.Words.*;

final class Controls {
    static final int ROW_NONE = 0;
    static final int ROW_FINISH = 1;
    static final int ROW_REDO = 2;
    static final int ROW_TARGET = 303;
    final BoardView view;
    final Game game;
    final Words words;
    final String[] text;
    final Pen pen;
    final Colors colors;
    final Layout layout;

    Controls(BoardView view) {
        this.view = view;
        game = view.game;
        words = view.words;
        text = view.text;
        pen = view.pen;
        colors = view.colors;
        layout = view.layout;
    }

    void drawTop(Canvas c, boolean generating) {
        int level = generating ? MainActivity.pendingLevel : game.active ? game.level : -1;
        float size = layout.topH * 0.42f;
        float cy = layout.topY + layout.topH / 2;
        if (level >= 0) {
            String s = generating ? words.levelName(level) : words.levelText();
            pen.drawText(c, s, layout.topX + layout.topH * 0.2f + pen.width(s, size, Typeface.DEFAULT_BOLD) / 2, cy, size, colors.keyText, Typeface.DEFAULT_BOLD);
        }
        if (game.active && !generating && MainActivity.showTimer) {
            boolean paused = !game.running && !game.over() && !view.overlay();
            pen.drawText(c, clock(game.time(SystemClock.elapsedRealtime())), layout.topX + layout.topW / 2, cy, size, colors.highContrast ? (paused ? colors.muted : colors.keyText) : paused ? (colors.muted & 0x00FFFFFF) | 0x66000000 : colors.muted, Typeface.MONOSPACE);
        }
        if (game.active && !generating && game.limited) {
            String count = words.hearts();
            float shift = MainActivity.showTimer ? pen.width(clock(game.time(SystemClock.elapsedRealtime())), size, Typeface.MONOSPACE) / 2 + size * 0.6f + pen.width(count, size, Typeface.MONOSPACE) / 2 : 0;
            pen.drawText(c, count, layout.topX + layout.topW / 2 + shift, cy, size, colors.wrong, Typeface.MONOSPACE);
        }
        float mx = layout.topX + layout.topW - layout.topH * 0.45f;
        pen.paint.setStyle(Paint.Style.STROKE);
        pen.paint.setStrokeWidth(layout.topH * 0.07f);
        pen.paint.setStrokeCap(Paint.Cap.ROUND);
        pen.paint.setColor(colors.keyText);
        for (int k = -1; k <= 1; k++) {
            c.drawLine(mx - layout.topH * 0.22f, cy + k * layout.topH * 0.17f, mx + layout.topH * 0.22f, cy + k * layout.topH * 0.17f, pen.paint);
        }
    }

    void drawMessage(Canvas c) {
        if (!game.active) return;
        if (!game.hintActive()) {
            drawRowAction(c);
            return;
        }
        String first = words.hintMessage();
        float cx = layout.msgX + layout.msgW / 2;
        float size = layout.msgH * 0.36f;
        if (game.hintKind != Game.HINT_PLACE) {
            pen.drawText(c, first, cx, layout.msgY + layout.msgH / 2, pen.fit(first, size, layout.msgW * 0.96f), colors.wrong, Typeface.DEFAULT);
            return;
        }
        String second = text[S_AGAIN];
        pen.drawText(c, first, cx, layout.msgY + layout.msgH * 0.3f, pen.fit(first, size, layout.msgW * 0.96f), colors.accent, Typeface.DEFAULT);
        if (!explainable()) {
            pen.drawText(c, second, cx, layout.msgY + layout.msgH * 0.72f, pen.fit(second, size * 0.9f, layout.msgW * 0.96f), colors.muted, Typeface.DEFAULT);
            return;
        }
        String link = "  " + text[S_EXPLAIN] + " \u203a";
        float small = pen.fit(second + link, size * 0.9f, layout.msgW * 0.96f);
        float w1 = pen.width(second, small, Typeface.DEFAULT), w2 = pen.width(link, small, Typeface.DEFAULT);
        float left = cx - (w1 + w2) / 2;
        pen.drawText(c, second, left + w1 / 2, layout.msgY + layout.msgH * 0.72f, small, colors.muted, Typeface.DEFAULT);
        pen.drawText(c, link, left + w1 + w2 / 2, layout.msgY + layout.msgH * 0.72f, small, colors.accent, Typeface.DEFAULT);
    }

    boolean explainable() {
        return game.active && !game.over() && game.hintActive() && game.hintKind == Game.HINT_PLACE && MainActivity.variant == null;
    }

    int rowAction() {
        if (!game.active || game.over() || MainActivity.pendingLevel >= 0 || game.hintActive()) return ROW_NONE;
        if (game.finishable()) return ROW_FINISH;
        return game.canRedo() ? ROW_REDO : ROW_NONE;
    }

    String rowLabel() {
        int row = rowAction();
        return row == ROW_FINISH ? text[S_FINISH] : row == ROW_REDO ? text[S_REDO] : null;
    }

    RectF rowRect() {
        String label = rowLabel();
        if (label == null) return new RectF();
        float h = layout.msgH * 0.74f;
        float size = pen.fit(label, layout.msgH * 0.36f, layout.msgW * 0.7f);
        float w = Math.min(layout.msgW, pen.width(label, size, Pen.ENTERED_FACE) + h * 1.4f);
        return new RectF(layout.msgX + (layout.msgW - w) / 2, layout.msgY + (layout.msgH - h) / 2, layout.msgX + (layout.msgW + w) / 2, layout.msgY + (layout.msgH + h) / 2);
    }

    private void drawRowAction(Canvas c) {
        int row = rowAction();
        if (row == ROW_NONE) return;
        String label = rowLabel();
        RectF r = rowRect();
        float radius = r.height() / 2;
        int ink = colors.accent;
        if (row == ROW_FINISH) {
            pen.fillRect(c, r.left, r.top, r.right, r.bottom, colors.accent, radius);
            ink = colors.bg;
        } else if (colors.highContrast) {
            float w = Math.max(1.5f, layout.msgH * 0.04f);
            pen.paint.setStyle(Paint.Style.STROKE);
            pen.paint.setStrokeWidth(w);
            pen.paint.setColor(colors.accent);
            pen.rect.set(r.left + w / 2, r.top + w / 2, r.right - w / 2, r.bottom - w / 2);
            c.drawRoundRect(pen.rect, radius - w / 2, radius - w / 2, pen.paint);
        } else {
            pen.fillRect(c, r.left, r.top, r.right, r.bottom, colors.same, radius);
        }
        pen.drawText(c, label, r.centerX(), r.centerY(), pen.fit(label, layout.msgH * 0.36f, layout.msgW * 0.7f), ink, Pen.ENTERED_FACE);
    }

    private void drawIcon(Canvas c, int kind, float cx, float cy, float s, int color) {
        pen.paint.setColor(color);
        pen.paint.setStyle(Paint.Style.STROKE);
        pen.paint.setStrokeWidth(s * 0.18f);
        pen.paint.setStrokeCap(Paint.Cap.ROUND);
        pen.paint.setStrokeJoin(Paint.Join.ROUND);
        pen.path.reset();
        if (kind == 0) {
            pen.path.moveTo(cx + s * 0.65f, cy);
            pen.path.lineTo(cx - s * 0.6f, cy);
            pen.path.moveTo(cx - s * 0.1f, cy - s * 0.5f);
            pen.path.lineTo(cx - s * 0.6f, cy);
            pen.path.lineTo(cx - s * 0.1f, cy + s * 0.5f);
        } else if (kind == 1) {
            pen.path.moveTo(cx + s * 0.686f, cy - s * 0.234f);
            pen.path.lineTo(cx + s * 0.234f, cy - s * 0.686f);
            pen.path.lineTo(cx - s * 0.686f, cy + s * 0.234f);
            pen.path.lineTo(cx - s * 0.234f, cy + s * 0.686f);
            pen.path.close();
            pen.path.moveTo(cx + s * 0.134f, cy + s * 0.318f);
            pen.path.lineTo(cx - s * 0.318f, cy - s * 0.134f);
        } else if (kind == 2) {
            pen.paint.setStrokeWidth(s * 0.3f);
            pen.path.moveTo(cx - s * 0.3f, cy + s * 0.3f);
            pen.path.lineTo(cx + s * 0.5f, cy - s * 0.5f);
            c.drawPath(pen.path, pen.paint);
            pen.path.reset();
            pen.paint.setStrokeWidth(s * 0.1f);
            pen.path.moveTo(cx - s * 0.3f, cy + s * 0.3f);
            pen.path.lineTo(cx - s * 0.62f, cy + s * 0.62f);
        } else if (kind == 3) {
            pen.paint.setStyle(Paint.Style.FILL);
            for (int k = 0; k < 9; k++) {
                c.drawCircle(cx + (k % 3 - 1) * s * 0.5f, cy + (k / 3 - 1) * s * 0.5f, s * 0.12f, pen.paint);
            }
            return;
        } else if (kind == 5) {
            c.drawCircle(cx, cy, s * 0.62f, pen.paint);
            pen.paint.setStyle(Paint.Style.FILL);
            c.drawCircle(cx - s * 0.25f, cy - s * 0.18f, s * 0.11f, pen.paint);
            c.drawCircle(cx + s * 0.08f, cy - s * 0.32f, s * 0.11f, pen.paint);
            c.drawCircle(cx + s * 0.3f, cy + s * 0.05f, s * 0.11f, pen.paint);
            return;
        } else {
            c.drawCircle(cx, cy - s * 0.15f, s * 0.45f, pen.paint);
            pen.path.moveTo(cx - s * 0.22f, cy + s * 0.48f);
            pen.path.lineTo(cx + s * 0.22f, cy + s * 0.48f);
            pen.path.moveTo(cx - s * 0.15f, cy + s * 0.7f);
            pen.path.lineTo(cx + s * 0.15f, cy + s * 0.7f);
        }
        c.drawPath(pen.path, pen.paint);
    }

    String toolLabel(int i) {
        if (i == 5) return text[S_COLOR];
        if (i == 2 && game.noteMode && game.cornerMode) return text[S_CORNER];
        return text[S_UNDO + i];
    }

    void drawTools(Canvas c) {
        float inset = layout.toolInset;
        boolean playable = game.active && !game.over();
        if (!playable) view.colorMode = false;
        for (int i = 0; i < Layout.TOOLS; i++) {
            float x = layout.toolX[i];
            boolean on = (i == 2 && game.noteMode) || (i == 4 && game.active && game.hintActive() && game.hintKind == Game.HINT_PLACE) || (i == 5 && view.colorMode);
            boolean enabled = playable && (i != 0 || !game.history.isEmpty());
            boolean filled = on && colors.highContrast;
            pen.fillRect(c, x + inset, layout.toolY + inset, x + layout.toolW - inset, layout.toolY + layout.toolH - inset, filled ? colors.accent : on ? colors.same : colors.key, layout.toolW * 0.15f);
            int color = filled ? colors.bg : !enabled ? colors.muted : i == 2 && game.cornerMode ? colors.corner : on ? colors.accent : colors.keyText;
            drawIcon(c, i, x + layout.toolW / 2, layout.toolY + layout.toolH * 0.38f, layout.toolH * 0.3f, color);
            String label = toolLabel(i);
            pen.drawText(c, label, x + layout.toolW / 2, layout.toolY + layout.toolH * 0.78f, pen.fit(label, layout.toolH * 0.17f, layout.toolW * 0.88f), color, Typeface.DEFAULT);
        }
    }

    void drawKeys(Canvas c) {
        float inset = layout.keyInset;
        for (int d = 1; d <= game.n; d++) {
            float x = layout.keyX[d - 1];
            float y = layout.keyY[d - 1];
            if (view.colorMode) {
                boolean locked = d <= 7 && game.brush == (d <= 6 ? d : 0);
                int fill = d <= 6 ? colors.palette[d] : d == 7 ? colors.key : colors.bg;
                float ring = locked ? layout.keyW * 0.08f : 0;
                if (locked) pen.fillRect(c, x + inset, y + inset, x + layout.keyW - inset, y + layout.keyH - inset, colors.accent, layout.keyW * 0.15f);
                pen.fillRect(c, x + inset + ring, y + inset + ring, x + layout.keyW - inset - ring, y + layout.keyH - inset - ring, fill, layout.keyW * 0.15f - ring);
                if (d <= 7) pen.drawText(c, d <= 6 ? DIGITS[d] : "\u00d7", x + layout.keyW / 2, y + layout.keyH / 2, layout.keyDigit * 0.84f, colors.keyText, Typeface.DEFAULT);
                continue;
            }
            boolean on = d == game.sticky;
            pen.fillRect(c, x + inset, y + inset, x + layout.keyW - inset, y + layout.keyH - inset, on ? colors.accent : colors.key, layout.keyW * 0.15f);
            int left = game.active ? Math.max(0, game.remaining(d)) : game.n;
            pen.drawText(c, DIGITS[d], x + layout.keyW / 2, y + layout.keyH * 0.42f, layout.keyDigit, on ? colors.bg : left > 0 ? colors.keyText : colors.muted, Typeface.DEFAULT);
            if (left > 0) pen.drawText(c, DIGITS[left], x + layout.keyW / 2, y + layout.keyH * 0.8f, layout.keyCount, on ? colors.bg : colors.muted, Typeface.DEFAULT);
        }
    }

    int target(float x, float y) {
        if (x >= layout.boardX && x < layout.boardX + layout.boardSize && y >= layout.boardY && y < layout.boardY + layout.boardSize) {
            int n = game.n;
            int row = Math.min(n - 1, (int) ((y - layout.boardY) / layout.cell));
            int col = Math.min(n - 1, (int) ((x - layout.boardX) / layout.cell));
            return row * n + col;
        }
        if (view.why.live()) return view.why.target(x, y);
        if (rowAction() != ROW_NONE && x >= layout.msgX && x < layout.msgX + layout.msgW && y >= layout.msgY && y < layout.msgY + layout.msgH) return ROW_TARGET;
        for (int i = 0; i < game.n; i++) {
            float keyLeft = layout.keyX[i] - (i == 0 ? layout.keySlopSide : 0);
            float keyRight = layout.keyX[i] + layout.keyW + (i == game.n - 1 ? layout.keySlopSide : 0);
            if (x >= keyLeft && x < keyRight && y >= layout.keyY[i] - layout.keySlopTop && y < layout.keyY[i] + layout.keyH + layout.keySlopBottom) return 100 + i;
        }
        for (int i = 0; i < Layout.TOOLS; i++) {
            if (x >= layout.toolX[i] && x < layout.toolX[i] + layout.toolW && y >= layout.toolY && y < layout.toolY + layout.toolH) return 200 + i;
        }
        if (x >= layout.topX && x < layout.topX + layout.topW && y >= layout.topY && y < layout.topY + layout.topH) return 300;
        if (explainable() && x >= layout.msgX && x < layout.msgX + layout.msgW && y >= layout.msgY && y < layout.msgY + layout.msgH) return 302;
        return -1;
    }
}
