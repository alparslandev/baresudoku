package com.baresudoku;

import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.RectF;
import android.graphics.Typeface;
import java.util.ArrayList;

import static com.baresudoku.Words.*;

final class Why {
    static final int PREV = 310;
    static final int NEXT = 311;
    static final int CLOSE = 312;
    static final int BODY = 313;

    static final class Page {
        int section;
        final ArrayList<String> rows = new ArrayList<>();
        final ArrayList<Boolean> gaps = new ArrayList<>();
    }

    final BoardView view;
    final Game game;
    final Pen pen;
    final Colors colors;
    final Layout layout;
    final Words words;
    final String[] text;
    Explain explain;
    boolean open;
    int page;
    final ArrayList<Page> pages = new ArrayList<>();
    float builtWidth;
    float builtHeight;
    final RectF panel = new RectF();
    final RectF prev = new RectF();
    final RectF next = new RectF();
    final RectF close = new RectF();
    final RectF body = new RectF();
    float headerH;
    float bodySize;
    float rowH;

    Why(BoardView view) {
        this.view = view;
        game = view.game;
        pen = view.pen;
        colors = view.colors;
        layout = view.layout;
        words = view.words;
        text = view.text;
    }

    boolean show() {
        if (explain == null) {
            explain = new Explain();
            explain.language(words.lang);
        }
        int n = explain.hint(game.value, game.given);
        if (n == 0) return false;
        Explain.Section last = explain.sections.get(n - 1);
        if (last.cell != game.hintCell || last.digit != game.hintDigit) return false;
        open = true;
        page = 0;
        builtWidth = 0;
        return true;
    }

    void hide() {
        open = false;
        pages.clear();
    }

    boolean live() {
        if (open && !(game.active && game.hintActive() && game.hintKind == Game.HINT_PLACE)) hide();
        return open;
    }

    Explain.Section section() {
        if (!live() || explain.sections.isEmpty()) return null;
        arrange();
        return explain.sections.get(pages.isEmpty() ? 0 : pages.get(page).section);
    }

    void turn(int step) {
        arrange();
        int to = page + step;
        if (to < 0 || to >= pages.size()) return;
        page = to;
    }

    String title(Explain.Section s) {
        if (s.tech == 0) return words.hintMessage();
        int t = s.tech;
        return text[t < 7 ? S_TECH + t - 1 : S_TECH_EXTRA + t - 7];
    }

    String counter() {
        return (page + 1) + "/" + pages.size();
    }

    boolean rtl() {
        String l = words.lang;
        return l.equals("ar") || l.equals("fa") || l.equals("he") || l.equals("ur") || l.equals("ug") || l.equals("azb");
    }

    private void measure() {
        float top = Math.min(layout.toolY, layout.msgY);
        float bottom = layout.keyY[layout.n - 1] + layout.keyH;
        float left = Math.min(layout.toolX[0], layout.keyX[0]);
        float right = Math.max(layout.toolX[Layout.TOOLS - 1] + layout.toolW, layout.keyX[layout.n - 1] + layout.keyW);
        if (layout.landscape) {
            left = layout.msgX;
            right = layout.msgX + layout.msgW;
        }
        float inset = layout.toolInset;
        panel.set(left + inset, top + inset, right - inset, bottom - inset);
        float unit = Math.min(layout.msgH, panel.height() / 6);
        headerH = unit;
        float button = unit * 1.05f;
        float pad = unit * 0.3f;
        bodySize = Math.max(unit * 0.32f, 11 * layout.cell / 40);
        rowH = bodySize * 1.32f;
        float by = panel.bottom - pad * 0.6f - button;
        float bw = Math.min(panel.width() / 3.4f, button * 2.2f);
        prev.set(panel.left + pad, by, panel.left + pad + bw, by + button);
        next.set(panel.right - pad - bw, by, panel.right - pad, by + button);
        close.set(panel.centerX() - bw / 2, by, panel.centerX() + bw / 2, by + button);
        if (rtl()) {
            RectF swap = new RectF(prev);
            prev.set(next);
            next.set(swap);
        }
        body.set(panel.left + pad, panel.top + headerH, panel.right - pad, by - pad * 0.6f);
    }

