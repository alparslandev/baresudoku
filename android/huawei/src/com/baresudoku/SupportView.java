package com.baresudoku;

import android.graphics.Canvas;
import android.graphics.Rect;
import android.graphics.RectF;
import android.graphics.Typeface;
import android.os.LocaleList;
import android.view.accessibility.AccessibilityEvent;

final class SupportView extends BoardView {
    static final int NONE = -1;
    static final int SUPPORT = 0;
    static final int SUPPORTER = 1;
    static final int FREE = 2;
    static final int BECOME = 3;
    static final int TIP = 4;
    static final int RESTORE = 5;
    static final int THANKS = 6;
    static final int FAIL = 7;
    static final int NOTHING = 8;
    static final int WAIT = 9;
    static final int OFF = 10;
    static final int MENU_ROW = 414;
    static final int HEADER = 440;
    static final int TIP_FIRST = 442;
    static final int RESTORE_BUTTON = 445;
    static final int CLOSE = 446;
    static final int STATUS = 447;
    static final int BUY = 448;
    static final int OUTSIDE = 499;
    static final String[] HEARTS = {"♥", "♥♥", "♥♥♥"};
    static final float BUTTONS_TOP = 2.3f;
    static final int FETCH_CELLS_LEFT = 10;
    static final long OFFER_DELAY_MS = 1500;
    final String[] words;
    final Runnable offer = new Runnable() {
        public void run() {
            offerSupport();
        }
    };
    boolean supportOpen;
    boolean pricesFetched;
    float supportX;
    float supportW;
    float supportTop;
    float supportRowH;
    String spokenStatus;

    SupportView(MainActivity activity) {
        super(activity);
        String pack = SupportTexts.EN;
        LocaleList locales = LocaleList.getDefault();
        int found = -1;
        for (int i = 0; i < locales.size() && found == -1; i++) found = Lang.index(locales.get(i));
        if (found >= 0) pack = SupportTexts.PACKS[found];
        words = pack.split("\n");
        HmsStore.start(activity);
    }

    int[][] buildMenuSpec() {
        int[][] rows = super.buildMenuSpec();
        int[][] out = new int[rows.length + 1][];
        int k = 0;
        for (int[] row : rows) {
            out[k++] = row;
            if (row[0] == 441) out[k++] = new int[] {MENU_ROW};
        }
        return out;
    }

    String menuLabel(int id) {
        return id == MENU_ROW ? title() : super.menuLabel(id);
    }

    void menuAction(int t) {
        if (supportOpen) supportAction(t);
        else if (t == MENU_ROW) openSupport();
        else super.menuAction(t);
    }

    int menuTarget(float x, float y) {
        return supportOpen ? supportTarget(x, y) : super.menuTarget(x, y);
    }

    void drawMenu(Canvas c) {
        if (supportOpen) drawSupport(c);
        else super.drawMenu(c);
    }

    boolean back() {
        if (!supportOpen) return super.back();
        closeSupport();
        return true;
    }

    void finish(boolean changed) {
        boolean wasRecorded = MainActivity.recorded;
        super.finish(changed);
        if (!game.active) return;
        if (game.solved) {
            if (!wasRecorded && MainActivity.recorded && !MainActivity.reviewOffered) offerSupportSoon();
            return;
        }
        int left = 0;
        for (int i = 0; i < 81; i++) if (game.value[i] == 0) left++;
        if (left > FETCH_CELLS_LEFT) {
            pricesFetched = false;
        } else if (!pricesFetched) {
            pricesFetched = true;
            HmsStore.load(host);
        }
    }

    void offerSupportSoon() {
        if (HmsStore.paid()) return;
        HmsStore.load(host);
        removeCallbacks(offer);
        postDelayed(offer, OFFER_DELAY_MS);
    }

    void offerSupport() {
        if (HmsStore.paid()) return;
        if (game.active && game.solved && MainActivity.pendingLevel < 0 && !statsOpen && !supportOpen) openSupport();
    }

    void openSupport() {
        supportOpen = true;
        HmsStore.status = NONE;
        HmsStore.load(host);
        invalidate();
        sendAccessibilityEvent(AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED);
    }

    void closeSupport() {
        supportOpen = false;
        HmsStore.status = NONE;
        invalidate();
        sendAccessibilityEvent(AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED);
    }

    void storeChanged() {
        invalidate();
        String status = supportOpen ? supportStatus() : null;
        if (status != null && !status.equals(spokenStatus)) announceForAccessibility(status);
        spokenStatus = status;
        sendAccessibilityEvent(AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED);
    }

    String title() {
        return words[HmsStore.supporter() ? SUPPORTER : SUPPORT];
    }

    String supportStatus() {
        int status = HmsStore.shownStatus();
        return status == NONE ? null : words[status];
    }

    float tipsRow() {
        return HmsStore.supporter() ? BUTTONS_TOP : BUTTONS_TOP + 1;
    }

    float panelRows() {
        return tipsRow() + 4.2f;
    }

    int[] buttons() {
        if (HmsStore.supporter()) return new int[] {TIP_FIRST, TIP_FIRST + 1, TIP_FIRST + 2, RESTORE_BUTTON, CLOSE};
        return new int[] {BUY, TIP_FIRST, TIP_FIRST + 1, TIP_FIRST + 2, RESTORE_BUTTON, CLOSE};
    }

