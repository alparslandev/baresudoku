package com.baresudoku;

import android.app.UiModeManager;
import android.content.Context;
import android.content.res.Configuration;
import android.graphics.Canvas;
import android.graphics.Typeface;
import android.os.Build;
import android.os.SystemClock;
import android.view.MotionEvent;
import android.view.View;
import android.view.WindowInsets;
import android.view.accessibility.AccessibilityEvent;
import android.view.accessibility.AccessibilityManager;
import android.view.accessibility.AccessibilityNodeProvider;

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
        colors.apply(MainActivity.activeTheme(), systemDark, Build.VERSION.SDK_INT >= 34 && ((UiModeManager) host.getSystemService(Context.UI_MODE_SERVICE)).getContrast() > 0f);
        host.applyBars(colors.bg, colors.dark);
    }

    protected void onSizeChanged(int w, int h, int oldW, int oldH) {
        arrange(w, h);
    }

    private void arrange(int w, int h) {
        layout.arrange(w, h, getResources().getDisplayMetrics().density, game.n);
    }

    void syncLayout() {
        if (layout.n != game.n) arrange(getWidth(), getHeight());
    }

    protected void onDraw(Canvas c) {
        c.drawColor(colors.bg);
        syncLayout();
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
        syncLayout();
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
        else if (t == 204) changed = MainActivity.variant != null ? game.hint(MainActivity.variant) : game.hint(MainActivity.engine);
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
                if (MainActivity.variant == null) {
                    Stats.recordSolved(game.level, seconds, Daily.date, Daily.archive);
                    if (MainActivity.ranked && Daily.date.isEmpty() && !game.assisted) Flavor.postScore(host, game.level, seconds);
                }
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

    BoardNodes nodes() {
        if (nodes == null) nodes = new BoardNodes(this);
        return nodes;
    }

    public AccessibilityNodeProvider getAccessibilityNodeProvider() {
        return nodes();
    }

    public boolean dispatchHoverEvent(MotionEvent e) {
        AccessibilityManager manager = (AccessibilityManager) getContext().getSystemService(Context.ACCESSIBILITY_SERVICE);
        if (!manager.isTouchExplorationEnabled()) return super.dispatchHoverEvent(e);
        nodes().hover(e);
        return true;
    }

    String axLabel(int id) {
        return nodes().label(id);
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
        if (overlay() && menu.variantsOpen) {
            menu.closeVariants();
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
