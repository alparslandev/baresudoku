#include "app.h"

float viewW, viewH;
static bool landscape;
float boardX, boardY, boardSize, cell;
float topX, topY, topW, topH;
float msgX, msgY, msgW, msgH;
float toolX[TOOLS], toolY, toolW, toolH, toolInset;
float keyX[9], keyY[9], keyW, keyH;
float keyDigit, keyCount, keySlopTop, keySlopBottom, keySlopSide, keyInset;
static int layoutN;

void layoutWidth(float w, float h) {
    int n = game.n;
    layoutN = n;
    float left = 0, top = 0, cw = w, ch = h;
    if (cw <= 0 || ch <= 0) return;
    float pad = fminf(cw, ch) * 0.03f;
    landscape = cw > ch;
    if (landscape) {
        boardSize = fminf(ch - 2 * pad, cw * 0.55f);
        boardX = left + pad;
        boardY = top + (ch - boardSize) / 2;
        float px = boardX + boardSize + pad * 2;
        float pw = left + cw - pad - px;
        topX = px; topW = pw; topY = boardY; topH = boardSize * 0.11f;
        msgX = px; msgW = pw; msgY = topY + topH + pad; msgH = boardSize * 0.11f;
        toolW = pw / TOOLS; toolH = boardSize * 0.2f; toolY = msgY + msgH + pad; toolInset = toolW * 0.06f;
        for (int i = 0; i < TOOLS; i++) toolX[i] = px + i * toolW;
        float ky = toolY + toolH + pad;
        keyW = pw / 3; keyInset = keyW * 0.06f;
        keyH = (boardY + boardSize - ky) / (n / 3 > 2 ? n / 3 : 2);
        for (int i = 0; i < n; i++) {
            keyX[i] = px + (i % 3) * keyW;
            keyY[i] = ky + (i / 3) * keyH;
        }
        keyDigit = keyH * 0.5f; keyCount = keyH * 0.2f;
        keySlopTop = 0; keySlopBottom = 0; keySlopSide = 0;
    } else {
        topH = cw * 0.10f; msgH = cw * 0.09f; toolH = cw * 0.17f;
        float keyMin = cw * 0.15f, keyMax = cw * 0.22f;
        float fixed = topH + msgH + toolH + keyMin;
        boardSize = fminf(cw - 2 * pad, ch - 2 * pad - fixed - 3 * pad);
        float spare = ch - 2 * pad - fixed - 3 * pad - boardSize;
        keyH = keyMin + fminf(spare, keyMax - keyMin);
        spare -= keyH - keyMin;
        boardX = left + (cw - boardSize) / 2;
        topX = boardX; topW = boardSize; topY = top + pad + spare / 3;
        boardY = topY + topH + pad;
        toolY = boardY + boardSize + pad * 2;
        msgX = boardX; msgW = boardSize; msgY = toolY + toolH;
        float edge = boardSize * 0.27f / (n * n);
        float rowX = boardX - edge, rowW = boardSize + edge * 2;
        keyInset = 0.5f;
        keyW = (rowW + keyInset * 2) / n;
        toolInset = rowW / 148;
        toolW = (rowW + toolInset * 2) / TOOLS;
        for (int i = 0; i < TOOLS; i++) toolX[i] = rowX - toolInset + i * toolW;
        for (int i = 0; i < n; i++) {
            keyX[i] = rowX - keyInset + i * keyW;
            keyY[i] = msgY + msgH;
        }
        keyDigit = fminf(keyH * 0.5f, keyW * 1.05f); keyCount = fminf(keyH * 0.2f, keyW * 0.36f);
        keySlopTop = pad / 2; keySlopBottom = fminf(keyH * 0.3f, pad + spare * 2 / 3); keySlopSide = (cw - boardSize) / 2;
    }
    cell = boardSize / n;
}

void syncLayout(void) {
    if (layoutN != game.n) layoutWidth(viewW, viewH);
}