    void layoutSupport() {
        int w = getWidth();
        int h = getHeight();
        float base = Math.min(w - insetL - insetR, h - insetT - insetB);
        supportW = base * 0.9f;
        supportRowH = Math.min(base * 0.095f, (h - insetT - insetB) * 0.94f / panelRows());
        supportX = insetL + (w - insetL - insetR - supportW) / 2;
        supportTop = insetT + (h - insetT - insetB - supportRowH * panelRows()) / 2;
    }

    RectF supportRect(int id) {
        float side = supportRowH * 0.4f;
        float gap = supportRowH * 0.12f;
        float full = supportW - 2 * side;
        if (id >= TIP_FIRST && id < TIP_FIRST + HEARTS.length) {
            float w = (full - gap * (HEARTS.length - 1)) / HEARTS.length;
            float x = supportX + side + (id - TIP_FIRST) * (w + gap);
            float y = supportTop + supportRowH * tipsRow();
            return new RectF(x, y, x + w, y + supportRowH);
        }
        float row = id == BUY ? tipsRow() - 1 : id == RESTORE_BUTTON ? tipsRow() + 1 : tipsRow() + 2.8f;
        float y = supportTop + supportRowH * row;
        return new RectF(supportX + side, y, supportX + side + full, y + supportRowH);
    }

    String supportLabel(int id, boolean spoken) {
        if (id == BUY) {
            String price = HmsStore.price(HmsStore.SUPPORTER);
            return price == null ? words[BECOME] : words[BECOME] + " · " + price;
        }
        if (id >= TIP_FIRST && id < TIP_FIRST + HEARTS.length) {
            int i = id - TIP_FIRST;
            String price = HmsStore.price(HmsStore.TIPS[i]);
            if (spoken) return price == null ? words[TIP] + " " + (i + 1) : words[TIP] + ", " + price;
            return price == null ? HEARTS[i] : HEARTS[i] + " " + price;
        }
        return id == RESTORE_BUTTON ? words[RESTORE] : text[S_CANCEL];
    }

    void drawSupport(Canvas c) {
        c.drawColor(cDim);
        layoutSupport();
        float h = supportRowH;
        fillRect(c, supportX, supportTop, supportX + supportW, supportTop + h * panelRows(), cPanel, h * 0.3f);
        float cx = supportX + supportW / 2;
        String title = title();
        drawText(c, title, cx, supportTop + h * 0.75f, fit(title, h * 0.5f, supportW * 0.9f), cKeyText, Typeface.DEFAULT_BOLD);
        drawText(c, words[FREE], cx, supportTop + h * 1.6f, fit(words[FREE], h * 0.32f, supportW * 0.9f), cMuted, Typeface.DEFAULT);
        float inset = h * 0.08f;
        for (int id : buttons()) {
            RectF r = supportRect(id);
            boolean buy = id == BUY;
            fillRect(c, r.left, r.top + inset, r.right, r.bottom - inset, buy ? cAccent : cKey, h * 0.25f);
            String label = supportLabel(id, false);
            drawText(c, label, r.centerX(), r.centerY(), fit(label, h * 0.4f, r.width() * 0.9f), buy ? cBg : cKeyText, buy ? Typeface.DEFAULT_BOLD : Typeface.DEFAULT);
        }
        String status = supportStatus();
        if (status != null) drawText(c, status, cx, supportTop + h * (tipsRow() + 2.4f), fit(status, h * 0.34f, supportW * 0.9f), HmsStore.shownStatus() == THANKS ? cAccent : cMuted, Typeface.DEFAULT);
    }

    int supportTarget(float x, float y) {
        layoutSupport();
        if (x < supportX || x > supportX + supportW || y < supportTop || y > supportTop + supportRowH * panelRows()) return OUTSIDE;
        for (int id : buttons()) if (supportRect(id).contains(x, y)) return id;
        return HEADER;
    }

    void supportAction(int t) {
        if (t == BUY && !HmsStore.supporter()) HmsStore.buy(host, HmsStore.SUPPORTER);
        else if (t >= TIP_FIRST && t < TIP_FIRST + HEARTS.length) HmsStore.buy(host, HmsStore.TIPS[t - TIP_FIRST]);
        else if (t == RESTORE_BUTTON) HmsStore.restore(host);
        else if (t == CLOSE || t == OUTSIDE) closeSupport();
    }

    int[] axTargets() {
        if (!supportOpen) return super.axTargets();
        layoutSupport();
        int[] buttons = buttons();
        boolean status = supportStatus() != null;
        int[] ids = new int[buttons.length + (status ? 2 : 1)];
        ids[0] = HEADER;
        System.arraycopy(buttons, 0, ids, 1, buttons.length);
        if (status) ids[ids.length - 1] = STATUS;
        return ids;
    }

    String axLabel(int id) {
        if (!supportOpen) return super.axLabel(id);
        if (id == HEADER) return title() + ". " + words[FREE];
        if (id == STATUS) {
            String status = supportStatus();
            return status == null ? "" : status;
        }
        return supportLabel(id, true);
    }

    boolean axClickable(int id) {
        if (!supportOpen) return super.axClickable(id);
        return id != HEADER && id != STATUS;
    }

    Rect axRect(int id) {
        if (!supportOpen) return super.axRect(id);
        layoutSupport();
        RectF r;
        if (id == HEADER) r = new RectF(supportX, supportTop, supportX + supportW, supportTop + supportRowH * (BUTTONS_TOP - 0.1f));
        else if (id == STATUS) r = new RectF(supportX, supportTop + supportRowH * (tipsRow() + 2), supportX + supportW, supportTop + supportRowH * (tipsRow() + 2.8f));
        else r = supportRect(id);
        return new Rect((int) r.left, (int) r.top, (int) r.right, (int) r.bottom);
    }
}
