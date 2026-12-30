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
    static final int CLASSIC = 425;
    static final int CAT = 436;
    static final int CARDS = 437;
    static final int MEOW = 438;
    static final int MORE = 439;
    static final float MORE_SCALE = 1;
    static final float GAME_SCALE = 2.3f;
    static final String CAT_URL = "https://play.google.com/store/apps/details?id=com.devdiscipline.kediyapmadi";
    static final String CARDS_URL = "https://links.devdiscipline.com/baresolitaire";
    static final String MEOW_URL = "https://links.devdiscipline.com/nowormeow";
    static final int PREV_DAY = 415;
    static final int NEXT_DAY = 416;
    static final int VARIANTS = 417;
    static final int MONTH = 490;
    static final int DAY = 500;
    static final int WEEK = 7;
    static final int VARIANT_BACK = 453;
    static final int[] VARIANT_IDS = {450, 451, 452, 454};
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
    boolean variantsOpen;
    int cursor;
    boolean cursorShown;
    int page;
    float panelX;
    float panelW;
    float top;
    float rowH;
    float titleH;
    int rowCount;
    int[][] spec = new int[0][];
    final Settings settings;
    final OtherGames others;

    Menu(BoardView view) {
        this.view = view;
        game = view.game;
        words = view.words;
        text = view.text;
        pen = view.pen;
        colors = view.colors;
        layout = view.layout;
        settings = new Settings(this);
        others = new OtherGames(view);
    }

    boolean cancellable() {
        return game.active && !game.solved;
    }

    int[][] buildSpec() {
        boolean solved = game.active && game.solved;
        java.util.ArrayList<int[]> rows = new java.util.ArrayList<>();
        if (variantsOpen) {
            for (int k = 0; k < VARIANT_IDS.length; k++) if (MainActivity.variantOpen(VARIANT_ORDER[k])) rows.add(new int[] {VARIANT_IDS[k]});
            rows.add(new int[] {VARIANT_BACK});
            return rows.toArray(new int[0][]);
        }
        if (page == PAGE_LEVELS) {
            boolean variants = MainActivity.variantOpen(MainActivity.menuKind);
            int levels = variants ? Variant.LEVELS : Sudoku.LEVELS;
            if (Daily.menu) addMonth(rows);
            if (!Daily.menu || !Daily.locked()) for (int level = 0; level < levels; level++) rows.add(!variants && !Daily.menu && Saves.hasHalf(level) ? new int[] {400 + level, 470 + level} : new int[] {400 + level});
            if (!Daily.menu) rows.add(variants ? new int[] {CLASSIC, VARIANTS} : new int[] {VARIANTS});
            if (cancellable() && !(Daily.menu && Daily.locked())) rows.add(new int[] {406});
            rows.add(new int[] {BACK});
        } else if (page == PAGE_SETTINGS) {
            settings.addRows(rows);
            rows.add(new int[] {BACK});
        } else if (solved) {
            rows.add(new int[] {412});
            if (Review.rateShown()) rows.add(new int[] {413});
            rows.add(new int[] {NEW_GAME});
            if (Flavor.board()) rows.add(new int[] {BOARD});
            rows.add(new int[] {411});
        } else {
            rows.add(new int[] {SETTINGS});
            rows.add(new int[] {NEW_GAME});
            if (Flavor.board()) rows.add(new int[] {BOARD});
            rows.add(new int[] {411});
            rows.add(new int[] {409});
            if (cancellable()) rows.add(new int[] {407});
            rows.add(new int[] {MORE});
            rows.add(linksToPlay() ? new int[] {CAT, CARDS, MEOW} : new int[] {CARDS, MEOW});
        }
        return rows.toArray(new int[0][]);
    }

    private static boolean linksToPlay() {
        return Flavor.linksToPlay() && !MainActivity.questBuild;
    }

    private static void addMonth(java.util.ArrayList<int[]> rows) {
        rows.add(new int[] {PREV_DAY, MONTH, NEXT_DAY});
        for (int first = 1, last = Daily.monthLength(); first <= last; first += WEEK) {
            int[] row = new int[Math.min(WEEK, last - first + 1)];
            for (int k = 0; k < row.length; k++) row[k] = DAY + first + k;
            rows.add(row);
        }
    }

    static boolean game(int id) {
        return id >= CAT && id <= MEOW;
    }

    boolean daily(int id) {
        return id == PREV_DAY || id == NEXT_DAY || id > DAY;
    }

    String dailySpoken(int id) {
        if (id < DAY) return monthText(Daily.shift(Daily.month, id == PREV_DAY ? -1 : 31));
        String day = Daily.dayAt(id - DAY), mark = Daily.mark(day);
        return mark.isEmpty() ? dateText(day) : dateText(day) + " " + mark;
    }

    private static String monthText(String day) {
        Locale locale = Locale.getDefault();
        return new java.text.SimpleDateFormat(android.text.format.DateFormat.getBestDateTimePattern(locale, "yMMMM"), locale).format(Daily.parseDate(day).getTime());
    }

    private static String marked(String line, String mark) {
        return mark.isEmpty() ? line : line + " " + mark;
    }

    private boolean titleDated() {
        if (variantsOpen) return false;
        boolean solved = game.active && game.solved;
        if (page == PAGE_LEVELS) return Daily.menu;
        return page == PAGE_MAIN && solved && !Daily.date.isEmpty();
    }

    private int titleLines() {
        if (variantsOpen) return 1;
        boolean main = page == PAGE_MAIN;
        boolean solved = main && game.active && game.solved;
        return 1 + (solved ? 1 : 0) + (titleDated() ? 1 : 0) + (main && bestLine() != null ? 1 : 0) + (solved ? 1 : 0);
    }

    private String bestLine() {
        if (!game.active || !game.solved || MainActivity.variant != null) return null;
        int best = Stats.bestBefore(game.level, Stats.read()[game.level * 4 + 3]);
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

    float rowY(int row) {
        float y = top + titleH;
        for (int k = 0; k < row && k < spec.length; k++) y += view.rowScale(spec[k][0]) * rowH;
        return y;
    }

    RectF itemRect(int row, int item) {
        int n = spec[row].length;
        float side = rowH * 0.4f;
        if (spec[row][0] == 441) return settings.themeItemRect(row, item, side);
        if (spec[row][0] == SETTINGS) return new RectF(panelX, top, panelX + rowH * 1.5f, top + titleH);
        float gap = rowH * (game(spec[row][0]) ? 0.24f : 0.12f);
        if (spec[row][0] == PREV_DAY) {
            float arrow = rowH * 1.4f, left = panelX + side, right = panelX + panelW - side, y = rowY(row);
            return item == 0 ? new RectF(left, y, left + arrow, y + rowH) : item == 1 ? new RectF(left + arrow, y, right - arrow, y + rowH) : new RectF(right - arrow, y, right, y + rowH);
        }
        if (spec[row][0] > DAY) n = WEEK;
        float itemW = (panelW - 2 * side - gap * (n - 1)) / n;
        float itemX = panelX + side + item * (itemW + gap);
        float ry = rowY(row);
        return new RectF(itemX, ry, itemX + itemW, ry + rowH * view.rowScale(spec[row][0]));
    }

    private String dateText(String day) {
        return java.text.DateFormat.getDateInstance(java.text.DateFormat.LONG, Locale.getDefault()).format(Daily.parseDate(day).getTime());
    }

    String[] titleTexts() {
        boolean main = page == PAGE_MAIN;
        boolean solved = main && game.active && game.solved;
        if (variantsOpen) return new String[] {text[S_VARIANTS]};
        String[] lines = new String[titleLines()];
        int k = 0;
        if (page == PAGE_LEVELS) lines[k++] = Daily.menu ? text[S_DAILY] : MainActivity.variantOpen(MainActivity.menuKind) ? text[S_VARIANT_NAME + MainActivity.menuKind] : text[S_NEW];
        else if (page == PAGE_SETTINGS) lines[k++] = text[S_SETTINGS];
        else lines[k++] = game.active && game.lost() ? words.mistakesLine() : text[solved ? S_SOLVED : S_TITLE];
        if (solved) lines[k++] = (MainActivity.variant != null ? words.gameName() + " \u00b7 " : "") + words.levelText() + "  " + clock(game.time(0));
        if (titleDated()) lines[k++] = marked(dateText(solved ? Daily.date : Daily.day), Daily.mark(solved ? Daily.date : Daily.day));
        String best = main ? bestLine() : null;
        if (best != null) lines[k++] = best;
        if (solved) lines[k++] = game.limited ? words.mistakesLine() : text[S_MISTAKES] + ": " + game.slips;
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
                settings.drawThemeRow(c, row, inset);
                continue;
            }
            for (int item = 0; item < spec[row].length; item++) {
                int id = spec[row][item];
                RectF r = itemRect(row, item);
                String label = view.menuLabel(id);
                if (view.menuText(id)) {
                    if (label != null) pen.drawText(c, label, cx, r.centerY(), pen.fit(label, r.height() * (id == MONTH || id == MORE ? 0.4f : 0.5f), Math.min(panelW * 0.9f, r.width())), view.menuTextColor(id), id == MONTH ? Typeface.DEFAULT_BOLD : Typeface.DEFAULT);
                    continue;
                }
                if (id == SETTINGS) {
                    pen.drawGlyph(c, Pen.G_GEAR, r.left + rowH * 0.7f, top + rowH * 0.7f, rowH * 0.34f, colors.keyText);
                    continue;
                }
                if (game(id)) {
                    others.draw(c, id - CAT, label, r, rowH);
                    continue;
                }
                boolean strong = view.menuStrong(id);
                if (id > DAY) {
                    drawDay(c, id, r, inset, strong);
                    continue;
                }
                pen.fillRect(c, r.left, r.top + inset, r.right, r.bottom - inset, strong ? colors.accent : colors.key, rowH * 0.25f);
                pen.drawLabel(c, label, view.menuGlyph(id), r, rowH * 0.4f, strong ? colors.bg : enabled(id) ? colors.keyText : colors.muted, strong ? Typeface.DEFAULT_BOLD : Typeface.DEFAULT);
            }
        }
        if (cursorShown) {
            cursor = Math.max(0, Math.min(flatCount() - 1, cursor));
            RectF ring = flatRect(cursor);
            if (ring != null) pen.strokeRect(c, new RectF(ring.left, ring.top + inset, ring.right, ring.bottom - inset), colors.accent, rowH * 0.06f, rowH * 0.25f);
        }
    }

    private void drawDay(Canvas c, int id, RectF r, float inset, boolean strong) {
        String day = Daily.dayAt(id - DAY), mark = Daily.mark(day), number = Integer.toString(id - DAY);
        boolean on = enabled(id), today = day.equals(Daily.today());
        int ink = strong ? colors.bg : on ? colors.keyText : colors.muted;
        if (on) pen.fillRect(c, r.left, r.top + inset, r.right, r.bottom - inset, strong ? colors.accent : colors.key, rowH * 0.2f);
        pen.drawText(c, number, r.centerX(), r.centerY() - (mark.isEmpty() ? 0 : rowH * 0.13f), rowH * 0.36f, ink, today ? Typeface.DEFAULT_BOLD : Typeface.DEFAULT);
        if (!mark.isEmpty()) pen.drawText(c, mark, r.centerX(), r.centerY() + rowH * 0.22f, rowH * 0.27f, strong ? colors.bg : colors.accent, Typeface.DEFAULT_BOLD);
        if (today && !strong) pen.strokeRect(c, new RectF(r.left, r.top + inset, r.right, r.bottom - inset), colors.accent, rowH * 0.04f, rowH * 0.2f);
    }

    private int step(int from, int dir) {
        int next = from + (dir == 0 || dir == 2 ? -1 : 1);
        RectF here = dir < 2 && page == PAGE_LEVELS && Daily.menu ? flatRect(from) : null;
        if (here == null) return next;
        float nearest = Float.MAX_VALUE;
        next = from;
        for (int k = 0, n = flatCount(); k < n; k++) {
            RectF there = flatRect(k);
            float down = dir == 1 ? there.top - here.top : here.top - there.top;
            if (down < 1) continue;
            float far = down * 1000 + Math.abs(there.centerX() - here.centerX());
            if (far < nearest) {
                nearest = far;
                next = k;
            }
        }
        return next;
    }

    int flatCount() {
        int count = 0;
        for (int[] row : spec) for (int id : row) if (!view.menuText(id)) count++;
        return count;
    }

    int flatTarget(int index) {
        for (int row = 0; row < rowCount; row++) {
            for (int item = 0; item < spec[row].length; item++) {
                if (view.menuText(spec[row][item])) continue;
                if (index-- == 0) return spec[row][item];
            }
        }
        return -1;
    }

    private RectF flatRect(int index) {
        for (int row = 0; row < rowCount; row++) {
            for (int item = 0; item < spec[row].length; item++) {
                if (view.menuText(spec[row][item])) continue;
                if (index-- == 0) return itemRect(row, item);
            }
        }
        return null;
    }

    void moveCursor(int dir) {
        arrange(view.getWidth(), view.getHeight());
        cursor = Math.max(0, Math.min(flatCount() - 1, step(cursor, dir)));
        cursorShown = true;
        view.invalidate();
    }

    int cursorTarget() {
        arrange(view.getWidth(), view.getHeight());
        cursor = Math.max(0, Math.min(flatCount() - 1, cursor));
        return flatTarget(cursor);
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
        cursor = 0;
        view.invalidate();
        view.sendAccessibilityEvent(AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED);
    }

    boolean enabled(int id) {
        if (id == PREV_DAY) return Daily.canTurn(-1);
        if (id == NEXT_DAY) return Daily.canTurn(1);
        if (id > DAY) return Daily.dayAt(id - DAY).compareTo(Daily.today()) <= 0;
        return true;
    }

    static int variantOf(int id) {
        for (int k = 0; k < VARIANT_IDS.length; k++) if (VARIANT_IDS[k] == id) return VARIANT_ORDER[k];
        return -1;
    }

    void closeVariants() {
        variantsOpen = false;
        cursor = 0;
        page = PAGE_LEVELS;
        view.invalidate();
        view.sendAccessibilityEvent(AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED);
    }

    void action(int t) {
        if (variantsOpen) {
            int kind = variantOf(t);
            if (MainActivity.variantOpen(kind)) {
                MainActivity.menuKind = kind;
                Daily.menu = false;
            }
            if (kind >= 0 || t == VARIANT_BACK || t == 499) closeVariants();
            return;
        }
        if (t == NEW_GAME) {
            Daily.menu = false;
            showPage(PAGE_LEVELS);
        } else if (t == CLASSIC) {
            MainActivity.menuKind = -1;
            showPage(PAGE_LEVELS);
        } else if (t == VARIANTS && !Daily.menu) {
            variantsOpen = true;
            cursor = 0;
            view.invalidate();
            view.sendAccessibilityEvent(AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED);
        } else if (Daily.menu && daily(t)) {
            if (!enabled(t)) return;
            if (t > DAY) Daily.day = Daily.dayAt(t - DAY);
            else Daily.turn(t == PREV_DAY ? -1 : 1);
            view.invalidate();
            view.sendAccessibilityEvent(AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED);
        } else if (t == SETTINGS) {
            showPage(PAGE_SETTINGS);
        } else if (game(t)) {
            view.host.open(t == CAT ? CAT_URL : (t == CARDS ? CARDS_URL : MEOW_URL) + (linksToPlay() ? "?from=sudoku" : ""));
        } else if (t == BOARD) {
            Flavor.openBoard(view.host);
        } else if (t == BACK || (t == 499 && page != PAGE_MAIN)) {
            showPage(PAGE_MAIN);
        } else if (t >= 400 && t < 405) {
            startGame(t - 400);
        } else if (t >= 470 && t < 475 && !Daily.menu && MainActivity.menuKind < 0) {
            if (Saves.resumeHalf(t - 470)) hide();
            else view.invalidate();
        } else if (Settings.owns(t)) {
            settings.act(t);
        } else if (t == 409) {
            openDaily(Daily.today());
        } else if (t == 411) {
            view.stats.show();
        } else if (t == 412 && game.active && game.solved) {
            view.host.share(shareText());
        } else if (t == 413 && game.active && game.solved) {
            Review.tapped(view.host);
        } else if (t == 406 && cancellable()) {
            game.restart();
            MainActivity.ranked = false;
            Saves.save();
            hide();
        } else if ((t == 407 || t == 499) && cancellable()) {
            hide();
        }
    }

    private String shareText() {
        String result = words.levelText() + " \u00b7 " + clock(game.time(0));
        if (MainActivity.variant != null) return words.gameName() + " \u00b7 " + result + "\n" + SITE + words.langPath;
        if (!Daily.date.isEmpty()) return text[S_DAILY] + " " + dateText(Daily.date) + " \u00b7 " + result + "\n" + SITE + words.langPath + "daily/" + (Daily.archive ? "?d=" + Daily.date : "");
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
        view.host.generate(level);
        view.invalidate();
        view.sendAccessibilityEvent(AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED);
    }

    void show() {
        open = true;
        cursor = 0;
        variantsOpen = false;
        page = PAGE_MAIN;
        game.pause(SystemClock.elapsedRealtime());
        view.timer.stop();
        view.invalidate();
        view.sendAccessibilityEvent(AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED);
    }

    private void openDaily(String day) {
        Daily.menu = true;
        MainActivity.menuKind = -1;
        Daily.select(day);
        showPage(PAGE_LEVELS);
        cursor = Integer.parseInt(day.substring(8)) + 1;
    }

    void showDaily(String day) {
        view.stats.open = false;
        show();
        openDaily(day);
    }

    void hide() {
        open = false;
        variantsOpen = false;
        page = PAGE_MAIN;
        view.stats.open = false;
        view.timer.idle = false;
        view.timer.awake.input(SystemClock.elapsedRealtime());
        view.timer.resume();
        view.sendAccessibilityEvent(AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED);
    }

    String label(int id) {
        if (id < 405) return words.levelName(id - 400);
        if (id == 405 || id == 408 || id == 419 || id == 441) return settings.label(id);
        if (id == 409) return text[S_DAILY];
        if (id == CLASSIC) return text[S_PLAY];
        if (id == VARIANTS) return text[S_VARIANTS];
        if (variantOf(id) >= 0) return text[S_VARIANT_NAME + variantOf(id)];
        if (id == PREV_DAY || id == NEXT_DAY) return id == PREV_DAY ? "\u2039" : "\u203a";
        if (id == MONTH) return monthText(Daily.month) + " \u00b7 " + Daily.monthSolved() + "/" + Daily.monthLength();
        if (id > DAY) return Integer.toString(id - DAY);
        if (id == NEW_GAME) return text[S_NEW];
        if (id == SETTINGS) return text[S_SETTINGS];
        if (id == BACK) return text[S_CANCEL];
        if (id == BOARD) return text[S_LEADERBOARD];
        if (id == CAT) return words.langPath.equals("tr/") ? "Kedi Yapmad\u0131" : "Cat Didn\u2019t Do It";
        if (id == CARDS) return "Bare Solitaire";
        if (id == MEOW) return "Now or Meow";
        if (id == MORE) return text[S_MORE];
        if (id == 411) return text[S_STATS];
        if (id == 412) return text[S_SHARE];
        if (id == 413) return text[S_RATE];
        if (id >= 470 && id < 475) return text[S_RESUME];
        if (id >= 460) return settings.label(id);
        return text[id == 406 ? S_RESTART : S_CANCEL];
    }

    int glyph(int id) {
        if (id == 413) return Pen.G_STAR;
        if (id == 412) return Pen.G_SHARE;
        if (id == NEW_GAME) return Pen.G_PLUS;
        if (id == CLASSIC) return Pen.G_PLAY;
        if (id == 411) return Pen.G_CHART;
        if (id == 409) return Pen.G_CALENDAR;
        if (id == SETTINGS) return Pen.G_GEAR;
        if (id == BOARD) return Pen.G_TROPHY;
        if (id == 407) return Pen.G_BACK;
        if (id == BACK) return Pen.G_BACK;
        if (id == 406) return Pen.G_RESTORE;
        if (id == 405 || id == 408 || id == 419) return settings.glyph(id);
        return Pen.G_NONE;
    }
}
