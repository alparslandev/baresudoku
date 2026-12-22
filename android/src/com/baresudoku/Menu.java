package com.baresudoku;

import android.graphics.Canvas;
import android.graphics.RectF;
import android.graphics.Typeface;
import android.os.SystemClock;
import android.view.accessibility.AccessibilityEvent;
import java.util.Locale;

import static com.baresudoku.Words.*;

final class Menu {
    static final int NEW_GAME = 418;
    static final int SETTINGS = 421;
    static final int BACK = 422;
    static final int BOARD = 424;
    static final int PAGE_MAIN = 0;
    static final int PAGE_LEVELS = 1;
    static final int PAGE_SETTINGS = 2;
    final BoardView view;
    final Game game;
    final Words words;
    final String[] text;
    final Pen pen;
    final Colors colors;
    final Layout layout;
    boolean open;
    int page;
    float panelX;
    float panelW;
    float top;
    float rowH;
    float titleH;
    int rowCount;
    int[][] spec = new int[0][];

    Menu(BoardView view) {
        this.view = view;
        game = view.game;
        words = view.words;
        text = view.text;
        pen = view.pen;
        colors = view.colors;
        layout = view.layout;
    }

    boolean cancellable() {
        return game.active && !game.solved;
    }

    int[][] buildSpec() {
        boolean solved = game.active && game.solved;
        java.util.ArrayList<int[]> rows = new java.util.ArrayList<>();
        if (page == PAGE_LEVELS) {
            for (int level = 0; level < 5; level++) rows.add(!Daily.menu && Saves.hasHalf(level) ? new int[] {400 + level, 470 + level} : new int[] {400 + level});
            if (cancellable()) rows.add(new int[] {406});
            rows.add(new int[] {BACK});
        } else if (page == PAGE_SETTINGS) {
            rows.add(new int[] {405, 408});
            rows.add(new int[] {419});
            int[] themes = new int[Colors.THEMES + 1];
            themes[0] = 441;
            for (int k = 0; k < Colors.THEMES; k++) themes[k + 1] = 460 + k;
            rows.add(themes);
            rows.add(new int[] {BACK});
        } else if (solved) {
            if (Review.offered) rows.add(new int[] {413});
            rows.add(new int[] {412});
            rows.add(new int[] {NEW_GAME});
            if (Flavor.board()) rows.add(new int[] {BOARD});
            rows.add(new int[] {411});
        } else {
            rows.add(new int[] {NEW_GAME});
            if (Flavor.board()) rows.add(new int[] {BOARD});
            rows.add(new int[] {411});
            rows.add(new int[] {409});
            rows.add(new int[] {SETTINGS});
            if (cancellable()) rows.add(new int[] {407});
        }
        return rows.toArray(new int[0][]);
    }

    private boolean titleDated() {
        boolean solved = game.active && game.solved;
        if (page == PAGE_LEVELS) return Daily.menu;
        return page == PAGE_MAIN && solved && !Daily.date.isEmpty();
    }

    private int titleLines() {
        boolean main = page == PAGE_MAIN;
        boolean solved = main && game.active && game.solved;
        return 1 + (solved ? 1 : 0) + (titleDated() ? 1 : 0) + (main && bestLine() != null ? 1 : 0) + (solved && game.limited ? 1 : 0);
    }

    private String bestLine() {
        if (!game.active || !game.solved) return null;
        int best = Stats.read()[game.level * 4 + 3];
        return best > 0 ? text[S_BEST] + ": " + clock(best * 1000L) : null;
    }

    void arrange(int w, int h) {
        float base = Math.min(w - layout.insetL - layout.insetR, h - layout.insetT - layout.insetB);
        panelW = base * 0.82f;
        spec = view.buildMenuSpec();
        rowCount = spec.length;
        float span = 0;
        for (int[] row : spec) span += view.rowScale(row[0]);
        float titleRows = 0.4f + titleLines() * 0.6f;
        rowH = Math.min(base * 0.095f, (h - layout.insetT - layout.insetB) * 0.94f / (titleRows + span + 0.4f));
        titleH = rowH * titleRows;
        float total = titleH + span * rowH + rowH * 0.4f;
        panelX = layout.insetL + (w - layout.insetL - layout.insetR - panelW) / 2;
        top = layout.insetT + (h - layout.insetT - layout.insetB - total) / 2;
    }

    private float rowY(int row) {
        float y = top + titleH;
        for (int k = 0; k < row && k < spec.length; k++) y += view.rowScale(spec[k][0]) * rowH;
        return y;
    }

    RectF itemRect(int row, int item) {
        int n = spec[row].length;
        float side = rowH * 0.4f;
        if (spec[row][0] == 441) return themeItemRect(row, item, side);
        float gap = rowH * 0.12f;
        float itemW = (panelW - 2 * side - gap * (n - 1)) / n;
        float itemX = panelX + side + item * (itemW + gap);
        float ry = rowY(row);
        return new RectF(itemX, ry, itemX + itemW, ry + rowH * view.rowScale(spec[row][0]));
    }

