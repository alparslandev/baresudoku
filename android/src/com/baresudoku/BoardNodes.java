package com.baresudoku;

import android.graphics.Rect;
import android.graphics.RectF;
import android.os.Bundle;
import android.os.SystemClock;
import android.view.MotionEvent;
import android.view.accessibility.AccessibilityEvent;
import android.view.accessibility.AccessibilityNodeInfo;
import android.view.accessibility.AccessibilityNodeProvider;

import static com.baresudoku.Words.*;

final class BoardNodes extends AccessibilityNodeProvider {
    final BoardView view;
    final Game game;
    final Words words;
    final String[] text;
    final Layout layout;
    final Stats stats;
    final Menu menu;
    final Controls controls;
    int focused = -1;
    int hovered = -1;

    BoardNodes(BoardView view) {
        this.view = view;
        game = view.game;
        words = view.words;
        text = view.text;
        layout = view.layout;
        stats = view.stats;
        menu = view.menu;
        controls = view.controls;
    }

    public AccessibilityNodeInfo createAccessibilityNodeInfo(int id) {
        if (id == AccessibilityNodeProvider.HOST_VIEW_ID) {
            AccessibilityNodeInfo host = AccessibilityNodeInfo.obtain(view);
            view.onInitializeAccessibilityNodeInfo(host);
            int[] ids = ids();
            for (int i = 0; i < ids.length; i++) host.addChild(view, ids[i]);
            return host;
        }
        AccessibilityNodeInfo node = AccessibilityNodeInfo.obtain(view, id);
        node.setPackageName(view.getContext().getPackageName());
        node.setClassName(nodeClass(id));
        node.setParent(view);
        node.setVisibleToUser(true);
        node.setContentDescription(view.axLabel(id));
        boolean clickable = canClick(id);
        node.setClickable(clickable);
        if (clickable) node.addAction(AccessibilityNodeInfo.ACTION_CLICK);
        node.setEnabled(canUse(id));
        node.setSelected(chosen(id));
        node.setFocusable(true);
        node.setAccessibilityFocused(id == focused);
        node.addAction(id == focused ? AccessibilityNodeInfo.ACTION_CLEAR_ACCESSIBILITY_FOCUS : AccessibilityNodeInfo.ACTION_ACCESSIBILITY_FOCUS);
        Rect bounds = bounds(id);
        node.setBoundsInParent(bounds);
        int[] location = new int[2];
        view.getLocationOnScreen(location);
        bounds.offset(location[0], location[1]);
        node.setBoundsInScreen(bounds);
        return node;
    }

    public boolean performAction(int id, int action, Bundle args) {
        if (id == AccessibilityNodeProvider.HOST_VIEW_ID) return view.performAccessibilityAction(action, args);
        if (action == AccessibilityNodeInfo.ACTION_ACCESSIBILITY_FOCUS) {
            focused = id;
            send(id, AccessibilityEvent.TYPE_VIEW_ACCESSIBILITY_FOCUSED);
            return true;
        }
        if (action == AccessibilityNodeInfo.ACTION_CLEAR_ACCESSIBILITY_FOCUS) {
            if (focused == id) focused = -1;
            send(id, AccessibilityEvent.TYPE_VIEW_ACCESSIBILITY_FOCUS_CLEARED);
            return true;
        }
        if (action == AccessibilityNodeInfo.ACTION_CLICK) {
            view.activate(id);
            send(id, AccessibilityEvent.TYPE_VIEW_CLICKED);
            return true;
        }
        return false;
    }

    public AccessibilityNodeInfo findFocus(int focus) {
        if (focus != AccessibilityNodeInfo.FOCUS_ACCESSIBILITY || focused < 0) return null;
        return createAccessibilityNodeInfo(focused);
    }

    void hover(MotionEvent e) {
        int t = e.getActionMasked() == MotionEvent.ACTION_HOVER_EXIT ? -1 : targetAt(e.getX(), e.getY());
        if (t != hovered) {
            if (hovered >= 0) send(hovered, AccessibilityEvent.TYPE_VIEW_HOVER_EXIT);
            if (t >= 0) send(t, AccessibilityEvent.TYPE_VIEW_HOVER_ENTER);
            hovered = t;
        }
    }

    int targetAt(float x, float y) {
        if (MainActivity.pendingLevel >= 0) return -1;
        if (view.overlay()) {
            if (stats.open) return stats.target(x, y);
            int t = menu.target(x, y);
            return t >= 400 && t != 499 ? t : -1;
        }
        return controls.target(x, y);
    }

