#include "app.h"

static const float GLYPH_PATHS[] = {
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
static const int GLYPH_START[] = {0, 46, 58, 68, 92, 127, 228, 237, 270, 282, 350, 381, 403, 425, 465};

void drawGlyph(int kind, float cx, float cy, float s, uint32_t color) {
    const float *v = GLYPH_PATHS + GLYPH_START[kind], *end = GLYPH_PATHS + GLYPH_START[kind + 1];
    pathBegin();
    while (v < end) {
        int op = (int)*v++;
        if (op == 0) moveTo(cx + v[0] * s, cy + v[1] * s);
        else if (op == 1) lineTo(cx + v[0] * s, cy + v[1] * s);
        else if (op == 2) curveTo(cx + v[0] * s, cy + v[1] * s, cx + v[2] * s, cy + v[3] * s, cx + v[4] * s, cy + v[5] * s);
        else if (op == 3) closeFigure();
        else if (op == 4) {
            if (path) GdipStartPathFigure(path);
            circleTo(cx + v[0] * s, cy + v[1] * s, v[2] * s);
        } else {
            pathStroke(color, s * 0.18f);
            fillCircle(cx + v[0] * s, cy + v[1] * s, v[2] * s, color);
            pathBegin();
        }
        v += op == 2 ? 6 : op >= 4 ? 3 : op == 3 ? 0 : 2;
    }
    pathStroke(color, s * 0.18f);
}

void drawIcon(int kind, float cx, float cy, float s, uint32_t color) {
    float width = s * 0.18f;
    if (kind == 0) {
        pathBegin();
        moveTo(cx + s * 0.65f, cy);
        lineTo(cx - s * 0.6f, cy);
        moveTo(cx - s * 0.1f, cy - s * 0.5f);
        lineTo(cx - s * 0.6f, cy);
        lineTo(cx - s * 0.1f, cy + s * 0.5f);
        pathStroke(color, width);
    } else if (kind == 1) {
        pathBegin();
        moveTo(cx + s * 0.686f, cy - s * 0.234f);
        lineTo(cx + s * 0.234f, cy - s * 0.686f);
        lineTo(cx - s * 0.686f, cy + s * 0.234f);
        lineTo(cx - s * 0.234f, cy + s * 0.686f);
        closeFigure();
        moveTo(cx + s * 0.134f, cy + s * 0.318f);
        lineTo(cx - s * 0.318f, cy - s * 0.134f);
        pathStroke(color, width);
    } else if (kind == 2) {
        pathBegin();
        moveTo(cx - s * 0.3f, cy + s * 0.3f);
        lineTo(cx + s * 0.5f, cy - s * 0.5f);
        pathStroke(color, s * 0.3f);
        pathBegin();
        moveTo(cx - s * 0.3f, cy + s * 0.3f);
        lineTo(cx - s * 0.62f, cy + s * 0.62f);
        pathStroke(color, s * 0.1f);
    } else if (kind == 3) {
        for (int k = 0; k < 9; k++) fillCircle(cx + (k % 3 - 1) * s * 0.5f, cy + (k / 3 - 1) * s * 0.5f, s * 0.12f, color);
    } else if (kind == 5) {
        strokeCircle(cx, cy, s * 0.62f, color, width);
        const float dots[3][2] = {{-0.25f, -0.18f}, {0.08f, -0.32f}, {0.3f, 0.05f}};
        for (int k = 0; k < 3; k++) fillCircle(cx + dots[k][0] * s, cy + dots[k][1] * s, s * 0.11f, color);
    } else {
        strokeCircle(cx, cy - s * 0.15f, s * 0.45f, color, width);
        pathBegin();
        moveTo(cx - s * 0.22f, cy + s * 0.48f);
        lineTo(cx + s * 0.22f, cy + s * 0.48f);
        moveTo(cx - s * 0.15f, cy + s * 0.7f);
        lineTo(cx + s * 0.15f, cy + s * 0.7f);
        pathStroke(color, width);
    }
}
