package com.baresudoku;

import android.app.UiModeManager;
import android.content.Context;
import android.content.res.Configuration;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.Rect;
import android.graphics.RectF;
import android.graphics.Typeface;
import android.os.Build;
import android.os.SystemClock;
import android.view.MotionEvent;
import android.view.View;
import android.view.WindowInsets;
import android.view.accessibility.AccessibilityEvent;
import android.view.accessibility.AccessibilityManager;
import android.view.accessibility.AccessibilityNodeProvider;
import java.util.Locale;

import static com.baresudoku.Words.*;

class BoardView extends View {
    final MainActivity host;
    final Game game;
    final Words words;
    final String[] text;
    final Pen pen = new Pen();
    final boolean systemDark;
    final Colors colors = new Colors();
    final Layout layout = new Layout();
    final Stats stats = new Stats(this);
    final Grid grid;
    final Controls controls;
    boolean colorMode;
    final Timer timer;
    final Menu menu;
    int downTarget = -1;
    boolean wasGenerating;
    BoardNodes nodes;
    int hovered = -1;
    String axLastMessage;

    BoardView(MainActivity activity) {
        super(activity);
        host = activity;
        game = MainActivity.game;
        game.brush = Game.NONE;
        timer = new Timer(this);
        systemDark = (getResources().getConfiguration().uiMode & Configuration.UI_MODE_NIGHT_MASK) == Configuration.UI_MODE_NIGHT_YES;
        words = new Words(game);
        text = words.text;
        menu = new Menu(this);
        grid = new Grid(this);
        controls = new Controls(this);
        applyColors();
        menu.open = !game.active && MainActivity.pendingLevel < 0;
        wasGenerating = MainActivity.pendingLevel >= 0;
    }

    void applyColors() {
        colors.apply(MainActivity.theme, systemDark, Build.VERSION.SDK_INT >= 34 && ((UiModeManager) host.getSystemService(Context.UI_MODE_SERVICE)).getContrast() > 0f);
        host.applyBars(colors.bg, colors.dark);
    }

    protected void onSizeChanged(int w, int h, int oldW, int oldH) {
        arrange(w, h);
    }

    private void arrange(int w, int h) {
        layout.arrange(w, h, getResources().getDisplayMetrics().density);
    }

    protected void onDraw(Canvas c) {
        c.drawColor(colors.bg);
        boolean generating = MainActivity.pendingLevel >= 0;
        if (wasGenerating && !generating) {
            wasGenerating = false;
            timer.awake.input(SystemClock.elapsedRealtime());
            timer.resume();
            sendAccessibilityEvent(AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED);
        }
        controls.drawTop(c, generating);
        if (generating) {
            pen.drawText(c, text[S_PREPARING], layout.boardX + layout.boardSize / 2, layout.boardY + layout.boardSize / 2, layout.cell * 0.55f, colors.muted, Typeface.DEFAULT);
        } else if (game.active) {
            grid.draw(c);
        }
        controls.drawMessage(c);
        controls.drawTools(c);
        controls.drawKeys(c);
        if (overlay()) {
            if (stats.open) stats.draw(c);
            else menu.draw(c);
        }
    }

    public boolean onTouchEvent(MotionEvent e) {
        int action = e.getActionMasked();
        float x = e.getX();
        float y = e.getY();
        if (action == MotionEvent.ACTION_DOWN) timer.input();
        if (overlay()) {
            if (action == MotionEvent.ACTION_DOWN) {
                downTarget = stats.open ? stats.target(x, y) : menu.target(x, y);
            } else if (action == MotionEvent.ACTION_UP) {
                int t = stats.open ? stats.target(x, y) : menu.target(x, y);
                if (t == downTarget) {
                    if (stats.open) stats.close();
                    else menuAction(downTarget);
                }
                downTarget = -1;
            }
            return true;
        }
        if (MainActivity.pendingLevel >= 0) return true;
        int t = controls.target(x, y);
        if (action == MotionEvent.ACTION_DOWN) {
            downTarget = t;
            if (t >= 0 && t < 81) finish(game.tap(t));
        } else if (action == MotionEvent.ACTION_MOVE) {
            if (t >= 0 && t < 81 && t != downTarget) {
                downTarget = -1;
                if (game.active && game.selected != t) {
                    game.select(t);
                    invalidate();
                }
            }
        } else {
            if (action == MotionEvent.ACTION_UP && t >= 100 && t == downTarget) act(t);
            downTarget = -1;
        }
        return true;
    }