    void send(int id, int type) {
        if (view.getParent() == null) return;
        AccessibilityEvent event = AccessibilityEvent.obtain(type);
        event.setSource(view, id);
        event.setPackageName(view.getContext().getPackageName());
        event.setClassName(nodeClass(id));
        event.getText().add(view.axLabel(id));
        view.getParent().requestSendAccessibilityEvent(view, event);
    }

    int[] ids() {
        if (MainActivity.pendingLevel >= 0) return new int[] {420};
        if (view.overlay()) {
            if (stats.open) return new int[] {430, 431};
            menu.arrange(view.getWidth(), view.getHeight());
            int n = 1;
            for (int[] row : menu.spec) n += row.length;
            int[] ids = new int[n];
            int k = 0;
            ids[k++] = 410;
            for (int[] row : menu.spec) for (int id : row) ids[k++] = id;
            return ids;
        }
        if (view.why.live()) {
            int[] ids = new int[5 + game.size];
            int n = 0;
            ids[n++] = 301;
            ids[n++] = Why.BODY;
            for (int i = 0; i < game.size; i++) ids[n++] = i;
            ids[n++] = Why.PREV;
            ids[n++] = Why.NEXT;
            ids[n++] = Why.CLOSE;
            return ids;
        }
        boolean hint = game.active && game.hintActive();
        boolean row = controls.rowAction() != Controls.ROW_NONE;
        int[] ids = new int[(hint || row ? 3 : 2) + game.size + game.n + Layout.TOOLS];
        int n = 0;
        ids[n++] = 301;
        ids[n++] = 300;
        if (hint) ids[n++] = 302;
        else if (row) ids[n++] = Controls.ROW_TARGET;
        for (int i = 0; i < game.size; i++) ids[n++] = i;
        for (int d = 1; d <= game.n; d++) ids[n++] = 99 + d;
        for (int i = 0; i < Layout.TOOLS; i++) ids[n++] = 200 + i;
        return ids;
    }

    String nodeClass(int id) {
        return canClick(id) ? "android.widget.Button" : "android.widget.TextView";
    }

    boolean canClick(int id) {
        if (id == Why.BODY) return false;
        if (id >= Why.PREV && id <= Why.CLOSE) return true;
        if (id == 302) return controls.explainable();
        if (id == Controls.ROW_TARGET) return controls.rowAction() != Controls.ROW_NONE;
        return id != 301 && id != 410 && id != 420 && id != 430 && id != 441 && !view.menuText(id);
    }

    String label(int id) {
        if (id == 420) return text[S_PREPARING];
        if (id == 430) return stats.summary();
        if (id == 431) return text[S_CANCEL];
        if (id == 410) return String.join(". ", menu.titleTexts());
        if (id >= 470 && id < 475) return text[S_RESUME] + ", " + words.levelName(id - 470);
        if (menu.daily(id)) return menu.dailySpoken(id);
        if (id >= 400) return view.menuLabel(id);
        if (id == 301) return game.active ? (MainActivity.showTimer ? levelLabel() + ", " + clock(game.time(SystemClock.elapsedRealtime())) : levelLabel()) + (game.limited ? ", " + words.mistakesLine() : "") : "";
        if (id == 300) return text[S_NEW];
        if (id == Controls.ROW_TARGET) {
            String label = controls.rowLabel();
            return label == null ? "" : label;
        }
        if (id == Why.BODY) return view.why.spoken();
        if (id == Why.PREV) return "\u2039 " + view.why.page + "/" + view.why.pages.size();
        if (id == Why.NEXT) return (view.why.page + 2) + "/" + view.why.pages.size() + " \u203a";
        if (id == Why.CLOSE) return text[S_CANCEL];
        if (id == 302) {
            String message = words.hintMessage();
            if (game.hintKind != Game.HINT_PLACE) return message;
            return controls.explainable() ? message + ". " + text[S_AGAIN] + ". " + text[S_EXPLAIN] : message + ". " + text[S_AGAIN];
        }
        if (id >= 200) return controls.toolLabel(id - 200);
        if (id >= 100) {
            if (view.colorMode) return id - 99 <= 6 ? text[S_COLOR] + " " + (id - 99) : id - 99 == 7 ? text[S_ERASE] : "";
            int left = game.active ? Math.max(0, game.remaining(id - 99)) : game.n;
            return DIGITS[id - 99] + ", " + text[S_LEFT].replace("#", Integer.toString(left));
        }
        String label = text[S_ROWLABEL] + " " + (id / game.n + 1) + ", " + text[S_COLLABEL] + " " + (id % game.n + 1);
        if (!game.active) return label;
        int v = game.value[id];
        String paint = game.color[id] != 0 ? ", " + text[S_COLOR] + " " + game.color[id] : "";
        Variant variant = MainActivity.variant;
        if (variant != null && variant.shape.cageHead(id)) paint += ", " + text[S_CAGE].replace("#", Integer.toString(variant.shape.cageSum[variant.shape.cageOf[id]]));
        if (v != 0) return label + ", " + DIGITS[v] + (game.conflict(id) || game.wrong(id) ? ", " + text[S_WRONG] : "") + paint;
        StringBuilder notes = new StringBuilder(label);
        if (game.notes[id] != 0) {
            notes.append(", ").append(text[S_NOTE]);
            for (int d = 1; d <= game.n; d++) if ((game.notes[id] & Sudoku.bit(d)) != 0) notes.append(' ').append(d);
        }
        if (game.corner[id] != 0) {
            notes.append(", ").append(text[S_CORNER]);
            for (int d = 1; d <= game.n; d++) if ((game.corner[id] & Sudoku.bit(d)) != 0) notes.append(' ').append(d);
        }
        return notes.append(paint).toString();
    }

