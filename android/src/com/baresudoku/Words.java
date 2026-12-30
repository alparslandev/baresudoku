package com.baresudoku;

import android.os.LocaleList;
import java.util.Locale;

final class Words {
    static final int S_UNDO = 4;
    static final int S_ERASE = 5;
    static final int S_NOTE = 6;
    static final int S_FILL = 7;
    static final int S_HINT = 8;
    static final int S_NEW = 9;
    static final int S_ERRORS = 10;
    static final int S_ON = 11;
    static final int S_OFF = 12;
    static final int S_CANCEL = 13;
    static final int S_SOLVED = 14;
    static final int S_PREPARING = 15;
    static final int S_WRONG = 16;
    static final int S_NAKED = 17;
    static final int S_ROW = 18;
    static final int S_COL = 19;
    static final int S_BOX = 20;
    static final int S_AGAIN = 21;
    static final int S_TECH = 22;
    static final int S_TITLE = 28;
    static final int S_RESTART = 29;
    static final int S_ROWLABEL = 30;
    static final int S_COLLABEL = 31;
    static final int S_LEFT = 32;
    static final int S_TECH_EXTRA = 33;
    static final int S_MASTER = S_TECH_EXTRA + Sudoku.TECH_COUNT - 7;
    static final int S_DAILY = S_MASTER + 1;
    static final int S_SHARE = S_MASTER + 2;
    static final int S_PLAY = S_MASTER + 3;
    static final int S_STATS = S_MASTER + 4;
    static final int S_PLAYED = S_MASTER + 5;
    static final int S_BEST = S_MASTER + 6;
    static final int S_AVERAGE = S_MASTER + 7;
    static final int S_STREAK = S_MASTER + 8;
    static final int S_EXPLAIN = S_MASTER + 9;
    static final int S_TIMER = S_MASTER + 10;
    static final int S_COLOR = S_MASTER + 11;
    static final int S_CORNER = S_MASTER + 12;
    static final int S_RATE = S_MASTER + 13;
    static final int S_THEME = S_MASTER + 14;
    static final int S_THEME_NAME = S_MASTER + 15;
    static final int S_LIMIT = S_MASTER + 20;
    static final int S_MISTAKES = S_MASTER + 21;
    static final int S_RESUME = S_MASTER + 22;
    static final int S_SETTINGS = S_MASTER + 23;
    static final int S_THEME_LATER = S_MASTER + 24;
    static final int S_FINISH = S_MASTER + 27;
    static final int S_REDO = S_MASTER + 28;
    static final int S_LEADERBOARD = S_MASTER + 29;
    static final int S_PREV_DAY = S_MASTER + 30;
    static final int S_NEXT_DAY = S_MASTER + 31;
    static final int S_VARIANTS = S_MASTER + 32;
    static final int S_DIAG = S_MASTER + 33;
    static final int S_REVEAL = S_MASTER + 34;
    static final int S_CAGE = S_MASTER + 35;
    static final int S_MORE = S_MASTER + 36;
    static final int S_VARIANT_NAME = S_MASTER + 37;
    static final int[] VARIANT_ORDER = {Variant.KIND_KILLER, Variant.KIND_DIAGONAL, Variant.KIND_MINI, Variant.KIND_TINY};
    static final String SITE = "https://baresudoku.com/";
    static final String[] EN = {"Easy", "Medium", "Hard", "Expert", "Undo", "Erase", "Notes", "Fill notes", "Hint",
        "New game", "Show mistakes", "On", "Off", "Cancel", "Solved!", "Preparing…", "This digit is wrong",
        "Only one candidate here: #", "Only place for # in this row", "Only place for # in this column",
        "Only place for # in this box", "Tap hint again to place it", "Locked candidates", "Pair or triple",
        "X-Wing", "Y-Wing", "Swordfish", "XYZ-Wing", "Bare Sudoku", "Restart", "Row", "Column", "# left",
        "Skyscraper", "2-String Kite", "W-Wing", "Unique Rectangle",
        "Naked Quad", "Hidden Quad", "Jellyfish", "Finned X-Wing", "Finned Swordfish", "Finned Jellyfish",
        "Empty Rectangle", "Remote Pair", "WXYZ-Wing", "Unique Rectangle Type 2", "Unique Rectangle Type 3",
        "Unique Rectangle Type 4", "Unique Rectangle Type 5", "Unique Rectangle Type 6", "Hidden Rectangle", "BUG+1",
        "X-Chain", "XY-Chain", "Continuous Nice Loop", "AIC", "Grouped AIC", "Sue de Coq", "ALS-XZ", "ALS-XY-Wing",
        "Death Blossom", "ALS Chain",
        "Nishio Forcing Chain", "Cell Forcing Chain", "Unit Forcing Chain", "Dynamic Forcing Net",
        "Nested Forcing Net", "Sashimi X-Wing", "Sashimi Swordfish", "Sashimi Jellyfish", "Master",
        "Daily Sudoku", "Share", "Play Sudoku", "Statistics", "Solved", "Best time", "Average time", "Daily streak",
        "Explain", "Show timer", "Color", "Corner", "★ Rate Bare Sudoku", "Theme", "Blue", "Green", "Purple", "Teal", "Beige",
        "Mistake limit", "Mistakes", "Continue", "Settings", "Navy", "Olive", "Pink", "Finish", "Redo", "Leaderboard",
        "\u2039 Previous day", "Next day \u203a", "Variants", "Only place for # in this diagonal", "This cell is #", "Cage sum: #", "Want to try our other games?",
        "Diagonal Sudoku", "Killer Sudoku", "Mini Sudoku 6\u00d76", "Mini Sudoku 3\u00d73"};
    static final String[] DIGITS = {"", "1", "2", "3", "4", "5", "6", "7", "8", "9"};

