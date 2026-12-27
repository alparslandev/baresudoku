#include "app.h"

bool colorMode;
int downTarget = -1;
bool keyboardFocus;

static int targetAt(float x, float y) {
    syncLayout();
    int n = game.n;
    int why = whyTargetAt(x, y);
    if (why >= 0) return why;
    if (x >= boardX && x < boardX + boardSize && y >= boardY && y < boardY + boardSize) {
        int row = (int)((y - boardY) / cell), col = (int)((x - boardX) / cell);
        return (row < n - 1 ? row : n - 1) * n + (col < n - 1 ? col : n - 1);
    }
    for (int i = 0; i < n; i++) {
        float keyLeft = keyX[i] - (i == 0 ? keySlopSide : 0);
        float keyRight = keyX[i] + keyW + (i == n - 1 ? keySlopSide : 0);
        if (x >= keyLeft && x < keyRight && y >= keyY[i] - keySlopTop && y < keyY[i] + keyH + keySlopBottom) return 100 + i;
    }
    for (int i = 0; i < TOOLS; i++) {
        if (x >= toolX[i] && x < toolX[i] + toolW && y >= toolY && y < toolY + toolH) return 200 + i;
    }
    if (x >= topX && x < topX + topW && y >= topY && y < topY + topH) return 300;
    if (explainable() && x >= msgX && x < msgX + msgW && y >= msgY && y < msgY + msgH) return 302;
    if (rowAction() != ROW_NONE && x >= msgX && x < msgX + msgW && y >= msgY && y < msgY + msgH) return ROW_TARGET;
    return -1;
}

static void act(int t) {
    if (t >= 100 && t < 109 && t - 99 > game.n) return;
    bool changed = false;
    if (t >= 100 && t < 109 && colorMode) changed = t - 99 <= 7 && game_paint(&game, t - 99 <= 6 ? t - 99 : 0);
    else if (t >= 100 && t < 109) changed = game_key(&game, t - 99);
    else if (t == 200) changed = game_undo(&game);
    else if (t == REDO_KEY) changed = game_redo(&game);
    else if (t == ROW_TARGET) {
        int row = rowAction();
        changed = row == ROW_FINISH ? game_finish(&game) : row == ROW_REDO && game_redo(&game);
    }
    else if (t == 201) changed = colorMode ? game_paint(&game, 0) : game_erase(&game);
    else if (t == 202) {
        game_cycle_notes(&game);
        changed = true;
    } else if (t == 205) {
        colorMode = !colorMode;
        game.sticky = 0;
        game.brush = GAME_NONE;
        changed = true;
    }
    else if (t == 203) changed = game_fill_notes(&game);
    else if (t == 204) changed = variant ? game_hint_variant(&game, variant) : game_hint(&game, &engine);
    else if (t == 300) {
        openMenu();
        return;
    } else if (t >= WHY_PREV && t <= WHY_BODY) {
        whyAct(t);
        return;
    } else if (t == 302) {
        openExplain();
        return;
    }
    finish(changed);
}

void downAt(float x, float y) {
    input();
    if (overlay()) {
        downTarget = statsOpen ? statsTargetAt(x, y) : menuTargetAt(x, y);
        return;
    }
    if (pendingLevel >= 0) return;
    int t = targetAt(x, y);
    downTarget = t;
    if (t >= 0 && t < 100) finish(game_tap(&game, t));
}

void moveAt(float x, float y) {
    if (overlay() || pendingLevel >= 0) return;
    int t = targetAt(x, y);
    if (t >= 0 && t < 100 && t != downTarget) {
        downTarget = -1;
        if (game.active && game.selected != t) {
            game_select(&game, t);
            invalidate();
        }
    }
}

void upAt(float x, float y) {
    if (overlay()) {
        int t = statsOpen ? statsTargetAt(x, y) : menuTargetAt(x, y);
        if (t == downTarget) {
            if (statsOpen) closeStats();
            else menuAction(downTarget);
        }
        downTarget = -1;
        return;
    }
    int t = targetAt(x, y);
    if (t >= 100 && t == downTarget) act(t);
    downTarget = -1;
}