    private String levelLabel() {
        return MainActivity.variant == null ? words.levelText() : words.gameName() + ", " + words.levelText();
    }

    boolean canUse(int id) {
        if (id == Why.PREV) return view.why.page > 0;
        if (id == Why.NEXT) return view.why.page < view.why.pages.size() - 1;
        boolean playable = game.active && !game.over();
        if (id < 100) return playable;
        if (id < 109) return playable && id - 99 <= game.n && (view.colorMode ? id - 99 <= 7 : game.remaining(id - 99) > 0);
        if (id < 200 + Layout.TOOLS) return playable && (id != 200 || !game.history.isEmpty());
        if (id >= 400) return menu.enabled(id);
        return true;
    }

    boolean chosen(int id) {
        if (id < 100) return id == game.selected;
        if (id < 109) return view.colorMode ? id - 99 <= 7 && game.brush == (id - 99 <= 6 ? id - 99 : 0) : id - 99 == game.sticky;
        if (id == 202) return game.noteMode;
        if (id == 205) return view.colorMode;
        if (id == 204) return game.active && game.hintActive() && game.hintKind == Game.HINT_PLACE;
        if (id >= 460 && id < 460 + Colors.THEMES) return id - 460 == MainActivity.activeTheme();
        return false;
    }

    Rect bounds(int id) {
        if (id == 420) return new Rect(0, 0, view.getWidth(), view.getHeight());
        if (id == 430 || id == 431) return stats.bounds(id);
        if (id == 410) return new Rect((int) menu.panelX, (int) menu.top, (int) (menu.panelX + menu.panelW), (int) (menu.top + menu.titleH));
        if (id >= 400) {
            for (int row = 0; row < menu.rowCount; row++) {
                for (int item = 0; item < menu.spec[row].length; item++) {
                    if (menu.spec[row][item] != id) continue;
                    RectF r = menu.itemRect(row, item);
                    return new Rect((int) r.left, (int) r.top, (int) r.right, (int) r.bottom);
                }
            }
            return new Rect();
        }
        if (id == 301) return new Rect((int) layout.topX, (int) layout.topY, (int) (layout.topX + layout.topW - layout.topH * 0.9f), (int) (layout.topY + layout.topH));
        if (id == 300) return new Rect((int) (layout.topX + layout.topW - layout.topH * 0.9f), (int) layout.topY, (int) (layout.topX + layout.topW), (int) (layout.topY + layout.topH));
        if (id >= Why.PREV && id <= Why.BODY) {
            RectF r = view.why.bounds(id);
            return new Rect((int) r.left, (int) r.top, (int) r.right, (int) r.bottom);
        }
        if (id == 302 || id == Controls.ROW_TARGET) return new Rect((int) layout.msgX, (int) layout.msgY, (int) (layout.msgX + layout.msgW), (int) (layout.msgY + layout.msgH));
        if (id >= 200) return new Rect((int) layout.toolX[id - 200], (int) layout.toolY, (int) (layout.toolX[id - 200] + layout.toolW), (int) (layout.toolY + layout.toolH));
        if (id >= 100) return new Rect((int) layout.keyX[id - 100], (int) layout.keyY[id - 100], (int) (layout.keyX[id - 100] + layout.keyW), (int) (layout.keyY[id - 100] + layout.keyH));
        float x = layout.boardX + (id % game.n) * layout.cell;
        float y = layout.boardY + (id / game.n) * layout.cell;
        return new Rect((int) x, (int) y, (int) (x + layout.cell), (int) (y + layout.cell));
    }
}