    final Game game;
    final String[] text;
    final String langPath;
    final String lang;

    Words(Game game) {
        this.game = game;
        String[] chosen = EN;
        String path = "";
        String code = "en";
        LocaleList locales = LocaleList.getDefault();
        int found = -1;
        for (int i = 0; i < locales.size() && found == -1; i++) found = Lang.index(locales.get(i));
        if (found >= 0) {
            chosen = EN.clone();
            String[] parts = Texts.PACKS[found].split("\n");
            for (int i = 0; i < Texts.KEYS; i++) chosen[textSlot(i)] = parts[i];
            path = Texts.CODES[found] + "/";
            code = Texts.CODES[found];
        }
        text = chosen;
        langPath = path;
        lang = code;
    }

    static int textSlot(int key) {
        if (key < S_TECH + 2) return key;
        if (key < S_TECH + 6) return S_RESTART + key - S_TECH - 2;
        return S_MASTER + key - S_TECH - 6;
    }

    static String clock(long ms) {
        long s = ms / 1000;
        long m = s / 60;
        s %= 60;
        long h = m / 60;
        m %= 60;
        StringBuilder sb = new StringBuilder(8);
        if (h > 0) sb.append(h).append(':').append(m < 10 ? "0" : "");
        sb.append(m).append(':').append(s < 10 ? "0" : "").append(s);
        return sb.toString();
    }

    static String digits(int[] values) {
        StringBuilder sb = new StringBuilder(81);
        for (int v : values) sb.append((char) ('0' + v));
        return sb.toString();
    }

    String levelName(int level) {
        return text[level < 4 ? level : S_MASTER];
    }

    String levelText() {
        String name = levelName(game.level);
        return game.rating > 0 ? name + " " + String.format(Locale.getDefault(), "%.1f", game.rating / 10.0) : name;
    }

    String hintMessage() {
        if (game.hintKind == Game.HINT_WRONG) return text[S_WRONG];
        int u = game.hintUnit;
        String s = text[u == 0 ? S_ROW : u == 1 ? S_COL : u == 2 ? S_BOX : u == Variant.UNIT_DIAGONAL ? S_DIAG : u == Variant.UNIT_REVEAL ? S_REVEAL : S_NAKED].replace("#", DIGITS[game.hintDigit]);
        int t = game.hintTech;
        if (t > 0) s = s + " (" + text[t < 7 ? S_TECH + t - 1 : S_TECH_EXTRA + t - 7] + ")";
        return s;
    }

    String gameName() {
        Variant v = MainActivity.variant;
        return v == null ? "" : text[S_VARIANT_NAME + v.shape.kind];
    }

    String hearts() {
        StringBuilder sb = new StringBuilder();
        for (int i = 0; i < Game.MISTAKE_LIMIT; i++) sb.append(i < Game.MISTAKE_LIMIT - game.mistakes ? "\u2665\uFE0E" : "\u2661");
        return sb.toString();
    }

    String mistakesLine() {
        return text[S_MISTAKES] + ": " + game.mistakes + "/" + Game.MISTAKE_LIMIT;
    }
}