    private void act(int t) {
        boolean changed = false;
        if (t >= 100 && t < 109 && colorMode) changed = t - 99 <= 7 && game.paint(t - 99 <= 6 ? t - 99 : 0);
        else if (t >= 100 && t < 109) changed = game.key(t - 99);
        else if (t == 200) changed = game.undo();
        else if (t == Controls.ROW_TARGET) {
            int row = controls.rowAction();
            changed = row == Controls.ROW_FINISH ? game.finish() : row == Controls.ROW_REDO && game.redo();
        }
        else if (t == 201) changed = colorMode ? game.paint(0) : game.erase();
        else if (t == 202) {
            game.cycleNotes();
            changed = true;
        } else if (t == 205) {
            colorMode = !colorMode;
            game.sticky = 0;
            game.brush = Game.NONE;
            changed = true;
        }
        else if (t == 203) changed = game.fillNotes();
        else if (t == 204) changed = game.hint(MainActivity.engine);
        else if (t == 300) {
            menu.show();
            return;
        } else if (t == 302) {
            host.open(SITE + words.langPath + "solver/?p=" + digits(game.value) + "&hint=" + game.hintCell + "&tech=" + game.hintTech + "&d=" + game.hintDigit);
            return;
        }
        finish(changed);
    }


    void finish(boolean changed) {
        if (game.solved) {
            long now = SystemClock.elapsedRealtime();
            game.pause(now);
            timer.stop();
            if (!MainActivity.recorded) {
                MainActivity.recorded = true;
                int seconds = (int) (game.time(now) / 1000);
                Stats.recordSolved(game.level, seconds, Daily.date);
                if (MainActivity.ranked && Daily.date.isEmpty() && !game.assisted) Flavor.postScore(host, game.level, seconds);
                Daily.menu = false;
                Review.offerIfDue();
            }
        } else if (game.active && game.lost()) {
            game.pause(SystemClock.elapsedRealtime());
            timer.stop();
            if (changed && !menu.open) menu.show();
        }
        if (changed) Saves.save();
        invalidate();
        String message = game.active && game.hintActive() ? words.hintMessage() : null;
        if (message != null && !message.equals(axLastMessage)) announceForAccessibility(message);
        axLastMessage = message;
        sendAccessibilityEvent(AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED);
    }

    int[][] buildMenuSpec() {
        return menu.buildSpec();
    }

    String menuLabel(int id) {
        return menu.label(id);
    }

    int menuGlyph(int id) {
        return menu.glyph(id);
    }

    void menuAction(int t) {
        menu.action(t);
    }

    boolean overlay() {
        return menu.open || (game.active && game.solved);
    }

    float rowScale(int id) {
        return 1;
    }

    boolean menuText(int id) {
        return false;
    }

    int menuTextColor(int id) {
        return colors.muted;
    }

    boolean menuStrong(int id) {
        return false;
    }

    public AccessibilityNodeProvider getAccessibilityNodeProvider() {
        if (nodes == null) nodes = new BoardNodes(this);
        return nodes;
    }

    public boolean dispatchHoverEvent(MotionEvent e) {
        AccessibilityManager manager = (AccessibilityManager) getContext().getSystemService(Context.ACCESSIBILITY_SERVICE);
        if (!manager.isTouchExplorationEnabled()) return super.dispatchHoverEvent(e);
        int t = e.getActionMasked() == MotionEvent.ACTION_HOVER_EXIT ? -1 : axTargetAt(e.getX(), e.getY());
        if (t != hovered) {
            if (hovered >= 0) axEvent(hovered, AccessibilityEvent.TYPE_VIEW_HOVER_EXIT);
            if (t >= 0) axEvent(t, AccessibilityEvent.TYPE_VIEW_HOVER_ENTER);
            hovered = t;
        }
        return true;
    }