    private void arrange() {
        measure();
        if (builtWidth == body.width() && builtHeight == body.height() && !pages.isEmpty()) return;
        builtWidth = body.width();
        builtHeight = body.height();
        int at = Math.min(page, pages.size() - 1);
        int keep = pages.isEmpty() ? -1 : pages.get(at).section, within = 0;
        for (int i = at - 1; keep >= 0 && i >= 0 && pages.get(i).section == keep; i--) within++;
        pages.clear();
        pen.paint.setTextSize(bodySize);
        pen.paint.setTypeface(Typeface.DEFAULT);
        int rows = Math.max(1, (int) (body.height() / rowH));
        for (int i = 0; i < explain.sections.size(); i++) {
            Explain.Section s = explain.sections.get(i);
            Page p = new Page();
            p.section = i;
            pages.add(p);
            boolean gap = false;
            for (int k = 0; k < s.count; k++) {
                String line = explain.lines.get(s.first + k);
                if (line.isEmpty()) {
                    gap = !p.rows.isEmpty();
                    continue;
                }
                ArrayList<String> wrapped = wrap(line, body.width());
                if (!p.rows.isEmpty() && p.rows.size() + wrapped.size() + (gap ? 1 : 0) > rows) {
                    p = new Page();
                    p.section = i;
                    pages.add(p);
                    gap = false;
                }
                for (int w = 0; w < wrapped.size(); w++) {
                    if (gap && w == 0) {
                        p.rows.add("");
                        p.gaps.add(true);
                    }
                    if (p.rows.size() >= rows && w > 0) {
                        p = new Page();
                        p.section = i;
                        pages.add(p);
                    }
                    p.rows.add(wrapped.get(w));
                    p.gaps.add(false);
                }
                gap = false;
            }
        }
        page = 0;
        if (keep >= 0) for (int i = 0; i < pages.size(); i++) if (pages.get(i).section == keep) {
            page = i;
            while (within-- > 0 && page + 1 < pages.size() && pages.get(page + 1).section == keep) page++;
            break;
        }
    }

    private ArrayList<String> wrap(String line, float width) {
        ArrayList<String> out = new ArrayList<>();
        String rest = line;
        while (pen.paint.measureText(rest) > width) {
            int cut = pen.paint.breakText(rest, true, width, null);
            int space = rest.lastIndexOf(' ', cut);
            int at = space > 0 ? space : Math.max(1, cut);
            out.add(rest.substring(0, at));
            rest = rest.substring(space > 0 ? at + 1 : at);
        }
        out.add(rest);
        return out;
    }

    void draw(Canvas c) {
        Explain.Section s = section();
        if (s == null) return;
        pen.fillRect(c, panel.left, panel.top, panel.right, panel.bottom, colors.key, layout.toolW * 0.15f);
        String head = title(s);
        String count = counter();
        float countSize = headerH * 0.34f;
        float countW = pen.width(count, countSize, Typeface.DEFAULT);
        float headSize = pen.fit(head, headerH * 0.4f, body.width() - countW - headerH * 0.4f);
        Page p = pages.get(page);
        boolean flip = rtl();
        float hy = panel.top + headerH * 0.55f;
        pen.paint.setTextSize(headSize);
        pen.paint.setTypeface(Typeface.DEFAULT_BOLD);
        float headW = pen.paint.measureText(head);
        pen.drawText(c, head, flip ? body.right - headW / 2 : body.left + headW / 2, hy, headSize, colors.accent, Typeface.DEFAULT_BOLD);
        pen.drawText(c, count, flip ? body.left + countW / 2 : body.right - countW / 2, hy, countSize, colors.muted, Typeface.DEFAULT);
        pen.paint.setStyle(Paint.Style.FILL);
        pen.paint.setColor(colors.keyText);
        pen.paint.setTextSize(bodySize);
        pen.paint.setTypeface(Typeface.DEFAULT);
        float y = body.top;
        for (int i = 0; i < p.rows.size(); i++) {
            String row = p.rows.get(i);
            if (p.gaps.get(i)) {
                y += rowH * 0.5f;
                continue;
            }
            pen.paint.setTextAlign(flip ? Paint.Align.RIGHT : Paint.Align.LEFT);
            c.drawText(row, flip ? body.right : body.left, y + rowH * 0.5f - (pen.paint.ascent() + pen.paint.descent()) / 2, pen.paint);
            y += rowH;
        }
        pen.paint.setTextAlign(Paint.Align.CENTER);
        button(c, prev, flip ? "\u203a" : "\u2039", page > 0);
        button(c, next, flip ? "\u2039" : "\u203a", page < pages.size() - 1);
        float radius = close.height() * 0.3f;
        pen.fillRect(c, close.left, close.top, close.right, close.bottom, colors.bg, radius);
        pen.drawGlyph(c, Pen.G_CLOSE, close.centerX(), close.centerY(), close.height() * 0.32f, colors.keyText);
    }

    private void button(Canvas c, RectF r, String mark, boolean enabled) {
        pen.fillRect(c, r.left, r.top, r.right, r.bottom, colors.bg, r.height() * 0.3f);
        pen.drawText(c, mark, r.centerX(), r.centerY(), r.height() * 0.62f, enabled ? colors.accent : colors.muted, Typeface.DEFAULT_BOLD);
    }

    int target(float x, float y) {
        if (!live()) return -1;
        arrange();
        if (prev.contains(x, y)) return PREV;
        if (next.contains(x, y)) return NEXT;
        if (close.contains(x, y)) return CLOSE;
        if (panel.contains(x, y)) return BODY;
        return -1;
    }

    String spoken() {
        Explain.Section s = section();
        if (s == null) return "";
        StringBuilder b = new StringBuilder(title(s)).append(". ").append(counter());
        Page p = pages.get(page);
        for (int i = 0; i < p.rows.size(); i++) if (!p.gaps.get(i)) b.append(' ').append(p.rows.get(i));
        return b.toString();
    }

    RectF bounds(int id) {
        arrange();
        return id == PREV ? prev : id == NEXT ? next : id == CLOSE ? close : panel;
    }
}
