package com.baresudoku;

import android.os.LocaleList;
import android.view.accessibility.AccessibilityEvent;

final class SupportView extends BoardView {
    static final int NONE = -1;
    static final int BECOME = 0;
    static final int TIP = 1;
    static final int RESTORE = 2;
    static final int THANKS = 3;
    static final int FAIL = 4;
    static final int NOTHING = 5;
    static final int WAIT = 6;
    static final int OFF = 7;
    static final int PERKS_TEXT = 8;
    static final int PERKS = 426;
    static final int TIP_FIRST = 442;
    static final int RESTORE_BUTTON = 445;
    static final int STATUS = 447;
    static final int BUY = 448;
    static final String[] HEARTS = {"♥", "♥♥", "♥♥♥"};
    static final float STATUS_SCALE = 0.62f;
    static final int FETCH_CELLS_LEFT = 10;
    final String[] words;
    boolean pricesFetched;
    boolean wasOpen;
    String spokenStatus;

    SupportView(MainActivity activity) {
        super(activity);
        String pack = SupportTexts.EN;
        LocaleList locales = LocaleList.getDefault();
        int found = -1;
        for (int i = 0; i < locales.size() && found == -1; i++) found = Lang.index(locales.get(i));
        if (found >= 0) pack = SupportTexts.PACKS[found];
        words = pack.split("\n");
        Store.start(activity);
    }

    boolean supportShown() {
        return menu.page == Menu.PAGE_MAIN;
    }

    int[][] buildMenuSpec() {
        int[][] rows = super.buildMenuSpec();
        if (menu.page == Menu.PAGE_SETTINGS) {
            int[][] out = new int[rows.length + 1][];
            System.arraycopy(rows, 0, out, 0, rows.length - 1);
            out[rows.length - 1] = new int[] {RESTORE_BUTTON};
            out[rows.length] = rows[rows.length - 1];
            return out;
        }
        if (menu.page == Menu.PAGE_LEVELS && Daily.menu && !menu.variantsOpen && Daily.locked()) {
            java.util.ArrayList<int[]> offer = new java.util.ArrayList<>();
            for (int[] row : rows) {
                if (row[0] == Menu.BACK) {
                    offer.add(new int[] {PERKS});
                    offer.add(new int[] {BUY});
                    if (supportStatus() != null) offer.add(new int[] {STATUS});
                }
                offer.add(row);
            }
            return offer.toArray(new int[0][]);
        }
        if (!supportShown()) return rows;
        java.util.ArrayList<int[]> out = new java.util.ArrayList<>();
        if (!Store.supporter()) {
            out.add(new int[] {PERKS});
            out.add(new int[] {BUY});
        }
        out.add(new int[] {TIP_FIRST, TIP_FIRST + 1, TIP_FIRST + 2});
        if (supportStatus() != null) out.add(new int[] {STATUS});
        for (int[] row : rows) out.add(row);
        return out.toArray(new int[0][]);
    }

    float rowScale(int id) {
        return id == STATUS || id == PERKS ? STATUS_SCALE : super.rowScale(id);
    }

    boolean menuText(int id) {
        return id == STATUS || id == PERKS || super.menuText(id);
    }

    int menuTextColor(int id) {
        if (id == PERKS) return colors.keyText;
        return id == STATUS && Store.shownStatus() == THANKS ? colors.accent : super.menuTextColor(id);
    }

    boolean menuStrong(int id) {
        return id == BUY || super.menuStrong(id);
    }

    String menuLabel(int id) {
        if (id == BUY || id == RESTORE_BUTTON || (id >= TIP_FIRST && id < TIP_FIRST + HEARTS.length)) return supportLabel(id, false);
        if (id == STATUS) return supportStatus();
        if (id == PERKS) return words[PERKS_TEXT];
        return super.menuLabel(id);
    }

    int menuGlyph(int id) {
        if (id == BUY) return Pen.G_HEART;
        if (id == RESTORE_BUTTON) return Pen.G_RESTORE;
        return super.menuGlyph(id);
    }

    void menuAction(int t) {
        if (t == BUY && !Store.supporter()) Store.buy(host, Store.SUPPORTER);
        else if (t >= TIP_FIRST && t < TIP_FIRST + HEARTS.length) Store.buy(host, Store.TIPS[t - TIP_FIRST]);
        else if (t == RESTORE_BUTTON) Store.restore(host);
        else if (t != STATUS && t != PERKS) super.menuAction(t);
    }

    protected void onDraw(android.graphics.Canvas c) {
        boolean open = overlay();
        if (open && !wasOpen) {
            Store.status = NONE;
            Store.load(host);
        } else if (!open && wasOpen) {
            Store.status = NONE;
        }
        wasOpen = open;
        super.onDraw(c);
    }

    void finish(boolean changed) {
        boolean wasRecorded = MainActivity.recorded;
        super.finish(changed);
        if (!game.active) return;
        if (game.solved) {
            if (!wasRecorded && MainActivity.recorded) Store.load(host);
            return;
        }
        int left = 0;
        for (int i = 0; i < game.size; i++) if (game.value[i] == 0) left++;
        if (left > FETCH_CELLS_LEFT) {
            pricesFetched = false;
        } else if (!pricesFetched) {
            pricesFetched = true;
            Store.load(host);
        }
    }

    void storeChanged() {
        if (!Store.supporter()) {
            menu.variantsOpen = false;
            if (!MainActivity.variantOpen(MainActivity.menuKind)) MainActivity.menuKind = -1;
        }
        applyColors();
        invalidate();
        String status = overlay() ? supportStatus() : null;
        if (status != null && !status.equals(spokenStatus)) announceForAccessibility(status);
        spokenStatus = status;
        sendAccessibilityEvent(AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED);
    }

    String supportStatus() {
        int status = Store.shownStatus();
        if (status == WAIT && !Store.busy && Store.status != WAIT) return null;
        return status == NONE ? null : words[status];
    }

    String supportLabel(int id, boolean spoken) {
        if (id == BUY) {
            String price = Store.price(Store.SUPPORTER);
            return price == null ? words[BECOME] : words[BECOME] + " · " + price;
        }
        if (id >= TIP_FIRST && id < TIP_FIRST + HEARTS.length) {
            int i = id - TIP_FIRST;
            String price = Store.price(Store.TIPS[i]);
            if (spoken) return price == null ? words[TIP] + " " + (i + 1) : words[TIP] + ", " + price;
            return price == null ? HEARTS[i] : HEARTS[i] + " " + price;
        }
        return words[RESTORE];
    }

    String axLabel(int id) {
        if (id >= TIP_FIRST && id < TIP_FIRST + HEARTS.length) return supportLabel(id, true);
        if (id == STATUS) {
            String status = supportStatus();
            return status == null ? "" : status;
        }
        return super.axLabel(id);
    }
}
