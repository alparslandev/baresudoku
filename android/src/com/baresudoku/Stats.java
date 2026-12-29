package com.baresudoku;

import android.graphics.Canvas;
import android.graphics.Rect;
import android.graphics.RectF;
import android.graphics.Typeface;
import android.view.accessibility.AccessibilityEvent;

import static com.baresudoku.Words.*;

final class Stats {
    final BoardView view;
    boolean open;
    float x;
    float w;
    float top;
    float rowH;
    int lines;

    Stats(BoardView view) {
        this.view = view;
    }

    static int[] read() {
        int[] a = new int[Sudoku.LEVELS * 4];
        String[] parts = MainActivity.prefs.getString("st", "").split(",");
        for (int i = 0; i < a.length && i < parts.length; i++) {
            try {
                a[i] = Math.max(0, Integer.parseInt(parts[i]));
            } catch (NumberFormatException e) {
                a[i] = 0;
            }
        }
        return a;
    }

    static void write(int[] a) {
        StringBuilder sb = new StringBuilder();
        for (int i = 0; i < a.length; i++) {
            if (i > 0) sb.append(',');
            sb.append(a[i]);
        }
        MainActivity.prefs.edit().putString("st", sb.toString()).apply();
    }

    static void recordStart(int level) {
        int[] a = read();
        a[level * 4]++;
        write(a);
    }

    private static int priorLevel = -1, priorBest;

    static int bestBefore(int level, int stored) {
        return level == priorLevel ? priorBest : stored;
    }

    static void recordSolved(int level, int seconds, String day, boolean archived, boolean clean) {
        int[] a = read();
        a[level * 4 + 1]++;
        a[level * 4 + 2] += seconds;
        priorLevel = level;
        priorBest = a[level * 4 + 3];
        if (a[level * 4 + 3] == 0 || seconds < a[level * 4 + 3]) a[level * 4 + 3] = seconds;
        write(a);
        if (!day.isEmpty()) Daily.record(day, archived, clean);
    }

    private void layout(int width, int height) {
        Layout l = view.layout;
        float base = Math.min(width - l.insetL - l.insetR, height - l.insetT - l.insetB);
        w = base * 0.9f;
        lines = 0;
        int[] a = read();
        for (int level = 0; level < Sudoku.LEVELS; level++) if (a[level * 4] > 0 || a[level * 4 + 1] > 0) lines++;
        float rows = 1.4f + 1 + lines + 1.2f + 1.2f;
        rowH = Math.min(base * 0.085f, (height - l.insetT - l.insetB) * 0.94f / rows);
        float total = rowH * rows;
        x = l.insetL + (width - l.insetL - l.insetR - w) / 2;
        top = l.insetT + (height - l.insetT - l.insetB - total) / 2;
    }

    private RectF closeRect() {
        float y = top + rowH * (1.4f + 1 + lines + 1.2f);
        float side = rowH * 0.4f;
        return new RectF(x + side, y, x + w - side, y + rowH);
    }

    private String[] row(int level, int[] a) {
        int p = a[level * 4], s = a[level * 4 + 1], t = a[level * 4 + 2], b = a[level * 4 + 3];
        return new String[] {view.words.levelName(level), s + " / " + p, b > 0 ? clock(b * 1000L) : "-", s > 0 ? clock(Math.round((double) t / s) * 1000L) : "-"};
    }

    void draw(Canvas c) {
        Colors colors = view.colors;
        Pen pen = view.pen;
        String[] text = view.text;
        c.drawColor(colors.dim);
        layout(view.getWidth(), view.getHeight());
        RectF close = closeRect();
        pen.fillRect(c, x, top, x + w, close.bottom + rowH * 0.4f, colors.panel, rowH * 0.3f);
        float cx = x + w / 2;
        pen.drawText(c, text[S_STATS], cx, top + rowH * 0.75f, pen.fit(text[S_STATS], rowH * 0.55f, w * 0.9f), colors.keyText, Typeface.DEFAULT_BOLD);
        float[] colX = {x + w * 0.2f, x + w * 0.45f, x + w * 0.66f, x + w * 0.86f};
        float colW = w * 0.2f;
        float y = top + rowH * 1.4f + rowH / 2;
        String[] head = {"", text[S_PLAYED], text[S_BEST], text[S_AVERAGE]};
        for (int k = 1; k < 4; k++) pen.drawText(c, head[k], colX[k], y, pen.fit(head[k], rowH * 0.3f, colW), colors.muted, Typeface.DEFAULT);
        int[] a = read();
        for (int level = 0; level < Sudoku.LEVELS; level++) {
            if (a[level * 4] == 0 && a[level * 4 + 1] == 0) continue;
            y += rowH;
            String[] cells = row(level, a);
            for (int k = 0; k < 4; k++) pen.drawText(c, cells[k], colX[k], y, pen.fit(cells[k], rowH * 0.38f, k == 0 ? w * 0.28f : colW), colors.keyText, k == 0 ? Typeface.DEFAULT_BOLD : Typeface.DEFAULT);
        }
        String streak = text[S_STREAK] + ": " + Daily.streak();
        pen.drawText(c, streak, cx, y + rowH * 1.1f, pen.fit(streak, rowH * 0.38f, w * 0.9f), colors.muted, Typeface.DEFAULT);
        pen.fillRect(c, close.left, close.top + rowH * 0.08f, close.right, close.bottom - rowH * 0.08f, colors.key, rowH * 0.25f);
        pen.drawLabel(c, text[S_CANCEL], Pen.G_BACK, close, rowH * 0.4f, colors.keyText, Typeface.DEFAULT);
    }

    int target(float px, float py) {
        layout(view.getWidth(), view.getHeight());
        RectF close = closeRect();
        if (close.contains(px, py)) return 431;
        if (px < x || px > x + w || py < top || py > close.bottom + rowH * 0.4f) return 431;
        return 430;
    }

    String summary() {
        String[] text = view.text;
        StringBuilder sb = new StringBuilder(text[S_STATS]);
        int[] a = read();
        for (int level = 0; level < Sudoku.LEVELS; level++) {
            if (a[level * 4] == 0 && a[level * 4 + 1] == 0) continue;
            String[] cells = row(level, a);
            sb.append(". ").append(cells[0]).append(": ").append(text[S_PLAYED]).append(' ').append(cells[1]).append(", ").append(text[S_BEST]).append(' ').append(cells[2]).append(", ").append(text[S_AVERAGE]).append(' ').append(cells[3]);
        }
        return sb.append(". ").append(text[S_STREAK]).append(": ").append(Daily.streak()).toString();
    }

    Rect bounds(int id) {
        layout(view.getWidth(), view.getHeight());
        RectF close = closeRect();
        if (id == 431) return new Rect((int) close.left, (int) close.top, (int) close.right, (int) close.bottom);
        return new Rect((int) x, (int) top, (int) (x + w), (int) close.top);
    }

    void show() {
        open = true;
        view.invalidate();
        view.sendAccessibilityEvent(AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED);
    }

    void close() {
        open = false;
        view.invalidate();
        view.sendAccessibilityEvent(AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED);
    }
}
