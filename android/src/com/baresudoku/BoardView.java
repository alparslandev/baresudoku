package com.baresudoku;

import android.app.UiModeManager;
import android.content.Context;
import android.content.res.Configuration;
import android.graphics.Canvas;
import android.graphics.Typeface;
import android.os.Build;
import android.os.SystemClock;
import android.view.KeyEvent;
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
    final Why why;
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
        why = new Why(this);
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
        if (why.live()) {
            why.draw(c);
        } else {
            controls.drawMessage(c);
            controls.drawTools(c);
            controls.drawKeys(c);
        }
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
        if (action == MotionEvent.ACTION_DOWN) {
            timer.input();
            if (menu.cursorShown) {
                menu.cursorShown = false;
                invalidate();
            }
        }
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

    static final int REDO_KEY = 304;

    boolean key(int code, KeyEvent e) {
        int digit = 0;
        int dir = -1;
        int tool = 0;
        boolean select = false;
        boolean escape = false;
        boolean command = e.isCtrlPressed() || e.isMetaPressed();
        if (code >= KeyEvent.KEYCODE_1 && code <= KeyEvent.KEYCODE_9) digit = code - KeyEvent.KEYCODE_1 + 1;
        else if (code >= KeyEvent.KEYCODE_NUMPAD_1 && code <= KeyEvent.KEYCODE_NUMPAD_9) digit = code - KeyEvent.KEYCODE_NUMPAD_1 + 1;
        else if (code == KeyEvent.KEYCODE_DPAD_UP) dir = 0;
        else if (code == KeyEvent.KEYCODE_DPAD_DOWN) dir = 1;
        else if (code == KeyEvent.KEYCODE_DPAD_LEFT) dir = 2;
        else if (code == KeyEvent.KEYCODE_DPAD_RIGHT) dir = 3;
        else if (code == KeyEvent.KEYCODE_DEL || code == KeyEvent.KEYCODE_FORWARD_DEL) tool = 201;
        else if (code == KeyEvent.KEYCODE_U) tool = e.isShiftPressed() ? REDO_KEY : 200;
        else if (code == KeyEvent.KEYCODE_Z && command) tool = e.isShiftPressed() ? REDO_KEY : 200;
        else if (code == KeyEvent.KEYCODE_Y && command) tool = REDO_KEY;
        else if (code == KeyEvent.KEYCODE_N) tool = 202;
        else if (code == KeyEvent.KEYCODE_F) tool = 203;
        else if (code == KeyEvent.KEYCODE_H) tool = 204;
        else if (code == KeyEvent.KEYCODE_C) tool = 205;
        else if (code == KeyEvent.KEYCODE_ESCAPE) escape = true;
        else if (code == KeyEvent.KEYCODE_ENTER || code == KeyEvent.KEYCODE_NUMPAD_ENTER || code == KeyEvent.KEYCODE_SPACE || code == KeyEvent.KEYCODE_DPAD_CENTER) select = true;
        else return false;
        if (MainActivity.pendingLevel >= 0) return true;
        timer.input();
        if (!overlay() && why.live()) {
            if (dir == 2 || dir == 3) {
                act(dir == 2 ? Why.PREV : Why.NEXT);
                return true;
            }
            if (escape || select || dir >= 0) {
                if (escape || select) act(Why.CLOSE);
                return true;
            }
            why.hide();
        }
        if (overlay()) {
            if (stats.open) {
                if (select || escape) stats.close();
                return true;
            }
            if (dir >= 0) {
                menu.moveCursor(dir);
            } else if (select) {
                int t = menu.cursorTarget();
                if (t >= 0) menuAction(t);
            } else if (escape) {
                back();
            }
            return true;
        }
        if (digit > 0) {
            if (digit <= game.n) act(99 + digit);
            return true;
        }
        if (tool != 0) {
            act(tool);
            return true;
        }
        if (escape) {
            if (colorMode) act(205);
            else if (game.sticky != 0) act(99 + game.sticky);
            else menu.show();
            return true;
        }
        if (dir >= 0) {
            moveSelection(dir);
            return true;
        }
        return false;
    }

    private void moveSelection(int dir) {
        if (!game.active || game.over()) return;
        int n = game.n;
        int i = game.selected < 0 ? 0 : game.selected;
        int r = i / n;
        int c = i % n;
        if (dir == 0) r = (r + n - 1) % n;
        else if (dir == 1) r = (r + 1) % n;
        else if (dir == 2) c = (c + n - 1) % n;
        else c = (c + 1) % n;
        game.select(r * n + c);
        invalidate();
    }

    private void act(int t) {
        boolean changed = false;
        if (t >= 100 && t < 109 && colorMode) changed = t - 99 <= 7 && game.paint(t - 99 <= 6 ? t - 99 : 0);
        else if (t >= 100 && t < 109) changed = game.key(t - 99);
        else if (t == 200) changed = game.undo();
        else if (t == REDO_KEY) changed = game.redo();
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
        } else if (t == Why.PREV || t == Why.NEXT) {
            why.turn(t == Why.PREV ? -1 : 1);
            finish(false);
            return;
        } else if (t == Why.CLOSE) {
            why.hide();
            finish(false);
            return;
        } else if (t == Why.BODY) {
            return;
        } else if (t == 302) {
            if (why.show()) {
                finish(false);
                return;
            }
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
                    Stats.recordSolved(game.level, seconds, Daily.date, Daily.archive, !game.assisted && game.slips == 0);
                    if (MainActivity.ranked && Daily.date.isEmpty() && !game.assisted && game.slips <= Game.MISTAKE_LIMIT) Flavor.postScore(host, game.level, seconds);
                }
                Daily.menu = false;
                Review.askIfDue(host, this);
            }
        } else if (game.active && game.lost()) {
            game.pause(SystemClock.elapsedRealtime());
            timer.stop();
            if (changed && !menu.open) menu.show();
        }
        if (changed) Saves.save();
        invalidate();
        String message = why.live() ? why.spoken() : game.active && game.hintActive() ? words.hintMessage() : null;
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
        if (Menu.game(id)) return Menu.GAME_SCALE;
        if (id == Menu.SETTINGS) return 0;
        return id == Menu.MORE ? Menu.MORE_SCALE : 1;
    }

    boolean menuText(int id) {
        return id == Menu.MONTH || id == Menu.MORE;
    }

    int menuTextColor(int id) {
        return id == Menu.MONTH || id == Menu.MORE ? colors.keyText : colors.muted;
    }

    boolean menuStrong(int id) {
        return id >= Menu.DAY && Daily.dayAt(id - Menu.DAY).equals(Daily.day);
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
        else if (t >= Why.PREV && t <= Why.CLOSE && why.live()) act(t);
        else if (t == Controls.ROW_TARGET && controls.rowAction() != Controls.ROW_NONE) act(t);
    }

    boolean back() {
        if (!overlay() && why.live()) {
            why.hide();
            finish(false);
            return true;
        }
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
