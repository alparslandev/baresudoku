package com.baresudoku;

import android.graphics.Canvas;
import android.graphics.RectF;
import android.graphics.Typeface;
import android.view.accessibility.AccessibilityEvent;

import static com.baresudoku.Words.*;

final class Settings {
    final Menu menu;
    final BoardView view;
    final Game game;
    final String[] text;
    final Pen pen;
    final Colors colors;

    Settings(Menu menu) {
        this.menu = menu;
        view = menu.view;
        game = menu.game;
        text = menu.text;
        pen = menu.pen;
        colors = menu.colors;
    }

    static boolean owns(int t) {
        return t == 405 || t == 408 || t == 419 || (t >= 460 && t < 460 + Colors.THEMES);
    }

    void addRows(java.util.ArrayList<int[]> rows) {
        rows.add(new int[] {405, 408});
        rows.add(new int[] {419});
        int[] themes = new int[Colors.THEMES + 1];
        themes[0] = 441;
        for (int k = 0; k < Colors.THEMES; k++) themes[k + 1] = 460 + k;
        rows.add(themes);
    }

    String label(int id) {
        if (id == 405) return text[S_ERRORS] + ": " + text[game.showErrors ? S_ON : S_OFF];
        if (id == 408) return text[S_TIMER] + ": " + text[MainActivity.showTimer ? S_ON : S_OFF];
        if (id == 419) return text[S_LIMIT] + ": " + (game.limited ? String.valueOf(Game.MISTAKE_LIMIT) : text[S_OFF]);
        if (id == 441) return text[S_THEME];
        return id - 460 < Colors.PAPER + 1 ? text[S_THEME_NAME + id - 460] : text[S_THEME_LATER + id - 465];
    }

    int glyph(int id) {
        if (id == 405) return Pen.G_EYE;
        if (id == 408) return Pen.G_CLOCK;
        return Pen.G_HEART;
    }

    void act(int t) {
        if (t == 405) {
            game.showErrors = !game.showErrors;
            Saves.save();
            view.invalidate();
        } else if (t == 419) {
            game.limited = !game.limited;
            Saves.save();
            view.invalidate();
            view.sendAccessibilityEvent(AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED);
        } else if (t == 408) {
            MainActivity.showTimer = !MainActivity.showTimer;
            MainActivity.prefs.edit().putString("t", MainActivity.showTimer ? "1" : "0").apply();
            view.invalidate();
        } else {
            MainActivity.theme = t - 460;
            MainActivity.prefs.edit().putInt("th", MainActivity.theme).apply();
            view.applyColors();
            view.invalidate();
            view.sendAccessibilityEvent(AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED);
        }
    }

    private float themeDotW(float side) {
        float span = menu.panelW - 2 * side - menu.rowH * 0.1f;
        return Math.min(menu.rowH, span / (Colors.THEMES + 2.2f));
    }

    RectF themeItemRect(int row, int item, float side) {
        float ry = menu.rowY(row);
        float unit = themeDotW(side);
        float right = menu.panelX + menu.panelW - side - menu.rowH * 0.1f;
        if (item == 0) return new RectF(menu.panelX + side, ry, right - Colors.THEMES * unit, ry + menu.rowH);
        float dotX = right - (Colors.THEMES - item + 1) * unit;
        return new RectF(dotX, ry, dotX + unit, ry + menu.rowH);
    }

    void drawThemeRow(Canvas c, int row, float inset) {
        float ry = menu.rowY(row);
        float side = menu.rowH * 0.4f;
        pen.fillRect(c, menu.panelX + side, ry + inset, menu.panelX + menu.panelW - side, ry + menu.rowH - inset, colors.key, menu.rowH * 0.25f);
        RectF label = menu.itemRect(row, 0);
        String name = text[S_THEME] + ":";
        pen.drawText(c, name, label.centerX(), label.centerY(), pen.fit(name, menu.rowH * 0.4f, label.width() * 0.9f), colors.keyText, Typeface.DEFAULT);
        float unit = themeDotW(side);
        float dot = unit * 0.28f;
        for (int theme = 0; theme < Colors.THEMES; theme++) {
            RectF r = menu.itemRect(row, theme + 1);
            float dotX = r.centerX();
            float dotY = r.centerY();
            if (theme == MainActivity.theme) {
                float ring = dot + unit * 0.1f;
                pen.fillRect(c, dotX - ring, dotY - ring, dotX + ring, dotY + ring, colors.keyText, ring);
                ring -= unit * 0.045f;
                pen.fillRect(c, dotX - ring, dotY - ring, dotX + ring, dotY + ring, colors.key, ring);
            }
            pen.fillRect(c, dotX - dot, dotY - dot, dotX + dot, dotY + dot, colors.themeAccent(theme), dot);
            if (theme >= Colors.PAPER) {
                float paperDot = dot * 0.72f;
                pen.fillRect(c, dotX - paperDot, dotY - paperDot, dotX + paperDot, dotY + paperDot, Colors.FULL_BG[theme - Colors.PAPER], paperDot);
            }
        }
    }
}