static void moveSelection(int dir) {
    if (!game.active || game_over(&game)) return;
    int n = game.n;
    int i = game.selected < 0 ? 0 : game.selected;
    int r = i / n, c = i % n;
    if (dir == 0) r = (r + n - 1) % n;
    else if (dir == 1) r = (r + 1) % n;
    else if (dir == 2) c = (c + n - 1) % n;
    else c = (c + 1) % n;
    game_select(&game, r * n + c);
    invalidate();
}

static void moveMenuCursor(int dir) {
    layoutMenu();
    int last = menuFlatCount() - 1;
    if (!keyboardFocus) {
        keyboardFocus = true;
    } else {
        menuCursor += dir == 0 || dir == 2 ? -1 : 1;
    }
    if (menuCursor < 0) menuCursor = 0;
    if (menuCursor > last) menuCursor = last;
    invalidate();
}

bool handleKey(WPARAM vk) {
    int dir = -1, digit = 0, tool = 0;
    bool select = false, escape = false;
    if (vk >= '1' && vk <= '9') digit = (int)(vk - '0');
    else if (vk >= VK_NUMPAD1 && vk <= VK_NUMPAD9) digit = (int)(vk - VK_NUMPAD0);
    else if (vk == VK_UP) dir = 0;
    else if (vk == VK_DOWN) dir = 1;
    else if (vk == VK_LEFT) dir = 2;
    else if (vk == VK_RIGHT) dir = 3;
    else if (vk == VK_TAB) dir = GetKeyState(VK_SHIFT) < 0 ? 2 : 3;
    else if (vk == VK_BACK || vk == VK_DELETE || vk == '0' || vk == VK_NUMPAD0) tool = 201;
    else if ((vk == 'Y' && GetKeyState(VK_CONTROL) < 0) || ((vk == 'U' || (vk == 'Z' && GetKeyState(VK_CONTROL) < 0)) && GetKeyState(VK_SHIFT) < 0)) tool = REDO_KEY;
    else if (vk == 'U' || (vk == 'Z' && GetKeyState(VK_CONTROL) < 0)) tool = 200;
    else if (vk == 'N') tool = 202;
    else if (vk == 'F') tool = 203;
    else if (vk == 'H') tool = 204;
    else if (vk == 'C') tool = 205;
    else if (vk == VK_ESCAPE) escape = true;
    else if (vk == VK_RETURN || vk == VK_SPACE) select = true;
    else return false;
    if (pendingLevel >= 0) return true;
    input();
    if (overlay()) {
        if (statsOpen) {
            if (select || escape) closeStats();
            else if (dir >= 0) {
                keyboardFocus = true;
                invalidate();
            }
            return true;
        }
        if (dir >= 0) {
            moveMenuCursor(dir);
            return true;
        }
        if (select) {
            layoutMenu();
            if (!keyboardFocus) {
                keyboardFocus = true;
                invalidate();
                return true;
            }
            menuAction(menuFlatTarget(menuCursor));
            return true;
        }
        if (escape && variantsOpen) {
            menuAction(453);
            return true;
        }
        if (escape && menuPage != PAGE_MAIN) {
            menuAction(MENU_BACK);
            return true;
        }
        if (escape && cancellable()) {
            closeMenu();
            return true;
        }
        return true;
    }
    if (whyLive()) {
        if (dir == 2 || dir == 3) {
            act(dir == 2 ? WHY_PREV : WHY_NEXT);
            return true;
        }
        if (select || escape) {
            act(WHY_CLOSE);
            return true;
        }
        if (dir >= 0) return true;
        hideWhy();
        invalidate();
    }
    if (digit) {
        act(99 + digit);
        return true;
    }
    if (tool) {
        act(tool);
        return true;
    }
    if (escape) {
        if (colorMode) act(205);
        else if (game.sticky) act(99 + game.sticky);
        else {
            keyboardFocus = true;
            openMenu();
        }
        return true;
    }
    if (dir >= 0) {
        moveSelection(dir);
        return true;
    }
    if (select && game.active && !game_over(&game) && game.selected >= 0) {
        finish(game_tap(&game, game.selected));
        return true;
    }
    return false;
}