    int axTargetAt(float x, float y) {
        if (MainActivity.pendingLevel >= 0) return -1;
        if (overlay()) {
            if (stats.open) return stats.target(x, y);
            int t = menu.target(x, y);
            return t >= 400 && t < 499 ? t : -1;
        }
        return controls.target(x, y);
    }

    void axEvent(int id, int type) {
        if (getParent() == null) return;
        AccessibilityEvent event = AccessibilityEvent.obtain(type);
        event.setSource(this, id);
        event.setPackageName(getContext().getPackageName());
        event.setClassName(axClass(id));
        event.getText().add(axLabel(id));
        getParent().requestSendAccessibilityEvent(this, event);
    }

    int[] axTargets() {
        if (MainActivity.pendingLevel >= 0) return new int[] {420};
        if (overlay()) {
            if (stats.open) return new int[] {430, 431};
            menu.arrange(getWidth(), getHeight());
            int n = 1;
            for (int[] row : menu.spec) n += row.length;
            int[] ids = new int[n];
            int k = 0;
            ids[k++] = 410;
            for (int[] row : menu.spec) for (int id : row) ids[k++] = id;
            return ids;
        }
        boolean hint = game.active && game.hintActive();
        boolean row = controls.rowAction() != Controls.ROW_NONE;
        int[] ids = new int[(hint || row ? 93 : 92) + Layout.TOOLS];
        int n = 0;
        ids[n++] = 301;
        ids[n++] = 300;
        if (hint) ids[n++] = 302;
        else if (row) ids[n++] = Controls.ROW_TARGET;
        for (int i = 0; i < 81; i++) ids[n++] = i;
        for (int d = 1; d <= 9; d++) ids[n++] = 99 + d;
        for (int i = 0; i < Layout.TOOLS; i++) ids[n++] = 200 + i;
        return ids;
    }

    String axClass(int id) {
        return axClickable(id) ? "android.widget.Button" : "android.widget.TextView";
    }

    boolean axClickable(int id) {
        if (id == 302) return controls.explainable();
        if (id == Controls.ROW_TARGET) return controls.rowAction() != Controls.ROW_NONE;
        return id != 301 && id != 410 && id != 420 && id != 430 && id != 441 && !menuText(id);
    }

    String axLabel(int id) {
        if (id == 420) return text[S_PREPARING];
        if (id == 430) return stats.summary();
        if (id == 431) return text[S_CANCEL];
        if (id == 410) return String.join(". ", menu.titleTexts());
        if (id >= 470 && id < 475) return text[S_RESUME] + ", " + words.levelName(id - 470);
        if (id >= 400) return menuLabel(id);
        if (id == 301) return game.active ? (MainActivity.showTimer ? words.levelText() + ", " + clock(game.time(SystemClock.elapsedRealtime())) : words.levelText()) + (game.limited ? ", " + words.mistakesLine() : "") : "";
        if (id == 300) return text[S_NEW];
        if (id == Controls.ROW_TARGET) {
            String label = controls.rowLabel();
            return label == null ? "" : label;
        }
        if (id == 302) {
            String message = words.hintMessage();
            return game.hintKind == Game.HINT_PLACE ? message + ". " + text[S_AGAIN] + ". " + text[S_EXPLAIN] : message;
        }
        if (id >= 200) return controls.toolLabel(id - 200);
        if (id >= 100) {
            if (colorMode) return id - 99 <= 6 ? text[S_COLOR] + " " + (id - 99) : text[S_ERASE];
            int left = game.active ? Math.max(0, game.remaining(id - 99)) : 9;
            return DIGITS[id - 99] + ", " + text[S_LEFT].replace("#", Integer.toString(left));
        }
        String label = text[S_ROWLABEL] + " " + (Sudoku.ROW[id] + 1) + ", " + text[S_COLLABEL] + " " + (Sudoku.COL[id] + 1);
        if (!game.active) return label;
        int v = game.value[id];
        String paint = game.color[id] != 0 ? ", " + text[S_COLOR] + " " + game.color[id] : "";
        if (v != 0) return label + ", " + DIGITS[v] + (game.conflict(id) || game.wrong(id) ? ", " + text[S_WRONG] : "") + paint;
        StringBuilder notes = new StringBuilder(label);
        if (game.notes[id] != 0) {
            notes.append(", ").append(text[S_NOTE]);
            for (int d = 1; d <= 9; d++) if ((game.notes[id] & Sudoku.bit(d)) != 0) notes.append(' ').append(d);
        }
        if (game.corner[id] != 0) {
            notes.append(", ").append(text[S_CORNER]);
            for (int d = 1; d <= 9; d++) if ((game.corner[id] & Sudoku.bit(d)) != 0) notes.append(' ').append(d);
        }
        return notes.append(paint).toString();
    }

