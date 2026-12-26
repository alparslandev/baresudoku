package com.baresudoku;

import android.os.Build;
import android.view.DisplayCutout;
import android.view.WindowInsets;

final class Layout {
    static final int TOOLS = 6;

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
    int n = 9;

    void arrange(int w, int h, float density, int n) {
        this.n = n;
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
            keyH = (boardY + boardSize - ky) / Math.max(2, n / 3);
            for (int i = 0; i < n; i++) {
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
            float edge = boardSize * 0.27f / (n * n);
            float rowX = boardX - edge;
            float rowW = boardSize + edge * 2;
            keyInset = density / 2;
            keyW = (rowW + keyInset * 2) / n;
            toolInset = rowW / 148;
            toolW = (rowW + toolInset * 2) / TOOLS;
            for (int i = 0; i < TOOLS; i++) toolX[i] = rowX - toolInset + i * toolW;
            for (int i = 0; i < n; i++) {
                keyX[i] = rowX - keyInset + i * keyW;
                keyY[i] = msgY + msgH;
            }
            keyDigit = Math.min(keyH * 0.5f, keyW * 1.05f);
            keyCount = Math.min(keyH * 0.2f, keyW * 0.36f);
            keySlopTop = pad / 2;
            keySlopBottom = Math.min(keyH * 0.3f, pad + spare * 2 / 3);
            keySlopSide = (cw - boardSize) / 2;
        }
        cell = boardSize / n;
    }

    void insets(WindowInsets insets) {
        insetL = insets.getSystemWindowInsetLeft();
        insetT = insets.getSystemWindowInsetTop();
        insetR = insets.getSystemWindowInsetRight();
        insetB = insets.getSystemWindowInsetBottom();
        if (Build.VERSION.SDK_INT >= 28) applyCutout(insets);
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
