package com.baresudoku;

import android.app.UiModeManager;
import android.content.Context;
import android.content.res.Configuration;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.Rect;
import android.graphics.RectF;
import android.graphics.Typeface;
import android.os.Build;
import android.os.LocaleList;
import android.os.SystemClock;
import android.view.DisplayCutout;
import android.view.MotionEvent;
import android.view.View;
import android.view.WindowInsets;
import android.view.accessibility.AccessibilityEvent;
import android.view.accessibility.AccessibilityManager;
import android.view.accessibility.AccessibilityNodeProvider;
import java.util.Locale;

class BoardView extends View implements Runnable {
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
    static final int THEMES = 8;
    static final int PAPER = 4;
    static final int NAVY = 5;
    static final int OLIVE = 6;
    static final int PINK = 7;
    static final int PAPER_BG = 0xFFF3E9D2;
    static final int[] FULL_BG = {PAPER_BG, 0xFF101A2E, 0xFFE8ECDC, 0xFFF9E9EE};
    static final float ENTERED_SHADE = 0.2f;
    static final Typeface ENTERED_FACE = Build.VERSION.SDK_INT >= 28 ? Typeface.create(Typeface.DEFAULT, 600, false) : Typeface.create("sans-serif-medium", Typeface.NORMAL);
    static final int[][] THEME_LIGHT = {{0xFF1A73E8, 0xFFD2E3FC, 0xFFAECBFA, 0xFFEEF3FC}, {0xFF188038, 0xFFCEEAD6, 0xFFA8DAB5, 0xFFEEF7F0},
        {0xFF8430CE, 0xFFE9D2FD, 0xFFD7AEFB, 0xFFF6EEFC}, {0xFF00796B, 0xFFC8EBE7, 0xFF9ED9D1, 0xFFEDF7F6},
        {0xFF8A4B14, 0xFFE3CC9C, 0xFFD4B47A, 0xFFEADCBD}, {0xFF7FA6FF, 0xFF253559, 0xFF344B80, 0xFF17223B},
        {0xFF5A6B1F, 0xFFCCD8AD, 0xFFB2C487, 0xFFDFE5CF}, {0xFFA53A6C, 0xFFEFC8D6, 0xFFE3A5BD, 0xFFF4DFE6}};
    static final int[][] THEME_DARK = {{0xFF8AB4F8, 0xFF2B3A55, 0xFF3B5A8A, 0xFF1E2430}, {0xFF81C995, 0xFF24402E, 0xFF2F5E3F, 0xFF1C2620},
        {0xFFC58AF9, 0xFF3A2B55, 0xFF553B8A, 0xFF241E30}, {0xFF6FD3C6, 0xFF1F4541, 0xFF2A615B, 0xFF1A2726},
        {0xFF8A4B14, 0xFFE3CC9C, 0xFFD4B47A, 0xFFEADCBD}, {0xFF7FA6FF, 0xFF253559, 0xFF344B80, 0xFF17223B},
        {0xFF5A6B1F, 0xFFCCD8AD, 0xFFB2C487, 0xFFDFE5CF}, {0xFFA53A6C, 0xFFEFC8D6, 0xFFE3A5BD, 0xFFF4DFE6}};
    static final int[] ACCENT_HC_LIGHT = {0xFF1353A7, 0xFF13662D, 0xFF6C27A9, 0xFF006358, 0xFF6B3609, 0xFFB9CCFF, 0xFF3F4C12, 0xFF7A2550};
    static final int[] ACCENT_HC_DARK = {0xFFB9D2FB, 0xFF9ED5AD, 0xFFD4A7FA, 0xFF8FDDD3, 0xFF6B3609, 0xFFB9CCFF, 0xFF3F4C12, 0xFF7A2550};
    static final int[] PALETTE_LIGHT = {0, 0xFFF1D854, 0xFF85DF99, 0xFF79D2FE, 0xFFFFB9CB, 0xFFFFC295, 0xFFC2B9FF};
    static final int[] PALETTE_PAPER = {0, 0xFFEAC95F, 0xFF96D197, 0xFF82C9FA, 0xFFFFA8C2, 0xFFFEB684, 0xFFC6B5FE};
    static final int[] PALETTE_OLIVE = {0, 0xFFE6CC63, 0xFF9FCF8F, 0xFF8CC6E6, 0xFFF2AEBB, 0xFFF5B98A, 0xFFC3B6EA};
    static final int[] PALETTE_PINK = {0, 0xFFECD06A, 0xFF9FD6A3, 0xFF8EC8F2, 0xFFF6A3BD, 0xFFFBB98F, 0xFFC9B4F5};
    static final int[] PALETTE_DARK = {0, 0xFF524703, 0xFF085123, 0xFF004A6D, 0xFF712849, 0xFF703505, 0xFF49317A};
    static final int TOOLS = 6;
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
        "Mistake limit", "Mistakes", "Continue", "Settings", "Navy", "Olive", "Pink", "Finish", "Redo", "Leaderboard"};
    static final String[] DIGITS = {"", "1", "2", "3", "4", "5", "6", "7", "8", "9"};

    final MainActivity host;
    final Game game;
    final String[] text;
    final String langPath;
    final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
    final Path path = new Path();
    final RectF rect = new RectF();
    final boolean systemDark;
    boolean dark;
    int cBg;
    int cLine;
    int cThick;
    int cGiven;
    int cEntered;
    int cWrong;
    int cNote;
    int cUnit;
    int cSame;
    int cSelected;
    int cKey;
    int cKeyText;
    int cMuted;
    int cPanel;
    int cDim;
    int cAccent;
    int cCorner;
    int[] palette;
    int insetL;
    int insetT;
    int insetR;
    int insetB;
    boolean landscape;
    float boardX;
    float boardY;
    float boardSize;
    float cell;
    float topX;
    float topY;
    float topW;
    float topH;
    float msgX;
    float msgY;
    float msgW;
    float msgH;
    final float[] toolX = new float[TOOLS];
    float toolY;
    float toolW;
    float toolInset;
    float toolH;
    final float[] keyX = new float[9];
    final float[] keyY = new float[9];
    float keyW;
    float keyH;
    float keyDigit;
    float keyCount;
    float keySlopTop;
    float keySlopBottom;
    float keySlopSide;
    float keyInset;
    boolean menuOpen;
    boolean statsOpen;
    boolean colorMode;
    boolean idle;
    final Awake awake;
    int downTarget = -1;
    BoardNodes nodes;
    boolean highContrast;
    int hovered = -1;
    String axLastMessage;

    BoardView(MainActivity activity) {
        super(activity);
        host = activity;
        awake = new Awake(activity.getWindow(), SystemClock.elapsedRealtime());
        game = MainActivity.game;
        game.brush = Game.NONE;
        systemDark = (getResources().getConfiguration().uiMode & Configuration.UI_MODE_NIGHT_MASK) == Configuration.UI_MODE_NIGHT_YES;
        String[] chosen = EN;
        String path = "";
        LocaleList locales = LocaleList.getDefault();
        int found = -1;
        for (int i = 0; i < locales.size() && found == -1; i++) found = Lang.index(locales.get(i));
        if (found >= 0) {
            chosen = EN.clone();
            String[] parts = Texts.PACKS[found].split("\n");
            for (int i = 0; i < Texts.KEYS; i++) chosen[textSlot(i)] = parts[i];
            path = Texts.CODES[found] + "/";
        }
        text = chosen;
        langPath = path;
        applyColors();
        menuOpen = !game.active && MainActivity.pendingLevel < 0;
        wasGenerating = MainActivity.pendingLevel >= 0;
    }

    void applyColors() {
        int theme = MainActivity.theme;
        boolean paper = theme == PAPER;
        dark = theme == NAVY || (systemDark && theme < PAPER);
        if (dark) {
            cBg = 0xFF121212;
            cLine = 0xFF3A3A3A;
            cThick = 0xFFB0B0B0;
            cGiven = 0xFFF0F0F0;
            cWrong = 0xFFF28B82;
            cNote = 0xFFA0A0A0;
            cKey = 0xFF1F1F1F;
            cKeyText = 0xFFF0F0F0;
            cMuted = 0xFF707070;
            cPanel = 0xFF1F1F1F;
            cDim = 0x99000000;
            cCorner = 0xFFFFAB70;
            palette = PALETTE_DARK;
        } else {
            cBg = 0xFFFFFFFF;
            cLine = 0xFFD0D0D0;
            cThick = 0xFF303030;
            cGiven = 0xFF202124;
            cWrong = 0xFFD93025;
            cNote = 0xFF5F6368;
            cKey = 0xFFF1F3F4;
            cKeyText = 0xFF202124;
            cMuted = 0xFF9AA0A6;
            cPanel = 0xFFFFFFFF;
            cDim = 0x66000000;
            cCorner = 0xFFC2410C;
            palette = PALETTE_LIGHT;
        }
        if (paper) {
            cBg = PAPER_BG;
            cLine = 0xFFCDBC99;
            cThick = 0xFF3E3426;
            cGiven = 0xFF2A2219;
            cWrong = 0xFFB3261E;
            cNote = 0xFF6A5D4D;
            cKey = 0xFFE8DCC0;
            cKeyText = 0xFF2A2219;
            cMuted = 0xFF9C8E76;
            cPanel = 0xFFF8F1E2;
            cCorner = 0xFFA33B0A;
            palette = PALETTE_PAPER;
        } else if (theme == NAVY) {
            cBg = FULL_BG[1];
            cLine = 0xFF2A3756;
            cThick = 0xFFC3CCE0;
            cGiven = cKeyText = 0xFFE8EDF7;
            cWrong = 0xFFFF8A80;
            cNote = cMuted = 0xFF97A3BB;
            cKey = cPanel = 0xFF1B2741;
        } else if (theme == OLIVE) {
            cBg = FULL_BG[2];
            cLine = 0xFFBCC6A6;
            cThick = 0xFF2F3826;
            cGiven = cKeyText = 0xFF1F2617;
            cWrong = 0xFFB3261E;
            cNote = 0xFF5C6650;
            cKey = 0xFFDBE1CB;
            cMuted = 0xFF8A937C;
            cPanel = 0xFFF2F5EA;
            cCorner = 0xFF9A3A0A;
            palette = PALETTE_OLIVE;
        } else if (theme == PINK) {
            cBg = FULL_BG[3];
            cLine = 0xFFE0BCCB;
            cThick = 0xFF3F2A33;
            cGiven = cKeyText = 0xFF2D1C23;
            cWrong = 0xFFC62828;
            cNote = 0xFF765A65;
            cKey = 0xFFF1D9E1;
            cMuted = 0xFFA38893;
            cPanel = 0xFFFDF3F6;
            cCorner = 0xFFA33B0A;
            palette = PALETTE_PINK;
        }
        highContrast = Build.VERSION.SDK_INT >= 34 && ((UiModeManager) host.getSystemService(Context.UI_MODE_SERVICE)).getContrast() > 0f;
        if (highContrast && dark) {
            cLine = 0xFF636363;
            cThick = 0xFFE0E0E0;
            cGiven = cKeyText = 0xFFFFFFFF;
            cWrong = 0xFFF8C4BF;
            cNote = 0xFFD0D0D0;
            cMuted = 0xFFB2B2B2;
            cCorner = 0xFFFFC49B;
        } else if (highContrast) {
            cLine = 0xFF929292;
            cThick = 0xFF000000;
            cGiven = cKeyText = 0xFF000000;
            cWrong = 0xFF942119;
            cNote = 0xFF4B4E52;
            cMuted = 0xFF5B5E62;
            cCorner = 0xFF8A2E09;
        }
        applyTheme();
        host.applyBars(cBg, dark);
    }

    void applyTheme() {
        int[] tone = (dark ? THEME_DARK : THEME_LIGHT)[MainActivity.theme];
        cAccent = themeAccent(MainActivity.theme);
        cEntered = highContrast ? cAccent : shadeToward(cAccent, dark ? 0xFFFFFFFF : 0xFF000000, ENTERED_SHADE);
        cSame = tone[1];
        cSelected = tone[2];
        cUnit = tone[3];
    }

    static int shadeToward(int color, int target, float amount) {
        int out = 0xFF000000;
        for (int shift = 0; shift <= 16; shift += 8) {
            int from = (color >> shift) & 255, to = (target >> shift) & 255;
            out |= Math.round(from + (to - from) * amount) << shift;
        }
        return out;
    }

    private int themeAccent(int theme) {
        return highContrast ? (dark ? ACCENT_HC_DARK : ACCENT_HC_LIGHT)[theme] : (dark ? THEME_DARK : THEME_LIGHT)[theme][0];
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

    protected void onSizeChanged(int w, int h, int oldW, int oldH) {
        layout(w, h);
    }

    static int textSlot(int key) {
        if (key < S_TECH + 2) return key;
        if (key < S_TECH + 6) return S_RESTART + key - S_TECH - 2;
        return S_MASTER + key - S_TECH - 6;
    }

    private void layout(int w, int h) {
        float left = insetL;
        float top = insetT;
        float cw = w - insetL - insetR;
        float ch = h - insetT - insetB;
        if (cw <= 0 || ch <= 0) return;
        float pad = Math.min(cw, ch) * 0.03f;
        landscape = cw > ch;
        if (landscape) {
            boardSize = Math.min(ch - 2 * pad, cw * 0.55f);
            boardX = left + pad;
            boardY = top + (ch - boardSize) / 2;
            float px = boardX + boardSize + pad * 2;
            float pw = left + cw - pad - px;
            topX = px;
            topW = pw;
            topY = boardY;
            topH = boardSize * 0.11f;
            msgX = px;
            msgW = pw;
            msgY = topY + topH + pad;
            msgH = boardSize * 0.11f;
            toolW = pw / TOOLS;
            toolH = boardSize * 0.2f;
            toolY = msgY + msgH + pad;
            toolInset = toolW * 0.06f;
            for (int i = 0; i < TOOLS; i++) toolX[i] = px + i * toolW;
            float ky = toolY + toolH + pad;
            keyW = pw / 3;
            keyInset = keyW * 0.06f;
            keyH = (boardY + boardSize - ky) / 3;
            for (int i = 0; i < 9; i++) {
                keyX[i] = px + (i % 3) * keyW;
                keyY[i] = ky + (i / 3) * keyH;
            }
            keyDigit = keyH * 0.5f;
            keyCount = keyH * 0.2f;
            keySlopTop = 0;
            keySlopBottom = 0;
            keySlopSide = 0;
        } else {
            topH = cw * 0.10f;
            msgH = cw * 0.09f;
            toolH = cw * 0.17f;
            float keyMin = cw * 0.15f;
            float keyMax = cw * 0.22f;
            float fixed = topH + msgH + toolH + keyMin;
            float side = cw * 0.0135f;
            boardSize = Math.min(cw - 2 * side, ch - 2 * pad - fixed - 3 * pad);
            float spare = ch - 2 * pad - fixed - 3 * pad - boardSize;
            keyH = keyMin + Math.min(spare, keyMax - keyMin);
            spare -= keyH - keyMin;
            boardX = left + (cw - boardSize) / 2;
            topX = boardX;
            topW = boardSize;
            topY = top + pad + spare / 3;
            boardY = topY + topH + pad;
            toolY = boardY + boardSize + pad * 2;
            msgX = boardX;
            msgW = boardSize;
            msgY = toolY + toolH;
            float edge = boardSize / 300;
            float rowX = boardX - edge;
            float rowW = boardSize + edge * 2;
            keyInset = getResources().getDisplayMetrics().density / 2;
            keyW = (rowW + keyInset * 2) / 9;
            toolInset = rowW / 148;
            toolW = (rowW + toolInset * 2) / TOOLS;
            for (int i = 0; i < TOOLS; i++) toolX[i] = rowX - toolInset + i * toolW;
            for (int i = 0; i < 9; i++) {
                keyX[i] = rowX - keyInset + i * keyW;
                keyY[i] = msgY + msgH;
            }
            keyDigit = Math.min(keyH * 0.5f, keyW * 1.05f);
            keyCount = Math.min(keyH * 0.2f, keyW * 0.36f);
            keySlopTop = pad / 2;
            keySlopBottom = Math.min(keyH * 0.3f, pad + spare * 2 / 3);
            keySlopSide = (cw - boardSize) / 2;
        }
        cell = boardSize / 9;
    }

    void drawText(Canvas c, String s, float cx, float cy, float size, int color, Typeface face) {
        paint.setStyle(Paint.Style.FILL);
        paint.setColor(color);
        paint.setTextSize(size);
        paint.setTypeface(face);
        paint.setTextAlign(Paint.Align.CENTER);
        c.drawText(s, cx, cy - (paint.ascent() + paint.descent()) / 2, paint);
    }

    static final int G_NONE = -1, G_HEART = 0, G_PLUS = 1, G_PLAY = 2, G_CHART = 3, G_CALENDAR = 4, G_GEAR = 5, G_BACK = 6, G_SHARE = 7, G_CLOSE = 8, G_TROPHY = 9, G_STAR = 10, G_EYE = 11, G_CLOCK = 12, G_RESTORE = 13;
    static final float[] GLYPH_PATHS = {
        0, 0, 0.56f, 2, -0.16f, 0.44f, -0.62f, 0.14f, -0.62f, -0.2f, 2, -0.62f, -0.44f, -0.44f, -0.58f, -0.26f, -0.58f, 2, -0.13f, -0.58f, -0.03f, -0.5f, 0, -0.4f, 2, 0.03f, -0.5f, 0.13f, -0.58f, 0.26f, -0.58f, 2, 0.44f, -0.58f, 0.62f, -0.44f, 0.62f, -0.2f, 2, 0.62f, 0.14f, 0.16f, 0.44f, 0, 0.56f, 3,
        0, 0, -0.58f, 1, 0, 0.58f, 0, -0.58f, 0, 1, 0.58f, 0,
        0, -0.32f, -0.56f, 1, 0.56f, 0, 1, -0.32f, 0.56f, 3,
        0, -0.62f, 0.6f, 1, 0.62f, 0.6f, 0, -0.36f, 0.36f, 1, -0.36f, 0.06f, 0, 0, 0.36f, 1, 0, -0.56f, 0, 0.36f, 0.36f, 1, 0.36f, -0.22f,
        0, -0.58f, -0.42f, 1, 0.58f, -0.42f, 1, 0.58f, 0.6f, 1, -0.58f, 0.6f, 3, 0, -0.58f, -0.1f, 1, 0.58f, -0.1f, 0, -0.28f, -0.64f, 1, -0.28f, -0.3f, 0, 0.28f, -0.64f, 1, 0.28f, -0.3f, 5, 0.24f, 0.27f, 0.1f,
        0, 0.425f, -0.114f, 1, 0.622f, -0.099f, 1, 0.622f, 0.099f, 1, 0.425f, 0.114f, 1, 0.381f, 0.22f, 1, 0.51f, 0.37f, 1, 0.37f, 0.51f, 1, 0.22f, 0.381f, 1, 0.114f, 0.425f, 1, 0.099f, 0.622f, 1, -0.099f, 0.622f, 1, -0.114f, 0.425f, 1, -0.22f, 0.381f, 1, -0.37f, 0.51f, 1, -0.51f, 0.37f, 1, -0.381f, 0.22f, 1, -0.425f, 0.114f, 1, -0.622f, 0.099f, 1, -0.622f, -0.099f, 1, -0.425f, -0.114f, 1, -0.381f, -0.22f, 1, -0.51f, -0.37f, 1, -0.37f, -0.51f, 1, -0.22f, -0.381f, 1, -0.114f, -0.425f, 1, -0.099f, -0.622f, 1, 0.099f, -0.622f, 1, 0.114f, -0.425f, 1, 0.22f, -0.381f, 1, 0.37f, -0.51f, 1, 0.51f, -0.37f, 1, 0.381f, -0.22f, 3, 4, 0, 0, 0.17f,
        0, 0.2f, -0.52f, 1, -0.32f, 0, 1, 0.2f, 0.52f,
        0, -0.24f, -0.16f, 1, -0.5f, -0.16f, 1, -0.5f, 0.62f, 1, 0.5f, 0.62f, 1, 0.5f, -0.16f, 1, 0.24f, -0.16f, 0, 0, 0.22f, 1, 0, -0.64f, 0, -0.25f, -0.4f, 1, 0, -0.64f, 1, 0.25f, -0.4f,
        0, -0.46f, -0.46f, 1, 0.46f, 0.46f, 0, 0.46f, -0.46f, 1, -0.46f, 0.46f,
        0, -0.38f, -0.58f, 1, 0.38f, -0.58f, 1, 0.38f, -0.2f, 2, 0.38f, 0.05f, 0.2f, 0.2f, 0, 0.2f, 2, -0.2f, 0.2f, -0.38f, 0.05f, -0.38f, -0.2f, 3, 0, 0.38f, -0.46f, 1, 0.6f, -0.46f, 1, 0.6f, -0.32f, 2, 0.6f, -0.16f, 0.5f, -0.07f, 0.37f, -0.06f, 0, -0.38f, -0.46f, 1, -0.6f, -0.46f, 1, -0.6f, -0.32f, 2, -0.6f, -0.16f, -0.5f, -0.07f, -0.37f, -0.06f, 0, 0, 0.2f, 1, 0, 0.6f, 0, -0.3f, 0.6f, 1, 0.3f, 0.6f,
        0, 0, -0.6f, 1, 0.165f, -0.167f, 1, 0.628f, -0.144f, 1, 0.266f, 0.147f, 1, 0.388f, 0.594f, 1, 0, 0.34f, 1, -0.388f, 0.594f, 1, -0.266f, 0.147f, 1, -0.628f, -0.144f, 1, -0.165f, -0.167f, 3,
        0, -0.64f, 0, 2, -0.38f, -0.44f, 0.38f, -0.44f, 0.64f, 0, 2, 0.38f, 0.44f, -0.38f, 0.44f, -0.64f, 0, 3, 4, 0, 0, 0.18f,
        4, 0, 0.07f, 0.52f, 0, -0.16f, -0.62f, 1, 0.16f, -0.62f, 0, 0, -0.62f, 1, 0, -0.45f, 0, 0, 0.07f, 1, 0.2f, -0.13f,
        0, 0.45f, -0.21f, 2, 0.555f, -0.028f, 0.541f, 0.2f, 0.413f, 0.367f, 2, 0.285f, 0.533f, 0.069f, 0.607f, -0.135f, 0.552f, 2, -0.338f, 0.498f, -0.488f, 0.326f, -0.516f, 0.118f, 2, -0.543f, -0.091f, -0.442f, -0.295f, -0.26f, -0.4f, 0, 0.398f, 0.085f, 1, 0.45f, -0.21f, 1, 0.732f, -0.107f
    };
    static final int[] GLYPH_START = {0, 46, 58, 68, 92, 127, 228, 237, 270, 282, 350, 381, 403, 425, 465};

    void drawGlyph(Canvas c, int kind, float cx, float cy, float s, int color) {
        paint.setColor(color);
        paint.setStyle(Paint.Style.STROKE);
        paint.setStrokeWidth(s * 0.18f);
        paint.setStrokeCap(Paint.Cap.ROUND);
        paint.setStrokeJoin(Paint.Join.ROUND);
        path.reset();
        float[] v = GLYPH_PATHS;
        int i = GLYPH_START[kind], end = GLYPH_START[kind + 1];
        while (i < end) {
            int op = (int) v[i++];
            if (op == 0) path.moveTo(cx + v[i] * s, cy + v[i + 1] * s);
            else if (op == 1) path.lineTo(cx + v[i] * s, cy + v[i + 1] * s);
            else if (op == 2) path.cubicTo(cx + v[i] * s, cy + v[i + 1] * s, cx + v[i + 2] * s, cy + v[i + 3] * s, cx + v[i + 4] * s, cy + v[i + 5] * s);
            else if (op == 3) path.close();
            else if (op == 4) path.addCircle(cx + v[i] * s, cy + v[i + 1] * s, v[i + 2] * s, Path.Direction.CW);
            else {
                c.drawPath(path, paint);
                path.reset();
                paint.setStyle(Paint.Style.FILL);
                c.drawCircle(cx + v[i] * s, cy + v[i + 1] * s, v[i + 2] * s, paint);
                paint.setStyle(Paint.Style.STROKE);
            }
            i += op == 2 ? 6 : op >= 4 ? 3 : op == 3 ? 0 : 2;
        }
        c.drawPath(path, paint);
        paint.setStyle(Paint.Style.FILL);
    }

    static String glyphless(String label, int glyph) {
        String mark = glyph == G_HEART ? "\u2665 " : glyph == G_STAR ? "\u2605 " : null;
        return mark != null && label.startsWith(mark) ? label.substring(mark.length()) : label;
    }

    void drawLabel(Canvas c, String label, int glyph, RectF r, float size, int color, Typeface face) {
        float maxWidth = r.width() * 0.9f, cy = r.centerY();
        if (glyph != G_NONE) {
            String bare = glyphless(label, glyph);
            float font = fit(bare, size, maxWidth), wide = width(bare, font, face);
            float s = font * 0.62f, gap = font * 0.42f, room = s * 1.3f + gap;
            float spare = maxWidth - wide;
            if (spare < room && spare >= room * 0.6f) {
                s *= spare / room;
                gap *= spare / room;
                room = spare;
            }
            if (spare >= room) {
                float left = r.centerX() - (wide + room) / 2;
                drawGlyph(c, glyph, left + s * 0.65f, cy, s, color);
                drawText(c, bare, left + room + wide / 2, cy, font, color, face);
                return;
            }
        }
        drawText(c, label, r.centerX(), cy, fit(label, size, maxWidth), color, face);
    }

    int menuGlyph(int id) {
        if (id == 413) return G_STAR;
        if (id == 412) return G_SHARE;
        if (id == NEW_GAME) return G_PLUS;
        if (id == 411) return G_CHART;
        if (id == 409) return G_CALENDAR;
        if (id == SETTINGS) return G_GEAR;
        if (id == BOARD) return G_TROPHY;
        if (id == 407) return G_BACK;
        if (id == BACK) return G_BACK;
        if (id == 406) return G_RESTORE;
        if (id == 405) return G_EYE;
        if (id == 408) return G_CLOCK;
        if (id == 419) return G_HEART;
        return G_NONE;
    }

    void fillRect(Canvas c, float l, float t, float r, float b, int color, float radius) {
        paint.setStyle(Paint.Style.FILL);
        paint.setColor(color);
        rect.set(l, t, r, b);
        if (radius > 0) c.drawRoundRect(rect, radius, radius, paint);
        else c.drawRect(rect, paint);
    }

    protected void onDraw(Canvas c) {
        c.drawColor(cBg);
        boolean generating = MainActivity.pendingLevel >= 0;
        if (wasGenerating && !generating) {
            wasGenerating = false;
            awake.input(SystemClock.elapsedRealtime());
            resumeIfAllowed();
            sendAccessibilityEvent(AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED);
        }
        drawTop(c, generating);
        if (generating) {
            drawText(c, text[S_PREPARING], boardX + boardSize / 2, boardY + boardSize / 2, cell * 0.55f, cMuted, Typeface.DEFAULT);
        } else if (game.active) {
            drawBoard(c);
        }
        drawMessage(c);
        drawTools(c);
        drawKeys(c);
        if (overlay()) {
            if (statsOpen) drawStats(c);
            else drawMenu(c);
        }
    }

    private static boolean lit(int i, int sel, int focus) {
        if (focus == 0) return Sudoku.ROW[i] == Sudoku.ROW[sel];
        if (focus == 1) return Sudoku.COL[i] == Sudoku.COL[sel];
        if (focus == 2) return Sudoku.BOX[i] == Sudoku.BOX[sel];
        return Sudoku.sees(i, sel);
    }

    private void drawBoard(Canvas c) {
        int sel = game.selected;
        int selValue = sel >= 0 && game.value[sel] != 0 ? game.value[sel] : game.sticky;
        int selBit = selValue == 0 ? 0 : Sudoku.bit(selValue);
        boolean crossOn = game.active && game.hintActive() && game.hintKind == Game.HINT_PLACE;
        int focus = crossOn && game.hintUnit <= 2 ? game.hintUnit : -1;
        for (int i = 0; i < 81; i++) {
            int color = 0;
            if (game.color[i] != 0) color = palette[game.color[i]];
            else if (i == sel) color = cSelected;
            else if (selValue != 0 && (game.value[i] == selValue || (game.value[i] == 0 && ((game.notes[i] | game.corner[i]) & selBit) != 0))) color = cSame;
            else if (sel >= 0 && lit(i, sel, focus)) color = cUnit;
            if (color == 0) continue;
            float x = boardX + Sudoku.COL[i] * cell;
            float y = boardY + Sudoku.ROW[i] * cell;
            fillRect(c, x, y, x + cell, y + cell, color, 0);
        }
        for (int i = 0; i < 81; i++) {
            float cx = boardX + (Sudoku.COL[i] + 0.5f) * cell;
            float cy = boardY + (Sudoku.ROW[i] + 0.5f) * cell;
            int v = game.value[i];
            if (v != 0) {
                boolean given = game.given[i] != 0;
                boolean wrong = game.conflict(i) || game.wrong(i);
                drawText(c, DIGITS[v], cx, cy, cell * 0.62f, wrong ? cWrong : given ? cGiven : cEntered, given ? Typeface.DEFAULT_BOLD : ENTERED_FACE);
                if (wrong) fillRect(c, cx - cell * 0.2f, cy + cell * 0.34f, cx + cell * 0.2f, cy + cell * 0.4f, cWrong, cell * 0.03f);
            } else if ((game.notes[i] | game.corner[i] | (crossOn ? game.hintCross[i] : 0)) != 0) {
                float x0 = boardX + Sudoku.COL[i] * cell;
                float y0 = boardY + Sudoku.ROW[i] * cell;
                int cross = crossOn ? game.hintCross[i] : 0;
                for (int d = 1; d <= 9; d++) {
                    int b = Sudoku.bit(d);
                    if (((game.notes[i] | game.corner[i] | cross) & b) == 0) continue;
                    float nx = x0 + ((d - 1) % 3 + 0.5f) * cell / 3;
                    float ny = y0 + ((d - 1) / 3 + 0.5f) * cell / 3;
                    if ((cross & b) != 0) {
                        drawCrossed(c, d, nx, ny);
                        continue;
                    }
                    boolean same = d == selValue;
                    boolean corner = (game.corner[i] & b) != 0;
                    drawText(c, DIGITS[d], nx, ny, cell * 0.28f, same ? cEntered : corner ? cCorner : cNote, same || corner ? Typeface.DEFAULT_BOLD : Typeface.DEFAULT);
                }
            }
        }
        paint.setStyle(Paint.Style.STROKE);
        paint.setStrokeCap(Paint.Cap.BUTT);
        for (int k = 0; k <= 9; k++) {
            boolean thick = k % 3 == 0;
            paint.setColor(thick ? cThick : cLine);
            paint.setStrokeWidth(cell * (thick ? 0.06f : 0.02f));
            float p = k * cell;
            c.drawLine(boardX, boardY + p, boardX + boardSize, boardY + p, paint);
            c.drawLine(boardX + p, boardY, boardX + p, boardY + boardSize, paint);
        }
        if (sel >= 0 && (highContrast || game.color[sel] != 0)) {
            float w = cell * 0.08f;
            float x = boardX + Sudoku.COL[sel] * cell;
            float y = boardY + Sudoku.ROW[sel] * cell;
            paint.setColor(cAccent);
            paint.setStrokeWidth(w);
            c.drawRect(x + w / 2, y + w / 2, x + cell - w / 2, y + cell - w / 2, paint);
        }
    }

    private void drawCrossed(Canvas c, int d, float nx, float ny) {
        drawText(c, DIGITS[d], nx, ny, cell * 0.28f, cWrong, Typeface.DEFAULT_BOLD);
        float r = cell * 0.12f;
        paint.setStyle(Paint.Style.STROKE);
        paint.setStrokeCap(Paint.Cap.ROUND);
        paint.setStrokeWidth(cell * 0.03f);
        paint.setColor(cWrong);
        c.drawLine(nx - r, ny + r, nx + r, ny - r, paint);
        paint.setStyle(Paint.Style.FILL);
    }

    private void drawKeys(Canvas c) {
        float inset = keyInset;
        for (int d = 1; d <= 9; d++) {
            float x = keyX[d - 1];
            float y = keyY[d - 1];
            if (colorMode) {
                boolean locked = d <= 7 && game.brush == (d <= 6 ? d : 0);
                int fill = d <= 6 ? palette[d] : d == 7 ? cKey : cBg;
                float ring = locked ? keyW * 0.08f : 0;
                if (locked) fillRect(c, x + inset, y + inset, x + keyW - inset, y + keyH - inset, cAccent, keyW * 0.15f);
                fillRect(c, x + inset + ring, y + inset + ring, x + keyW - inset - ring, y + keyH - inset - ring, fill, keyW * 0.15f - ring);
                if (d <= 7) drawText(c, d <= 6 ? DIGITS[d] : "\u00d7", x + keyW / 2, y + keyH / 2, keyDigit * 0.84f, cKeyText, Typeface.DEFAULT);
                continue;
            }
            boolean on = d == game.sticky;
            fillRect(c, x + inset, y + inset, x + keyW - inset, y + keyH - inset, on ? cAccent : cKey, keyW * 0.15f);
            int left = game.active ? Math.max(0, game.remaining(d)) : 9;
            drawText(c, DIGITS[d], x + keyW / 2, y + keyH * 0.42f, keyDigit, on ? cBg : left > 0 ? cKeyText : cMuted, Typeface.DEFAULT);
            if (left > 0) drawText(c, DIGITS[left], x + keyW / 2, y + keyH * 0.8f, keyCount, on ? cBg : cMuted, Typeface.DEFAULT);
        }
    }

    private int target(float x, float y) {
        if (x >= boardX && x < boardX + boardSize && y >= boardY && y < boardY + boardSize) {
            return (int) ((y - boardY) / cell) * 9 + (int) ((x - boardX) / cell);
        }
        for (int i = 0; i < 9; i++) {
            float keyLeft = keyX[i] - (i == 0 ? keySlopSide : 0);
            float keyRight = keyX[i] + keyW + (i == 8 ? keySlopSide : 0);
            if (x >= keyLeft && x < keyRight && y >= keyY[i] - keySlopTop && y < keyY[i] + keyH + keySlopBottom) return 100 + i;
        }
        for (int i = 0; i < TOOLS; i++) {
            if (x >= toolX[i] && x < toolX[i] + toolW && y >= toolY && y < toolY + toolH) return 200 + i;
        }
        if (x >= topX && x < topX + topW && y >= topY && y < topY + topH) return 300;
        if (explainable() && x >= msgX && x < msgX + msgW && y >= msgY && y < msgY + msgH) return 302;
        if (rowAction() != ROW_NONE && x >= msgX && x < msgX + msgW && y >= msgY && y < msgY + msgH) return ROW_TARGET;
        return -1;
    }

    static final int ROW_NONE = 0;
    static final int ROW_FINISH = 1;
    static final int ROW_REDO = 2;
    static final int ROW_TARGET = 303;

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
        float h = msgH * 0.74f;
        float size = fit(label, msgH * 0.36f, msgW * 0.7f);
        float w = Math.min(msgW, width(label, size, ENTERED_FACE) + h * 1.4f);
        return new RectF(msgX + (msgW - w) / 2, msgY + (msgH - h) / 2, msgX + (msgW + w) / 2, msgY + (msgH + h) / 2);
    }

    private void drawRowAction(Canvas c) {
        int row = rowAction();
        if (row == ROW_NONE) return;
        String label = rowLabel();
        RectF r = rowRect();
        float radius = r.height() / 2;
        int ink = cAccent;
        if (row == ROW_FINISH) {
            fillRect(c, r.left, r.top, r.right, r.bottom, cAccent, radius);
            ink = cBg;
        } else if (highContrast) {
            float w = Math.max(1.5f, msgH * 0.04f);
            paint.setStyle(Paint.Style.STROKE);
            paint.setStrokeWidth(w);
            paint.setColor(cAccent);
            rect.set(r.left + w / 2, r.top + w / 2, r.right - w / 2, r.bottom - w / 2);
            c.drawRoundRect(rect, radius - w / 2, radius - w / 2, paint);
        } else {
            fillRect(c, r.left, r.top, r.right, r.bottom, cSame, radius);
        }
        drawText(c, label, r.centerX(), r.centerY(), fit(label, msgH * 0.36f, msgW * 0.7f), ink, ENTERED_FACE);
    }

    private boolean explainable() {
        return game.active && !game.over() && game.hintActive() && game.hintKind == Game.HINT_PLACE;
    }

    public boolean onTouchEvent(MotionEvent e) {
        int action = e.getActionMasked();
        float x = e.getX();
        float y = e.getY();
        if (action == MotionEvent.ACTION_DOWN) input();
        if (overlay()) {
            if (action == MotionEvent.ACTION_DOWN) {
                downTarget = statsOpen ? statsTarget(x, y) : menuTarget(x, y);
            } else if (action == MotionEvent.ACTION_UP) {
                int t = statsOpen ? statsTarget(x, y) : menuTarget(x, y);
                if (t == downTarget) {
                    if (statsOpen) closeStats();
                    else menuAction(downTarget);
                }
                downTarget = -1;
            }
            return true;
        }
        if (MainActivity.pendingLevel >= 0) return true;
        int t = target(x, y);
        if (action == MotionEvent.ACTION_DOWN) {
            downTarget = t;
            if (t >= 0 && t < 81) finish(game.tap(t));
        } else if (action == MotionEvent.ACTION_MOVE) {
            if (t >= 0 && t < 81 && t != downTarget) {
                downTarget = -1;
                if (game.active && game.selected != t) {
                    game.select(t);
                    invalidate();
                }
            }
        } else {
            if (action == MotionEvent.ACTION_UP && t >= 100 && t == downTarget) act(t);
            downTarget = -1;
        }
        return true;
    }

    private void act(int t) {
        boolean changed = false;
        if (t >= 100 && t < 109 && colorMode) changed = t - 99 <= 7 && game.paint(t - 99 <= 6 ? t - 99 : 0);
        else if (t >= 100 && t < 109) changed = game.key(t - 99);
        else if (t == 200) changed = game.undo();
        else if (t == ROW_TARGET) {
            int row = rowAction();
            changed = row == ROW_FINISH ? game.finish() : row == ROW_REDO && game.redo();
        }
        else if (t == 201) changed = colorMode ? game.paint(0) : game.erase();
        else if (t == 202) {
            game.cycleNotes();
            changed = true;
        } else if (t == 205) {
            colorMode = !colorMode;
            game.sticky = 0;
            game.brush = Game.NONE;
            changed = true;
        }
        else if (t == 203) changed = game.fillNotes();
        else if (t == 204) changed = game.hint(MainActivity.engine);
        else if (t == 300) {
            openMenu();
            return;
        } else if (t == 302) {
            host.open(SITE + langPath + "solver/?p=" + digits(game.value) + "&hint=" + game.hintCell + "&tech=" + game.hintTech + "&d=" + game.hintDigit);
            return;
        }
        finish(changed);
    }


    private static String digits(int[] values) {
        StringBuilder sb = new StringBuilder(81);
        for (int v : values) sb.append((char) ('0' + v));
        return sb.toString();
    }

    void finish(boolean changed) {
        if (game.solved) {
            long now = SystemClock.elapsedRealtime();
            game.pause(now);
            stopClock();
            if (!MainActivity.recorded) {
                MainActivity.recorded = true;
                int seconds = (int) (game.time(now) / 1000);
                MainActivity.recordSolved(game.level, seconds, MainActivity.dailyDate);
                if (MainActivity.ranked && MainActivity.dailyDate.isEmpty() && !game.assisted) Flavor.postScore(host, game.level, seconds);
                MainActivity.dailyMenu = false;
                MainActivity.offerReviewIfDue();
            }
        } else if (game.active && game.lost()) {
            game.pause(SystemClock.elapsedRealtime());
            stopClock();
            if (changed && !menuOpen) openMenu();
        }
        if (changed) MainActivity.save();
        invalidate();
        String message = game.active && game.hintActive() ? hintMessage() : null;
        if (message != null && !message.equals(axLastMessage)) announceForAccessibility(message);
        axLastMessage = message;
        sendAccessibilityEvent(AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED);
    }

    void shown() {
        awake.input(SystemClock.elapsedRealtime());
        resumeIfAllowed();
    }

    void hidden() {
        game.pause(SystemClock.elapsedRealtime());
        stopClock();
    }

    void focusChanged(boolean hasFocus) {
        if (hasFocus) {
            resumeIfAllowed();
            return;
        }
        game.pause(SystemClock.elapsedRealtime());
        stopClock();
        MainActivity.save();
        invalidate();
    }

    private void input() {
        awake.input(SystemClock.elapsedRealtime());
        if (idle) {
            idle = false;
            resumeIfAllowed();
        }
    }

    private void resumeIfAllowed() {
        if (!overlay() && !idle && host.resumed && hasWindowFocus() && MainActivity.pendingLevel < 0) {
            game.resume(SystemClock.elapsedRealtime());
        }
        run();
        invalidate();
    }

    private void stopClock() {
        removeCallbacks(this);
        awake.release();
    }

    public void run() {
        removeCallbacks(this);
        if (!game.running) {
            awake.release();
            return;
        }
        long now = SystemClock.elapsedRealtime();
        if (awake.expired(now)) {
            idle = true;
            game.pause(now);
            awake.release();
            MainActivity.save();
            invalidate();
            return;
        }
        awake.hold();
        invalidate();
        postDelayed(this, 1000);
    }

    float fit(String s, float size, float maxWidth) {
        paint.setTextSize(size);
        paint.setTypeface(Typeface.DEFAULT);
        float w = paint.measureText(s);
        return w > maxWidth ? size * maxWidth / w : size;
    }

    private String hintMessage() {
        if (game.hintKind == Game.HINT_WRONG) return text[S_WRONG];
        int u = game.hintUnit;
        String s = text[u == 0 ? S_ROW : u == 1 ? S_COL : u == 2 ? S_BOX : S_NAKED].replace("#", DIGITS[game.hintDigit]);
        int t = game.hintTech;
        if (t > 0) s = s + " (" + text[t < 7 ? S_TECH + t - 1 : S_TECH_EXTRA + t - 7] + ")";
        return s;
    }

    private void drawMessage(Canvas c) {
        if (!game.active) return;
        if (!game.hintActive()) {
            drawRowAction(c);
            return;
        }
        String first = hintMessage();
        float cx = msgX + msgW / 2;
        float size = msgH * 0.36f;
        if (game.hintKind != Game.HINT_PLACE) {
            drawText(c, first, cx, msgY + msgH / 2, fit(first, size, msgW * 0.96f), cWrong, Typeface.DEFAULT);
            return;
        }
        String second = text[S_AGAIN];
        String link = "  " + text[S_EXPLAIN] + " \u203a";
        drawText(c, first, cx, msgY + msgH * 0.3f, fit(first, size, msgW * 0.96f), cAccent, Typeface.DEFAULT);
        float small = fit(second + link, size * 0.9f, msgW * 0.96f);
        float w1 = width(second, small, Typeface.DEFAULT), w2 = width(link, small, Typeface.DEFAULT);
        float left = cx - (w1 + w2) / 2;
        drawText(c, second, left + w1 / 2, msgY + msgH * 0.72f, small, cMuted, Typeface.DEFAULT);
        drawText(c, link, left + w1 + w2 / 2, msgY + msgH * 0.72f, small, cAccent, Typeface.DEFAULT);
    }

    private void drawIcon(Canvas c, int kind, float cx, float cy, float s, int color) {
        paint.setColor(color);
        paint.setStyle(Paint.Style.STROKE);
        paint.setStrokeWidth(s * 0.18f);
        paint.setStrokeCap(Paint.Cap.ROUND);
        paint.setStrokeJoin(Paint.Join.ROUND);
        path.reset();
        if (kind == 0) {
            path.moveTo(cx + s * 0.65f, cy);
            path.lineTo(cx - s * 0.6f, cy);
            path.moveTo(cx - s * 0.1f, cy - s * 0.5f);
            path.lineTo(cx - s * 0.6f, cy);
            path.lineTo(cx - s * 0.1f, cy + s * 0.5f);
        } else if (kind == 1) {
            path.moveTo(cx + s * 0.686f, cy - s * 0.234f);
            path.lineTo(cx + s * 0.234f, cy - s * 0.686f);
            path.lineTo(cx - s * 0.686f, cy + s * 0.234f);
            path.lineTo(cx - s * 0.234f, cy + s * 0.686f);
            path.close();
            path.moveTo(cx + s * 0.134f, cy + s * 0.318f);
            path.lineTo(cx - s * 0.318f, cy - s * 0.134f);
        } else if (kind == 2) {
            paint.setStrokeWidth(s * 0.3f);
            path.moveTo(cx - s * 0.3f, cy + s * 0.3f);
            path.lineTo(cx + s * 0.5f, cy - s * 0.5f);
            c.drawPath(path, paint);
            path.reset();
            paint.setStrokeWidth(s * 0.1f);
            path.moveTo(cx - s * 0.3f, cy + s * 0.3f);
            path.lineTo(cx - s * 0.62f, cy + s * 0.62f);
        } else if (kind == 3) {
            paint.setStyle(Paint.Style.FILL);
            for (int k = 0; k < 9; k++) {
                c.drawCircle(cx + (k % 3 - 1) * s * 0.5f, cy + (k / 3 - 1) * s * 0.5f, s * 0.12f, paint);
            }
            return;
        } else if (kind == 5) {
            c.drawCircle(cx, cy, s * 0.62f, paint);
            paint.setStyle(Paint.Style.FILL);
            c.drawCircle(cx - s * 0.25f, cy - s * 0.18f, s * 0.11f, paint);
            c.drawCircle(cx + s * 0.08f, cy - s * 0.32f, s * 0.11f, paint);
            c.drawCircle(cx + s * 0.3f, cy + s * 0.05f, s * 0.11f, paint);
            return;
        } else {
            c.drawCircle(cx, cy - s * 0.15f, s * 0.45f, paint);
            path.moveTo(cx - s * 0.22f, cy + s * 0.48f);
            path.lineTo(cx + s * 0.22f, cy + s * 0.48f);
            path.moveTo(cx - s * 0.15f, cy + s * 0.7f);
            path.lineTo(cx + s * 0.15f, cy + s * 0.7f);
        }
        c.drawPath(path, paint);
    }

    private String toolLabel(int i) {
        if (i == 5) return text[S_COLOR];
        if (i == 2 && game.noteMode && game.cornerMode) return text[S_CORNER];
        return text[S_UNDO + i];
    }

    private void drawTools(Canvas c) {
        float inset = toolInset;
        boolean playable = game.active && !game.over();
        if (!playable) colorMode = false;
        for (int i = 0; i < TOOLS; i++) {
            float x = toolX[i];
            boolean on = (i == 2 && game.noteMode) || (i == 4 && game.active && game.hintActive() && game.hintKind == Game.HINT_PLACE) || (i == 5 && colorMode);
            boolean enabled = playable && (i != 0 || !game.history.isEmpty());
            boolean filled = on && highContrast;
            fillRect(c, x + inset, toolY + inset, x + toolW - inset, toolY + toolH - inset, filled ? cAccent : on ? cSame : cKey, toolW * 0.15f);
            int color = filled ? cBg : !enabled ? cMuted : i == 2 && game.cornerMode ? cCorner : on ? cAccent : cKeyText;
            drawIcon(c, i, x + toolW / 2, toolY + toolH * 0.38f, toolH * 0.3f, color);
            String label = toolLabel(i);
            drawText(c, label, x + toolW / 2, toolY + toolH * 0.78f, fit(label, toolH * 0.17f, toolW * 0.88f), color, Typeface.DEFAULT);
        }
    }

    boolean wasGenerating;
    float menuX;
    float menuW;
    float menuTop;
    float menuRowH;
    float menuTitleH;
    int menuRows;
    int[][] menuSpec = new int[0][];

    static final int NEW_GAME = 418;
    static final int SETTINGS = 421;
    static final int BACK = 422;
    static final int BOARD = 424;
    static final int PAGE_MAIN = 0;
    static final int PAGE_LEVELS = 1;
    static final int PAGE_SETTINGS = 2;
    int menuPage;

    boolean overlay() {
        return menuOpen || (game.active && game.solved);
    }

    private boolean cancellable() {
        return game.active && !game.solved;
    }

    float width(String s, float size, Typeface face) {
        paint.setTextSize(size);
        paint.setTypeface(face);
        return paint.measureText(s);
    }

    private void drawTop(Canvas c, boolean generating) {
        int level = generating ? MainActivity.pendingLevel : game.active ? game.level : -1;
        float size = topH * 0.42f;
        float cy = topY + topH / 2;
        if (level >= 0) {
            String s = generating ? levelName(level) : levelText();
            drawText(c, s, topX + topH * 0.2f + width(s, size, Typeface.DEFAULT_BOLD) / 2, cy, size, cKeyText, Typeface.DEFAULT_BOLD);
        }
        if (game.active && !generating && MainActivity.showTimer) {
            boolean paused = !game.running && !game.over() && !overlay();
            drawText(c, clock(game.time(SystemClock.elapsedRealtime())), topX + topW / 2, cy, size, highContrast ? (paused ? cMuted : cKeyText) : paused ? (cMuted & 0x00FFFFFF) | 0x66000000 : cMuted, Typeface.MONOSPACE);
        }
        if (game.active && !generating && game.limited) {
            String count = hearts();
            float shift = MainActivity.showTimer ? width(clock(game.time(SystemClock.elapsedRealtime())), size, Typeface.MONOSPACE) / 2 + size * 0.6f + width(count, size, Typeface.MONOSPACE) / 2 : 0;
            drawText(c, count, topX + topW / 2 + shift, cy, size, cWrong, Typeface.MONOSPACE);
        }
        float mx = topX + topW - topH * 0.45f;
        paint.setStyle(Paint.Style.STROKE);
        paint.setStrokeWidth(topH * 0.07f);
        paint.setStrokeCap(Paint.Cap.ROUND);
        paint.setColor(cKeyText);
        for (int k = -1; k <= 1; k++) {
            c.drawLine(mx - topH * 0.22f, cy + k * topH * 0.17f, mx + topH * 0.22f, cy + k * topH * 0.17f, paint);
        }
    }

    int[][] buildMenuSpec() {
        boolean solved = game.active && game.solved;
        java.util.ArrayList<int[]> rows = new java.util.ArrayList<>();
        if (menuPage == PAGE_LEVELS) {
            for (int level = 0; level < 5; level++) rows.add(!MainActivity.dailyMenu && MainActivity.hasHalf(level) ? new int[] {400 + level, 470 + level} : new int[] {400 + level});
            if (cancellable()) rows.add(new int[] {406});
            rows.add(new int[] {BACK});
        } else if (menuPage == PAGE_SETTINGS) {
            rows.add(new int[] {405, 408});
            rows.add(new int[] {419});
            int[] themes = new int[THEMES + 1];
            themes[0] = 441;
            for (int k = 0; k < THEMES; k++) themes[k + 1] = 460 + k;
            rows.add(themes);
            rows.add(new int[] {BACK});
        } else if (solved) {
            if (MainActivity.reviewOffered) rows.add(new int[] {413});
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
        if (menuPage == PAGE_LEVELS) return MainActivity.dailyMenu;
        return menuPage == PAGE_MAIN && solved && !MainActivity.dailyDate.isEmpty();
    }

    private int titleLines() {
        boolean main = menuPage == PAGE_MAIN;
        boolean solved = main && game.active && game.solved;
        return 1 + (solved ? 1 : 0) + (titleDated() ? 1 : 0) + (main && bestLine() != null ? 1 : 0) + (solved && game.limited ? 1 : 0);
    }

    private String hearts() {
        StringBuilder sb = new StringBuilder();
        for (int i = 0; i < Game.MISTAKE_LIMIT; i++) sb.append(i < Game.MISTAKE_LIMIT - game.mistakes ? "\u2665\uFE0E" : "\u2661");
        return sb.toString();
    }

    private String mistakesLine() {
        return text[S_MISTAKES] + ": " + game.mistakes + "/" + Game.MISTAKE_LIMIT;
    }

    private String bestLine() {
        if (!game.active || !game.solved) return null;
        int best = MainActivity.stats()[game.level * 4 + 3];
        return best > 0 ? text[S_BEST] + ": " + clock(best * 1000L) : null;
    }

    private void layoutMenu(int w, int h) {
        float base = Math.min(w - insetL - insetR, h - insetT - insetB);
        menuW = base * 0.82f;
        menuSpec = buildMenuSpec();
        menuRows = menuSpec.length;
        float span = 0;
        for (int[] row : menuSpec) span += rowScale(row[0]);
        float titleRows = 0.4f + titleLines() * 0.6f;
        menuRowH = Math.min(base * 0.095f, (h - insetT - insetB) * 0.94f / (titleRows + span + 0.4f));
        menuTitleH = menuRowH * titleRows;
        float total = menuTitleH + span * menuRowH + menuRowH * 0.4f;
        menuX = insetL + (w - insetL - insetR - menuW) / 2;
        menuTop = insetT + (h - insetT - insetB - total) / 2;
    }

    private float menuRowY(int row) {
        float y = menuTop + menuTitleH;
        for (int k = 0; k < row && k < menuSpec.length; k++) y += rowScale(menuSpec[k][0]) * menuRowH;
        return y;
    }

    float rowScale(int id) {
        return 1;
    }

    boolean menuText(int id) {
        return false;
    }

    int menuTextColor(int id) {
        return cMuted;
    }

    boolean menuStrong(int id) {
        return false;
    }

    private RectF menuItemRect(int row, int item) {
        int n = menuSpec[row].length;
        float side = menuRowH * 0.4f;
        if (menuSpec[row][0] == 441) return themeItemRect(row, item, side);
        float gap = menuRowH * 0.12f;
        float w = (menuW - 2 * side - gap * (n - 1)) / n;
        float x = menuX + side + item * (w + gap);
        float ry = menuRowY(row);
        return new RectF(x, ry, x + w, ry + menuRowH * rowScale(menuSpec[row][0]));
    }

    private float themeDotW(float side) {
        float span = menuW - 2 * side - menuRowH * 0.1f;
        return Math.min(menuRowH, span / (THEMES + 2.2f));
    }

    private RectF themeItemRect(int row, int item, float side) {
        float ry = menuRowY(row);
        float unit = themeDotW(side);
        float right = menuX + menuW - side - menuRowH * 0.1f;
        if (item == 0) return new RectF(menuX + side, ry, right - THEMES * unit, ry + menuRowH);
        float x = right - (THEMES - item + 1) * unit;
        return new RectF(x, ry, x + unit, ry + menuRowH);
    }

    private void drawThemeRow(Canvas c, int row, float inset) {
        float ry = menuRowY(row);
        float side = menuRowH * 0.4f;
        fillRect(c, menuX + side, ry + inset, menuX + menuW - side, ry + menuRowH - inset, cKey, menuRowH * 0.25f);
        RectF label = menuItemRect(row, 0);
        String name = text[S_THEME] + ":";
        drawText(c, name, label.centerX(), label.centerY(), fit(name, menuRowH * 0.4f, label.width() * 0.9f), cKeyText, Typeface.DEFAULT);
        float unit = themeDotW(side);
        float dot = unit * 0.28f;
        for (int theme = 0; theme < THEMES; theme++) {
            RectF r = menuItemRect(row, theme + 1);
            float x = r.centerX();
            float y = r.centerY();
            if (theme == MainActivity.theme) {
                float ring = dot + unit * 0.1f;
                fillRect(c, x - ring, y - ring, x + ring, y + ring, cKeyText, ring);
                ring -= unit * 0.045f;
                fillRect(c, x - ring, y - ring, x + ring, y + ring, cKey, ring);
            }
            fillRect(c, x - dot, y - dot, x + dot, y + dot, themeAccent(theme), dot);
            if (theme >= PAPER) {
                float paperDot = dot * 0.72f;
                fillRect(c, x - paperDot, y - paperDot, x + paperDot, y + paperDot, FULL_BG[theme - PAPER], paperDot);
            }
        }
    }

    private String dateText(String day) {
        return java.text.DateFormat.getDateInstance(java.text.DateFormat.LONG, Locale.getDefault()).format(MainActivity.parseDate(day).getTime());
    }

    private String[] titleTexts() {
        boolean main = menuPage == PAGE_MAIN;
        boolean solved = main && game.active && game.solved;
        String[] lines = new String[titleLines()];
        int k = 0;
        if (menuPage == PAGE_LEVELS) lines[k++] = text[MainActivity.dailyMenu ? S_DAILY : S_NEW];
        else if (menuPage == PAGE_SETTINGS) lines[k++] = text[S_SETTINGS];
        else lines[k++] = game.active && game.lost() ? mistakesLine() : text[solved ? S_SOLVED : S_TITLE];
        if (solved) lines[k++] = levelText() + "  " + clock(game.time(0));
        if (titleDated()) lines[k++] = dateText(solved ? MainActivity.dailyDate : MainActivity.today());
        String best = main ? bestLine() : null;
        if (best != null) lines[k++] = best;
        if (solved && game.limited) lines[k++] = mistakesLine();
        return lines;
    }

    void drawMenu(Canvas c) {
        c.drawColor(cDim);
        layoutMenu(getWidth(), getHeight());
        float bottom = menuRowY(menuRows) + menuRowH * 0.4f;
        fillRect(c, menuX, menuTop, menuX + menuW, bottom, cPanel, menuRowH * 0.3f);
        boolean solved = game.active && game.solved;
        float cx = menuX + menuW / 2;
        String[] lines = titleTexts();
        float y = menuTop + menuRowH * 0.7f;
        drawText(c, lines[0], cx, y, fit(lines[0], menuRowH * 0.5f, menuW * 0.9f), cKeyText, Typeface.DEFAULT_BOLD);
        for (int k = 1; k < lines.length; k++) {
            y += menuRowH * 0.6f;
            boolean result = solved && k == 1;
            drawText(c, lines[k], cx, y, fit(lines[k], menuRowH * (result ? 0.38f : 0.34f), menuW * 0.9f), result ? cAccent : cMuted, Typeface.DEFAULT);
        }
        float inset = menuRowH * 0.08f;
        for (int row = 0; row < menuRows; row++) {
            if (menuSpec[row][0] == 441) {
                drawThemeRow(c, row, inset);
                continue;
            }
            for (int item = 0; item < menuSpec[row].length; item++) {
                int id = menuSpec[row][item];
                RectF r = menuItemRect(row, item);
                String label = menuLabel(id);
                if (menuText(id)) {
                    if (label != null) drawText(c, label, cx, r.centerY(), fit(label, r.height() * 0.5f, menuW * 0.9f), menuTextColor(id), Typeface.DEFAULT);
                    continue;
                }
                boolean strong = menuStrong(id);
                fillRect(c, r.left, r.top + inset, r.right, r.bottom - inset, strong ? cAccent : cKey, menuRowH * 0.25f);
                drawLabel(c, label, menuGlyph(id), r, menuRowH * 0.4f, strong ? cBg : cKeyText, strong ? Typeface.DEFAULT_BOLD : Typeface.DEFAULT);
            }
        }
    }

    int menuTarget(float x, float y) {
        layoutMenu(getWidth(), getHeight());
        float bottom = menuRowY(menuRows) + menuRowH * 0.4f;
        if (x < menuX || x > menuX + menuW || y < menuTop || y > bottom) return 499;
        for (int row = 0; row < menuRows; row++) {
            for (int item = 0; item < menuSpec[row].length; item++) {
                if (menuItemRect(row, item).contains(x, y)) return menuSpec[row][item];
            }
        }
        return -1;
    }

    void showPage(int page) {
        menuPage = page;
        invalidate();
        sendAccessibilityEvent(AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED);
    }

    void menuAction(int t) {
        if (t == NEW_GAME) {
            MainActivity.dailyMenu = false;
            showPage(PAGE_LEVELS);
        } else if (t == SETTINGS) {
            showPage(PAGE_SETTINGS);
        } else if (t == BOARD) {
            Flavor.openBoard(host);
        } else if (t == BACK || (t == 499 && menuPage != PAGE_MAIN)) {
            showPage(PAGE_MAIN);
        } else if (t >= 400 && t < 405) {
            startGame(t - 400);
        } else if (t >= 470 && t < 475 && !MainActivity.dailyMenu) {
            if (MainActivity.resumeHalf(t - 470)) closeMenu();
            else invalidate();
        } else if (t == 405) {
            game.showErrors = !game.showErrors;
            MainActivity.save();
            invalidate();
        } else if (t == 419) {
            game.limited = !game.limited;
            MainActivity.save();
            invalidate();
            sendAccessibilityEvent(AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED);
        } else if (t == 408) {
            MainActivity.showTimer = !MainActivity.showTimer;
            MainActivity.prefs.edit().putString("t", MainActivity.showTimer ? "1" : "0").apply();
            invalidate();
        } else if (t == 409) {
            MainActivity.dailyMenu = true;
            showPage(PAGE_LEVELS);
        } else if (t >= 460 && t < 460 + THEMES) {
            MainActivity.theme = t - 460;
            MainActivity.prefs.edit().putInt("th", MainActivity.theme).apply();
            applyColors();
            invalidate();
            sendAccessibilityEvent(AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED);
        } else if (t == 411) {
            statsOpen = true;
            invalidate();
            sendAccessibilityEvent(AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED);
        } else if (t == 412 && game.active && game.solved) {
            host.share(shareText());
        } else if (t == 413 && game.active && game.solved) {
            host.rateTapped();
        } else if (t == 406 && cancellable()) {
            game.restart();
            MainActivity.save();
            closeMenu();
        } else if ((t == 407 || t == 499) && cancellable()) {
            closeMenu();
        }
    }

    private String shareText() {
        String result = levelText() + " \u00b7 " + clock(game.time(0));
        if (!MainActivity.dailyDate.isEmpty()) return text[S_DAILY] + " " + dateText(MainActivity.dailyDate) + " \u00b7 " + result + "\n" + SITE + langPath + "daily/";
        return text[S_TITLE] + " \u00b7 " + result + "\n" + SITE + langPath + "?p=" + digits(game.given);
    }

    float statsX;
    float statsW;
    float statsTop;
    float statsRowH;
    int statsLines;

    private void layoutStats(int w, int h) {
        float base = Math.min(w - insetL - insetR, h - insetT - insetB);
        statsW = base * 0.9f;
        statsLines = 0;
        int[] a = MainActivity.stats();
        for (int level = 0; level < Sudoku.LEVELS; level++) if (a[level * 4] > 0 || a[level * 4 + 1] > 0) statsLines++;
        float rows = 1.4f + 1 + statsLines + 1.2f + 1.2f;
        statsRowH = Math.min(base * 0.085f, (h - insetT - insetB) * 0.94f / rows);
        float total = statsRowH * rows;
        statsX = insetL + (w - insetL - insetR - statsW) / 2;
        statsTop = insetT + (h - insetT - insetB - total) / 2;
    }

    private RectF statsCloseRect() {
        float y = statsTop + statsRowH * (1.4f + 1 + statsLines + 1.2f);
        float side = statsRowH * 0.4f;
        return new RectF(statsX + side, y, statsX + statsW - side, y + statsRowH);
    }

    private String[] statsRow(int level, int[] a) {
        int p = a[level * 4], s = a[level * 4 + 1], t = a[level * 4 + 2], b = a[level * 4 + 3];
        return new String[] {levelName(level), s + " / " + p, b > 0 ? clock(b * 1000L) : "-", s > 0 ? clock(Math.round((double) t / s) * 1000L) : "-"};
    }

    private void drawStats(Canvas c) {
        c.drawColor(cDim);
        layoutStats(getWidth(), getHeight());
        RectF close = statsCloseRect();
        fillRect(c, statsX, statsTop, statsX + statsW, close.bottom + statsRowH * 0.4f, cPanel, statsRowH * 0.3f);
        float cx = statsX + statsW / 2;
        drawText(c, text[S_STATS], cx, statsTop + statsRowH * 0.75f, fit(text[S_STATS], statsRowH * 0.55f, statsW * 0.9f), cKeyText, Typeface.DEFAULT_BOLD);
        float[] colX = {statsX + statsW * 0.2f, statsX + statsW * 0.45f, statsX + statsW * 0.66f, statsX + statsW * 0.86f};
        float colW = statsW * 0.2f;
        float y = statsTop + statsRowH * 1.4f + statsRowH / 2;
        String[] head = {"", text[S_PLAYED], text[S_BEST], text[S_AVERAGE]};
        for (int k = 1; k < 4; k++) drawText(c, head[k], colX[k], y, fit(head[k], statsRowH * 0.3f, colW), cMuted, Typeface.DEFAULT);
        int[] a = MainActivity.stats();
        for (int level = 0; level < Sudoku.LEVELS; level++) {
            if (a[level * 4] == 0 && a[level * 4 + 1] == 0) continue;
            y += statsRowH;
            String[] cells = statsRow(level, a);
            for (int k = 0; k < 4; k++) drawText(c, cells[k], colX[k], y, fit(cells[k], statsRowH * 0.38f, k == 0 ? statsW * 0.28f : colW), cKeyText, k == 0 ? Typeface.DEFAULT_BOLD : Typeface.DEFAULT);
        }
        String streak = text[S_STREAK] + ": " + MainActivity.streak();
        drawText(c, streak, cx, y + statsRowH * 1.1f, fit(streak, statsRowH * 0.38f, statsW * 0.9f), cMuted, Typeface.DEFAULT);
        fillRect(c, close.left, close.top + statsRowH * 0.08f, close.right, close.bottom - statsRowH * 0.08f, cKey, statsRowH * 0.25f);
        drawLabel(c, text[S_CANCEL], G_BACK, close, statsRowH * 0.4f, cKeyText, Typeface.DEFAULT);
    }

    private int statsTarget(float x, float y) {
        layoutStats(getWidth(), getHeight());
        RectF close = statsCloseRect();
        if (close.contains(x, y)) return 431;
        if (x < statsX || x > statsX + statsW || y < statsTop || y > close.bottom + statsRowH * 0.4f) return 431;
        return 430;
    }

    private String statsSummary() {
        StringBuilder sb = new StringBuilder(text[S_STATS]);
        int[] a = MainActivity.stats();
        for (int level = 0; level < Sudoku.LEVELS; level++) {
            if (a[level * 4] == 0 && a[level * 4 + 1] == 0) continue;
            String[] cells = statsRow(level, a);
            sb.append(". ").append(cells[0]).append(": ").append(text[S_PLAYED]).append(' ').append(cells[1]).append(", ").append(text[S_BEST]).append(' ').append(cells[2]).append(", ").append(text[S_AVERAGE]).append(' ').append(cells[3]);
        }
        return sb.append(". ").append(text[S_STREAK]).append(": ").append(MainActivity.streak()).toString();
    }

    private void closeStats() {
        statsOpen = false;
        invalidate();
        sendAccessibilityEvent(AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED);
    }

    private void startGame(int level) {
        if (MainActivity.pendingLevel >= 0) return;
        menuOpen = false;
        menuPage = PAGE_MAIN;
        statsOpen = false;
        idle = false;
        game.pause(SystemClock.elapsedRealtime());
        stopClock();
        wasGenerating = true;
        host.generate(level, MainActivity.dailyMenu);
        invalidate();
        sendAccessibilityEvent(AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED);
    }

    private void openMenu() {
        menuOpen = true;
        menuPage = PAGE_MAIN;
        game.pause(SystemClock.elapsedRealtime());
        stopClock();
        invalidate();
        sendAccessibilityEvent(AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED);
    }

    private void closeMenu() {
        menuOpen = false;
        menuPage = PAGE_MAIN;
        statsOpen = false;
        idle = false;
        awake.input(SystemClock.elapsedRealtime());
        resumeIfAllowed();
        sendAccessibilityEvent(AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED);
    }

    private String levelName(int level) {
        return text[level < 4 ? level : S_MASTER];
    }

    private String levelText() {
        String name = levelName(game.level);
        return game.rating > 0 ? name + " " + String.format(Locale.getDefault(), "%.1f", game.rating / 10.0) : name;
    }

    String menuLabel(int id) {
        if (id < 405) return levelName(id - 400);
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
        if (id >= 460) return id - 460 < PAPER + 1 ? text[S_THEME_NAME + id - 460] : text[S_THEME_LATER + id - 465];
        return text[id == 406 ? S_RESTART : S_CANCEL];
    }

    public AccessibilityNodeProvider getAccessibilityNodeProvider() {
        if (nodes == null) nodes = new BoardNodes(this);
        return nodes;
    }

    public boolean dispatchHoverEvent(MotionEvent e) {
        AccessibilityManager manager = (AccessibilityManager) getContext().getSystemService(Context.ACCESSIBILITY_SERVICE);
        if (!manager.isTouchExplorationEnabled()) return super.dispatchHoverEvent(e);
        int t = e.getActionMasked() == MotionEvent.ACTION_HOVER_EXIT ? -1 : axTargetAt(e.getX(), e.getY());
        if (t != hovered) {
            if (hovered >= 0) axEvent(hovered, AccessibilityEvent.TYPE_VIEW_HOVER_EXIT);
            if (t >= 0) axEvent(t, AccessibilityEvent.TYPE_VIEW_HOVER_ENTER);
            hovered = t;
        }
        return true;
    }

    int axTargetAt(float x, float y) {
        if (MainActivity.pendingLevel >= 0) return -1;
        if (overlay()) {
            if (statsOpen) return statsTarget(x, y);
            int t = menuTarget(x, y);
            return t >= 400 && t < 499 ? t : -1;
        }
        return target(x, y);
    }

    void axEvent(int id, int type) {
        if (getParent() == null) return;
        AccessibilityEvent event = AccessibilityEvent.obtain(type);
        event.setSource(this, id);
        event.setPackageName(getContext().getPackageName());
        event.setClassName(axClass(id));
        event.getText().add(axLabel(id));
        getParent().requestSendAccessibilityEvent(this, event);
    }

    int[] axTargets() {
        if (MainActivity.pendingLevel >= 0) return new int[] {420};
        if (overlay()) {
            if (statsOpen) return new int[] {430, 431};
            layoutMenu(getWidth(), getHeight());
            int n = 1;
            for (int[] row : menuSpec) n += row.length;
            int[] ids = new int[n];
            int k = 0;
            ids[k++] = 410;
            for (int[] row : menuSpec) for (int id : row) ids[k++] = id;
            return ids;
        }
        boolean hint = game.active && game.hintActive();
        boolean row = rowAction() != ROW_NONE;
        int[] ids = new int[(hint || row ? 93 : 92) + TOOLS];
        int n = 0;
        ids[n++] = 301;
        ids[n++] = 300;
        if (hint) ids[n++] = 302;
        else if (row) ids[n++] = ROW_TARGET;
        for (int i = 0; i < 81; i++) ids[n++] = i;
        for (int d = 1; d <= 9; d++) ids[n++] = 99 + d;
        for (int i = 0; i < TOOLS; i++) ids[n++] = 200 + i;
        return ids;
    }

    String axClass(int id) {
        return axClickable(id) ? "android.widget.Button" : "android.widget.TextView";
    }

    boolean axClickable(int id) {
        if (id == 302) return explainable();
        if (id == ROW_TARGET) return rowAction() != ROW_NONE;
        return id != 301 && id != 410 && id != 420 && id != 430 && id != 441 && !menuText(id);
    }

    String axLabel(int id) {
        if (id == 420) return text[S_PREPARING];
        if (id == 430) return statsSummary();
        if (id == 431) return text[S_CANCEL];
        if (id == 410) return String.join(". ", titleTexts());
        if (id >= 470 && id < 475) return text[S_RESUME] + ", " + levelName(id - 470);
        if (id >= 400) return menuLabel(id);
        if (id == 301) return game.active ? (MainActivity.showTimer ? levelText() + ", " + clock(game.time(SystemClock.elapsedRealtime())) : levelText()) + (game.limited ? ", " + mistakesLine() : "") : "";
        if (id == 300) return text[S_NEW];
        if (id == ROW_TARGET) {
            String label = rowLabel();
            return label == null ? "" : label;
        }
        if (id == 302) {
            String message = hintMessage();
            return game.hintKind == Game.HINT_PLACE ? message + ". " + text[S_AGAIN] + ". " + text[S_EXPLAIN] : message;
        }
        if (id >= 200) return toolLabel(id - 200);
        if (id >= 100) {
            if (colorMode) return id - 99 <= 6 ? text[S_COLOR] + " " + (id - 99) : text[S_ERASE];
            int left = game.active ? Math.max(0, game.remaining(id - 99)) : 9;
            return DIGITS[id - 99] + ", " + text[S_LEFT].replace("#", Integer.toString(left));
        }
        String label = text[S_ROWLABEL] + " " + (Sudoku.ROW[id] + 1) + ", " + text[S_COLLABEL] + " " + (Sudoku.COL[id] + 1);
        if (!game.active) return label;
        int v = game.value[id];
        String paint = game.color[id] != 0 ? ", " + text[S_COLOR] + " " + game.color[id] : "";
        if (v != 0) return label + ", " + DIGITS[v] + (game.conflict(id) || game.wrong(id) ? ", " + text[S_WRONG] : "") + paint;
        StringBuilder notes = new StringBuilder(label);
        if (game.notes[id] != 0) {
            notes.append(", ").append(text[S_NOTE]);
            for (int d = 1; d <= 9; d++) if ((game.notes[id] & Sudoku.bit(d)) != 0) notes.append(' ').append(d);
        }
        if (game.corner[id] != 0) {
            notes.append(", ").append(text[S_CORNER]);
            for (int d = 1; d <= 9; d++) if ((game.corner[id] & Sudoku.bit(d)) != 0) notes.append(' ').append(d);
        }
        return notes.append(paint).toString();
    }

    boolean axEnabled(int id) {
        boolean playable = game.active && !game.over();
        if (id < 81) return playable;
        if (id < 109) return playable && (colorMode ? id - 99 <= 7 : game.remaining(id - 99) > 0);
        if (id < 200 + TOOLS) return playable && (id != 200 || !game.history.isEmpty());
        return true;
    }

    boolean axSelected(int id) {
        if (id < 81) return id == game.selected;
        if (id < 109) return colorMode ? id - 99 <= 7 && game.brush == (id - 99 <= 6 ? id - 99 : 0) : id - 99 == game.sticky;
        if (id == 202) return game.noteMode;
        if (id == 205) return colorMode;
        if (id == 204) return game.active && game.hintActive() && game.hintKind == Game.HINT_PLACE;
        if (id >= 460 && id < 460 + THEMES) return id - 460 == MainActivity.theme;
        return false;
    }

    Rect axRect(int id) {
        if (id == 420) return new Rect(0, 0, getWidth(), getHeight());
        if (id == 430 || id == 431) {
            layoutStats(getWidth(), getHeight());
            RectF close = statsCloseRect();
            if (id == 431) return new Rect((int) close.left, (int) close.top, (int) close.right, (int) close.bottom);
            return new Rect((int) statsX, (int) statsTop, (int) (statsX + statsW), (int) close.top);
        }
        if (id == 410) return new Rect((int) menuX, (int) menuTop, (int) (menuX + menuW), (int) (menuTop + menuTitleH));
        if (id >= 400) {
            for (int row = 0; row < menuRows; row++) {
                for (int item = 0; item < menuSpec[row].length; item++) {
                    if (menuSpec[row][item] != id) continue;
                    RectF r = menuItemRect(row, item);
                    return new Rect((int) r.left, (int) r.top, (int) r.right, (int) r.bottom);
                }
            }
            return new Rect();
        }
        if (id == 301) return new Rect((int) topX, (int) topY, (int) (topX + topW - topH * 0.9f), (int) (topY + topH));
        if (id == 300) return new Rect((int) (topX + topW - topH * 0.9f), (int) topY, (int) (topX + topW), (int) (topY + topH));
        if (id == 302 || id == ROW_TARGET) return new Rect((int) msgX, (int) msgY, (int) (msgX + msgW), (int) (msgY + msgH));
        if (id >= 200) return new Rect((int) toolX[id - 200], (int) toolY, (int) (toolX[id - 200] + toolW), (int) (toolY + toolH));
        if (id >= 100) return new Rect((int) keyX[id - 100], (int) keyY[id - 100], (int) (keyX[id - 100] + keyW), (int) (keyY[id - 100] + keyH));
        float x = boardX + Sudoku.COL[id] * cell;
        float y = boardY + Sudoku.ROW[id] * cell;
        return new Rect((int) x, (int) y, (int) (x + cell), (int) (y + cell));
    }

    void activate(int t) {
        if (MainActivity.pendingLevel >= 0 || t < 0) return;
        input();
        if (overlay()) {
            if (statsOpen) {
                if (t == 431) closeStats();
            } else if (t >= 400 && t != 410 && t != 420) menuAction(t);
            return;
        }
        if (t < 81) finish(game.tap(t));
        else if (t >= 100 && t <= 300) act(t);
        else if (t == 302 && explainable()) act(t);
        else if (t == ROW_TARGET && rowAction() != ROW_NONE) act(t);
    }

    boolean back() {
        if (statsOpen) {
            closeStats();
            return true;
        }
        if (overlay() && menuPage != PAGE_MAIN) {
            showPage(PAGE_MAIN);
            return true;
        }
        if (menuOpen && cancellable()) {
            closeMenu();
            return true;
        }
        return false;
    }

    protected void onAttachedToWindow() {
        super.onAttachedToWindow();
        requestApplyInsets();
    }

    public WindowInsets onApplyWindowInsets(WindowInsets insets) {
        insetL = insets.getSystemWindowInsetLeft();
        insetT = insets.getSystemWindowInsetTop();
        insetR = insets.getSystemWindowInsetRight();
        insetB = insets.getSystemWindowInsetBottom();
        if (Build.VERSION.SDK_INT >= 28) applyCutout(insets);
        layout(getWidth(), getHeight());
        invalidate();
        return insets;
    }

    private void applyCutout(WindowInsets insets) {
        DisplayCutout cutout = insets.getDisplayCutout();
        if (cutout == null) return;
        insetL = Math.max(insetL, cutout.getSafeInsetLeft());
        insetT = Math.max(insetT, cutout.getSafeInsetTop());
        insetR = Math.max(insetR, cutout.getSafeInsetRight());
        insetB = Math.max(insetB, cutout.getSafeInsetBottom());
    }
}
