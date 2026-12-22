package com.baresudoku;

import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.RectF;
import android.graphics.Typeface;
import android.os.Build;

final class Pen {
    static final Typeface ENTERED_FACE = Build.VERSION.SDK_INT >= 28 ? Typeface.create(Typeface.DEFAULT, 600, false) : Typeface.create("sans-serif-medium", Typeface.NORMAL);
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

    final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG);
    final Path path = new Path();
    final RectF rect = new RectF();

    void drawText(Canvas c, String s, float cx, float cy, float size, int color, Typeface face) {
        paint.setStyle(Paint.Style.FILL);
        paint.setColor(color);
        paint.setTextSize(size);
        paint.setTypeface(face);
        paint.setTextAlign(Paint.Align.CENTER);
        c.drawText(s, cx, cy - (paint.ascent() + paint.descent()) / 2, paint);
    }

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

    void strokeRect(Canvas c, RectF r, int color, float width, float radius) {
        paint.setStyle(Paint.Style.STROKE);
        paint.setStrokeWidth(width);
        paint.setColor(color);
        c.drawRoundRect(r, radius, radius, paint);
        paint.setStyle(Paint.Style.FILL);
    }

    void fillRect(Canvas c, float l, float t, float r, float b, int color, float radius) {
        paint.setStyle(Paint.Style.FILL);
        paint.setColor(color);
        rect.set(l, t, r, b);
        if (radius > 0) c.drawRoundRect(rect, radius, radius, paint);
        else c.drawRect(rect, paint);
    }

    float fit(String s, float size, float maxWidth) {
        paint.setTextSize(size);
        paint.setTypeface(Typeface.DEFAULT);
        float w = paint.measureText(s);
        return w > maxWidth ? size * maxWidth / w : size;
    }

    float width(String s, float size, Typeface face) {
        paint.setTextSize(size);
        paint.setTypeface(face);
        return paint.measureText(s);
    }
}