    private float themeDotW(float side) {
        float span = panelW - 2 * side - rowH * 0.1f;
        return Math.min(rowH, span / (Colors.THEMES + 2.2f));
    }

    private RectF themeItemRect(int row, int item, float side) {
        float ry = rowY(row);
        float unit = themeDotW(side);
        float right = panelX + panelW - side - rowH * 0.1f;
        if (item == 0) return new RectF(panelX + side, ry, right - Colors.THEMES * unit, ry + rowH);
        float dotX = right - (Colors.THEMES - item + 1) * unit;
        return new RectF(dotX, ry, dotX + unit, ry + rowH);
    }

    private void drawThemeRow(Canvas c, int row, float inset) {
        float ry = rowY(row);
        float side = rowH * 0.4f;
        pen.fillRect(c, panelX + side, ry + inset, panelX + panelW - side, ry + rowH - inset, colors.key, rowH * 0.25f);
        RectF label = itemRect(row, 0);
        String name = text[S_THEME] + ":";
        pen.drawText(c, name, label.centerX(), label.centerY(), pen.fit(name, rowH * 0.4f, label.width() * 0.9f), colors.keyText, Typeface.DEFAULT);
        float unit = themeDotW(side);
        float dot = unit * 0.28f;
        for (int theme = 0; theme < Colors.THEMES; theme++) {
            RectF r = itemRect(row, theme + 1);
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

    private String dateText(String day) {
        return java.text.DateFormat.getDateInstance(java.text.DateFormat.LONG, Locale.getDefault()).format(Daily.parseDate(day).getTime());
    }

    String[] titleTexts() {
        boolean main = page == PAGE_MAIN;
        boolean solved = main && game.active && game.solved;
        String[] lines = new String[titleLines()];
        int k = 0;
        if (page == PAGE_LEVELS) lines[k++] = text[Daily.menu ? S_DAILY : S_NEW];
        else if (page == PAGE_SETTINGS) lines[k++] = text[S_SETTINGS];
        else lines[k++] = game.active && game.lost() ? words.mistakesLine() : text[solved ? S_SOLVED : S_TITLE];
        if (solved) lines[k++] = words.levelText() + "  " + clock(game.time(0));
        if (titleDated()) lines[k++] = dateText(solved ? Daily.date : Daily.today());
        String best = main ? bestLine() : null;
        if (best != null) lines[k++] = best;
        if (solved && game.limited) lines[k++] = words.mistakesLine();
        return lines;
    }

    void draw(Canvas c) {
        c.drawColor(colors.dim);
        arrange(view.getWidth(), view.getHeight());
        float bottom = rowY(rowCount) + rowH * 0.4f;
        pen.fillRect(c, panelX, top, panelX + panelW, bottom, colors.panel, rowH * 0.3f);
        boolean solved = game.active && game.solved;
        float cx = panelX + panelW / 2;
        String[] lines = titleTexts();
        float y = top + rowH * 0.7f;
        pen.drawText(c, lines[0], cx, y, pen.fit(lines[0], rowH * 0.5f, panelW * 0.9f), colors.keyText, Typeface.DEFAULT_BOLD);
        for (int k = 1; k < lines.length; k++) {
            y += rowH * 0.6f;
            boolean result = solved && k == 1;
            pen.drawText(c, lines[k], cx, y, pen.fit(lines[k], rowH * (result ? 0.38f : 0.34f), panelW * 0.9f), result ? colors.accent : colors.muted, Typeface.DEFAULT);
        }
        float inset = rowH * 0.08f;
        for (int row = 0; row < rowCount; row++) {
            if (spec[row][0] == 441) {
                drawThemeRow(c, row, inset);
                continue;
            }
            for (int item = 0; item < spec[row].length; item++) {
                int id = spec[row][item];
                RectF r = itemRect(row, item);
                String label = view.menuLabel(id);
                if (view.menuText(id)) {
                    if (label != null) pen.drawText(c, label, cx, r.centerY(), pen.fit(label, r.height() * 0.5f, panelW * 0.9f), view.menuTextColor(id), Typeface.DEFAULT);
                    continue;
                }
                boolean strong = view.menuStrong(id);
                pen.fillRect(c, r.left, r.top + inset, r.right, r.bottom - inset, strong ? colors.accent : colors.key, rowH * 0.25f);
                pen.drawLabel(c, label, view.menuGlyph(id), r, rowH * 0.4f, strong ? colors.bg : colors.keyText, strong ? Typeface.DEFAULT_BOLD : Typeface.DEFAULT);
            }
        }
    }

    int target(float px, float py) {
        arrange(view.getWidth(), view.getHeight());
        float bottom = rowY(rowCount) + rowH * 0.4f;
        if (px < panelX || px > panelX + panelW || py < top || py > bottom) return 499;
        for (int row = 0; row < rowCount; row++) {
            for (int item = 0; item < spec[row].length; item++) {
                if (itemRect(row, item).contains(px, py)) return spec[row][item];
            }
        }
        return -1;
    }

    void showPage(int next) {
        page = next;
        view.invalidate();
        view.sendAccessibilityEvent(AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED);
    }

    void action(int t) {
        if (t == NEW_GAME) {
            Daily.menu = false;
            showPage(PAGE_LEVELS);
        } else if (t == SETTINGS) {
            showPage(PAGE_SETTINGS);
        } else if (t == BOARD) {
            Flavor.openBoard(view.host);
        } else if (t == BACK || (t == 499 && page != PAGE_MAIN)) {
            showPage(PAGE_MAIN);
        } else if (t >= 400 && t < 405) {
            startGame(t - 400);
        } else if (t >= 470 && t < 475 && !Daily.menu) {
            if (Saves.resumeHalf(t - 470)) hide();
            else view.invalidate();
        } else if (t == 405) {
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
        } else if (t == 409) {
            Daily.menu = true;
            showPage(PAGE_LEVELS);
        } else if (t >= 460 && t < 460 + Colors.THEMES) {
            MainActivity.theme = t - 460;
            MainActivity.prefs.edit().putInt("th", MainActivity.theme).apply();
            view.applyColors();
            view.invalidate();
            view.sendAccessibilityEvent(AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED);
        } else if (t == 411) {
            view.stats.show();
        } else if (t == 412 && game.active && game.solved) {
            view.host.share(shareText());
        } else if (t == 413 && game.active && game.solved) {
            Review.tapped(view.host);
        } else if (t == 406 && cancellable()) {
            game.restart();
            Saves.save();
            hide();
        } else if ((t == 407 || t == 499) && cancellable()) {
            hide();
        }
    }

    private String shareText() {
        String result = words.levelText() + " \u00b7 " + clock(game.time(0));
        if (!Daily.date.isEmpty()) return text[S_DAILY] + " " + dateText(Daily.date) + " \u00b7 " + result + "\n" + SITE + words.langPath + "daily/";
        return text[S_TITLE] + " \u00b7 " + result + "\n" + SITE + words.langPath + "?p=" + digits(game.given);
    }

    private void startGame(int level) {
        if (MainActivity.pendingLevel >= 0) return;
        open = false;
        page = PAGE_MAIN;
        view.stats.open = false;
        view.timer.idle = false;
        game.pause(SystemClock.elapsedRealtime());
        view.timer.stop();
        view.wasGenerating = true;
        view.host.generate(level, Daily.menu);
        view.invalidate();
        view.sendAccessibilityEvent(AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED);
    }

    void show() {
        open = true;
        page = PAGE_MAIN;
        game.pause(SystemClock.elapsedRealtime());
        view.timer.stop();
        view.invalidate();
        view.sendAccessibilityEvent(AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED);
    }

    void hide() {
        open = false;
        page = PAGE_MAIN;
        view.stats.open = false;
        view.timer.idle = false;
        view.timer.awake.input(SystemClock.elapsedRealtime());
        view.timer.resume();
        view.sendAccessibilityEvent(AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED);
    }

    String label(int id) {
        if (id < 405) return words.levelName(id - 400);
        if (id == 405) return text[S_ERRORS] + ": " + text[game.showErrors ? S_ON : S_OFF];
        if (id == 408) return text[S_TIMER] + ": " + text[MainActivity.showTimer ? S_ON : S_OFF];
        if (id == 419) return text[S_LIMIT] + ": " + (game.limited ? String.valueOf(Game.MISTAKE_LIMIT) : text[S_OFF]);
        if (id == 409) return text[S_DAILY];
        if (id == NEW_GAME) return text[S_NEW];
        if (id == SETTINGS) return text[S_SETTINGS];
        if (id == BACK) return text[S_CANCEL];
        if (id == BOARD) return text[S_LEADERBOARD];
        if (id == 411) return text[S_STATS];
        if (id == 412) return text[S_SHARE];
        if (id == 413) return text[S_RATE];
        if (id == 441) return text[S_THEME];
        if (id >= 470 && id < 475) return text[S_RESUME];
        if (id >= 460) return id - 460 < Colors.PAPER + 1 ? text[S_THEME_NAME + id - 460] : text[S_THEME_LATER + id - 465];
        return text[id == 406 ? S_RESTART : S_CANCEL];
    }

    int glyph(int id) {
        if (id == 413) return Pen.G_STAR;
        if (id == 412) return Pen.G_SHARE;
        if (id == NEW_GAME) return Pen.G_PLUS;
        if (id == 411) return Pen.G_CHART;
        if (id == 409) return Pen.G_CALENDAR;
        if (id == SETTINGS) return Pen.G_GEAR;
        if (id == BOARD) return Pen.G_TROPHY;
        if (id == 407) return Pen.G_BACK;
        if (id == BACK) return Pen.G_BACK;
        if (id == 406) return Pen.G_RESTORE;
        if (id == 405) return Pen.G_EYE;
        if (id == 408) return Pen.G_CLOCK;
        if (id == 419) return Pen.G_HEART;
        return Pen.G_NONE;
    }
}