    boolean axEnabled(int id) {
        boolean playable = game.active && !game.over();
        if (id < 81) return playable;
        if (id < 109) return playable && (colorMode ? id - 99 <= 7 : game.remaining(id - 99) > 0);
        if (id < 200 + Layout.TOOLS) return playable && (id != 200 || !game.history.isEmpty());
        return true;
    }

    boolean axSelected(int id) {
        if (id < 81) return id == game.selected;
        if (id < 109) return colorMode ? id - 99 <= 7 && game.brush == (id - 99 <= 6 ? id - 99 : 0) : id - 99 == game.sticky;
        if (id == 202) return game.noteMode;
        if (id == 205) return colorMode;
        if (id == 204) return game.active && game.hintActive() && game.hintKind == Game.HINT_PLACE;
        if (id >= 460 && id < 460 + Colors.THEMES) return id - 460 == MainActivity.theme;
        return false;
    }

    Rect axRect(int id) {
        if (id == 420) return new Rect(0, 0, getWidth(), getHeight());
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
        if (id == 302 || id == Controls.ROW_TARGET) return new Rect((int) layout.msgX, (int) layout.msgY, (int) (layout.msgX + layout.msgW), (int) (layout.msgY + layout.msgH));
        if (id >= 200) return new Rect((int) layout.toolX[id - 200], (int) layout.toolY, (int) (layout.toolX[id - 200] + layout.toolW), (int) (layout.toolY + layout.toolH));
        if (id >= 100) return new Rect((int) layout.keyX[id - 100], (int) layout.keyY[id - 100], (int) (layout.keyX[id - 100] + layout.keyW), (int) (layout.keyY[id - 100] + layout.keyH));
        float x = layout.boardX + Sudoku.COL[id] * layout.cell;
        float y = layout.boardY + Sudoku.ROW[id] * layout.cell;
        return new Rect((int) x, (int) y, (int) (x + layout.cell), (int) (y + layout.cell));
    }

    void activate(int t) {
        if (MainActivity.pendingLevel >= 0 || t < 0) return;
        timer.input();
        if (overlay()) {
            if (stats.open) {
                if (t == 431) stats.close();
            } else if (t >= 400 && t != 410 && t != 420) menuAction(t);
            return;
        }
        if (t < 81) finish(game.tap(t));
        else if (t >= 100 && t <= 300) act(t);
        else if (t == 302 && controls.explainable()) act(t);
        else if (t == Controls.ROW_TARGET && controls.rowAction() != Controls.ROW_NONE) act(t);
    }

    boolean back() {
        if (stats.open) {
            stats.close();
            return true;
        }
        if (overlay() && menu.page != Menu.PAGE_MAIN) {
            menu.showPage(Menu.PAGE_MAIN);
            return true;
        }
        if (menu.open && menu.cancellable()) {
            menu.hide();
            return true;
        }
        return false;
    }

    protected void onAttachedToWindow() {
        super.onAttachedToWindow();
        requestApplyInsets();
    }

    public WindowInsets onApplyWindowInsets(WindowInsets insets) {
        layout.insets(insets);
        arrange(getWidth(), getHeight());
        invalidate();
        return insets;
    }

}
