package com.baresudoku;

final class Colors {
    static final int THEMES = 8;
    static final int PAPER = 4;
    static final int NAVY = 5;
    static final int OLIVE = 6;
    static final int PINK = 7;
    static final int PAPER_BG = 0xFFF3E9D2;
    static final int[] FULL_BG = {PAPER_BG, 0xFF101A2E, 0xFFE8ECDC, 0xFFF9E9EE};
    static final float ENTERED_SHADE = 0.2f;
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

    boolean dark;
    boolean highContrast;
    int bg;
    int line;
    int thick;
    int given;
    int entered;
    int wrong;
    int note;
    int unit;
    int same;
    int selected;
    int key;
    int keyText;
    int muted;
    int panel;
    int dim;
    int accent;
    int corner;
    int diag;
    int[] palette;

    void apply(int theme, boolean systemDark, boolean contrast) {
        boolean paper = theme == PAPER;
        dark = theme == NAVY || (systemDark && theme < PAPER);
        if (dark) {
            bg = 0xFF121212;
            line = 0xFF3A3A3A;
            thick = 0xFFB0B0B0;
            given = 0xFFF0F0F0;
            wrong = 0xFFF28B82;
            note = 0xFFA0A0A0;
            key = 0xFF1F1F1F;
            keyText = 0xFFF0F0F0;
            muted = 0xFF707070;
            panel = 0xFF1F1F1F;
            dim = 0x99000000;
            corner = 0xFFFFAB70;
            diag = 0xFF211D2B;
            palette = PALETTE_DARK;
        } else {
            bg = 0xFFFFFFFF;
            line = 0xFFD0D0D0;
            thick = 0xFF303030;
            given = 0xFF202124;
            wrong = 0xFFD93025;
            note = 0xFF5F6368;
            key = 0xFFF1F3F4;
            keyText = 0xFF202124;
            muted = 0xFF9AA0A6;
            panel = 0xFFFFFFFF;
            dim = 0x66000000;
            corner = 0xFFC2410C;
            diag = 0xFFF3F0FB;
            palette = PALETTE_LIGHT;
        }
        if (paper) {
            bg = PAPER_BG;
            line = 0xFFCDBC99;
            thick = 0xFF3E3426;
            given = 0xFF2A2219;
            wrong = 0xFFB3261E;
            note = 0xFF6A5D4D;
            key = 0xFFE8DCC0;
            keyText = 0xFF2A2219;
            muted = 0xFF9C8E76;
            panel = 0xFFF8F1E2;
            corner = 0xFFA33B0A;
            diag = 0xFFECE0C4;
            palette = PALETTE_PAPER;
        } else if (theme == NAVY) {
            bg = FULL_BG[1];
            line = 0xFF2A3756;
            thick = 0xFFC3CCE0;
            given = keyText = 0xFFE8EDF7;
            wrong = 0xFFFF8A80;
            note = muted = 0xFF97A3BB;
            key = panel = 0xFF1B2741;
            diag = 0xFF1E2A47;
        } else if (theme == OLIVE) {
            bg = FULL_BG[2];
            line = 0xFFBCC6A6;
            thick = 0xFF2F3826;
            given = keyText = 0xFF1F2617;
            wrong = 0xFFB3261E;
            note = 0xFF5C6650;
            key = 0xFFDBE1CB;
            muted = 0xFF8A937C;
            panel = 0xFFF2F5EA;
            corner = 0xFF9A3A0A;
            diag = 0xFFDDE3CB;
            palette = PALETTE_OLIVE;
        } else if (theme == PINK) {
            bg = FULL_BG[3];
            line = 0xFFE0BCCB;
            thick = 0xFF3F2A33;
            given = keyText = 0xFF2D1C23;
            wrong = 0xFFC62828;
            note = 0xFF765A65;
            key = 0xFFF1D9E1;
            muted = 0xFFA38893;
            panel = 0xFFFDF3F6;
            corner = 0xFFA33B0A;
            diag = 0xFFF3DCE4;
            palette = PALETTE_PINK;
        }
        highContrast = contrast;
        if (highContrast && dark) {
            line = 0xFF636363;
            thick = 0xFFE0E0E0;
            given = keyText = 0xFFFFFFFF;
            wrong = 0xFFF8C4BF;
            note = 0xFFD0D0D0;
            muted = 0xFFB2B2B2;
            corner = 0xFFFFC49B;
        } else if (highContrast) {
            line = 0xFF929292;
            thick = 0xFF000000;
            given = keyText = 0xFF000000;
            wrong = 0xFF942119;
            note = 0xFF4B4E52;
            muted = 0xFF5B5E62;
            corner = 0xFF8A2E09;
        }
        int[] tone = (dark ? THEME_DARK : THEME_LIGHT)[theme];
        accent = themeAccent(theme);
        entered = highContrast ? accent : shadeToward(accent, dark ? 0xFFFFFFFF : 0xFF000000, ENTERED_SHADE);
        same = tone[1];
        selected = tone[2];
        unit = tone[3];
    }

    static int shadeToward(int color, int target, float amount) {
        int out = 0xFF000000;
        for (int shift = 0; shift <= 16; shift += 8) {
            int from = (color >> shift) & 255, to = (target >> shift) & 255;
            out |= Math.round(from + (to - from) * amount) << shift;
        }
        return out;
    }

    int themeAccent(int theme) {
        return highContrast ? (dark ? ACCENT_HC_DARK : ACCENT_HC_LIGHT)[theme] : (dark ? THEME_DARK : THEME_LIGHT)[theme][0];
    }
}
