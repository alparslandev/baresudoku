package com.baresudoku;

import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.Rect;
import android.graphics.RectF;
import android.graphics.Typeface;
import java.io.IOException;
import java.io.InputStream;

final class OtherGames {
    private static final String[] SCENES = {"cat.webp", "solitaire.webp", "meow.webp"};
    private static final int[] LIGHT = {0xFFFDE7CF, 0xFFD3EBDC, 0xFFE2F1D5};
    private static final int[] LIGHT_EDGE = {0xFFF3D3B0, 0xFFA9D3B9, 0xFFCDE3BB};
    private static final int[] DARK = {0xFF3A2815, 0xFF0F3324, 0xFF1F3018};
    private static final int[] DARK_EDGE = {0xFF573E24, 0xFF1F5640, 0xFF33492A};
    private static final int LIGHT_INK = 0xFF191C20;
    private static final int DARK_INK = 0xFFF1F3F5;
    private final BoardView view;
    private final Bitmap[] scenes = new Bitmap[SCENES.length];
    private final Paint paint = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG);
    private final Path outline = new Path();

    OtherGames(BoardView view) {
        this.view = view;
    }

    void draw(Canvas c, int game, String name, RectF r, float rowH) {
        boolean dark = view.colors.dark;
        float radius = rowH * 0.3f, nameH = rowH * 0.68f;
        RectF scene = new RectF(r.left, r.top, r.right, r.bottom - nameH);
        c.save();
        outline.rewind();
        outline.addRoundRect(r, radius, radius, Path.Direction.CW);
        c.clipPath(outline);
        c.drawColor((dark ? DARK : LIGHT)[game]);
        Bitmap picture = scene(game);
        if (picture != null) c.drawBitmap(picture, crop(picture, scene), scene, paint);
        c.restore();
        view.pen.strokeRect(c, r, (dark ? DARK_EDGE : LIGHT_EDGE)[game], rowH * 0.03f, radius);
        view.pen.drawText(c, name, r.centerX(), r.bottom - nameH / 2, view.pen.fit(name, rowH * 0.34f, r.width() * 0.84f), dark ? DARK_INK : LIGHT_INK, Typeface.DEFAULT_BOLD);
    }

    private static Rect crop(Bitmap picture, RectF scene) {
        int w = picture.getWidth(), h = picture.getHeight();
        int wide = Math.min(w, Math.round(h * scene.width() / scene.height()));
        int tall = Math.min(h, Math.round(w * scene.height() / scene.width()));
        return new Rect((w - wide) / 2, (h - tall) / 2, (w + wide) / 2, (h + tall) / 2);
    }

    private Bitmap scene(int game) {
        if (scenes[game] == null) {
            try (InputStream in = view.getContext().getAssets().open(SCENES[game])) {
                scenes[game] = BitmapFactory.decodeStream(in);
            } catch (IOException e) {
                return null;
            }
        }
        return scenes[game];
    }
}
