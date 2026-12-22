#include "app.h"

static const wchar_t SITE[] = L"https://baresudoku.com/";

uint32_t random32() {
    uint32_t v = 0;
    if (BCryptGenRandom(NULL, (PUCHAR)&v, sizeof v, BCRYPT_USE_SYSTEM_PREFERRED_RNG) != 0) v = (uint32_t)GetTickCount64() * 2654435761u ^ (uint32_t)GetCurrentProcessId();
    return v;
}

Game game;
Sudoku engine;
Variant *variant;

int pendingLevel = -1;
char dailyDate[11];

bool recorded;
bool reviewOffered;

bool dailyArchive;

void useVariant(Variant *next) {
    if (variant != next) free(variant);
    variant = next;
    game_set_shape(&game, next ? &next->shape : NULL);
}

HWND window;
static UINT dpi = 96;

bool wasGenerating;

bool colorMode;

int downTarget = -1;

bool keyboardFocus;
bool shared;

void invalidate() {
    if (window) InvalidateRect(window, NULL, FALSE);
}

void openUrl(const wchar_t *url) {
    ShellExecuteW(window, L"open", url, NULL, NULL, SW_SHOWNORMAL);
}

static int cellsLeft() {
    int left = 0;
    for (int i = 0; i < game.size; i++) if (!game.value[i]) left++;
    return left;
}

static int targetAt(float x, float y) {
    syncLayout();
    int n = game.n;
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

void finish(bool changed) {
    if (game.solved) {
        int64_t now = nowMs();
        game_pause(&game, now);
        stopTimer();
        if (!recorded) {
            recorded = true;
            shared = false;
            if (!variant) recordSolved(game.level, (int)(game_time(&game, now) / 1000), dailyDate, dailyArchive);
            dailyMenu = false;
            reviewOffered = reviewDue();
            storeLoad();
        }
    } else if (game.active && game_lost(&game)) {
        game_pause(&game, nowMs());
        stopTimer();
        if (changed && !menuOpen) openMenu();
    } else if (game.active && !pricesFetched && cellsLeft() <= PRICE_FETCH_CELLS_LEFT) {
        pricesFetched = true;
        storeLoad();
    }
    if (changed) saveGame();
    invalidate();
}

void openExplain() {
    wchar_t digits[82];
    digitString(game.value, digits);
    Str url = format(L"%ls%lssolver/?p=%ls&hint=%d&tech=%d&d=%d", SITE, langPath(), digits, game.hintCell, game.hintTech, game.hintDigit);
    openUrl(url.s);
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
    } else if (t == 302) {
        openExplain();
        return;
    }
    finish(changed);
}

static Str shareText() {
    Str level = levelText(), clock = clockString(game_time(&game, 0));
    Str result = format(L"%ls · %ls", level.s, clock.s);
    if (variant) return format(L"%ls · %ls\n%ls%ls", gameName(), result.s, SITE, langPath());
    if (dailyDate[0]) {
        Str date = dateText(dailyDate);
        Str query = dailyArchive ? format(L"?d=%ls", widen(dailyDate).s) : format(L"");
        return format(L"%ls %ls · %ls\n%ls%lsdaily/%ls", text[S_DAILY], date.s, result.s, SITE, langPath(), query.s);
    }
    wchar_t digits[82];
    digitString(game.given, digits);
    return format(L"%ls · %ls\n%ls%ls?p=%ls", text[S_TITLE], result.s, SITE, langPath(), digits);
}

void share() {
    Str s = shareText();
    size_t bytes = (wcslen(s.s) + 1) * sizeof(wchar_t);
    if (!OpenClipboard(window)) return;
    EmptyClipboard();
    HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (mem) {
        memcpy(GlobalLock(mem), s.s, bytes);
        GlobalUnlock(mem);
        if (SetClipboardData(CF_UNICODETEXT, mem)) shared = true;
        else GlobalFree(mem);
    }
    CloseClipboard();
    invalidate();
}

void rateTapped() {
    prefSetInt("rv", INT_MAX);
    reviewOffered = false;
    wchar_t family[256];
    if (packageFamily(family, 256)) openUrl(format(L"ms-windows-store://review/?PFN=%ls", family).s);
    else openUrl(SITE);
    invalidate();
}

static DWORD WINAPI generateThread(void *arg);

void startGame(int level) {
    if (pendingLevel >= 0) return;
    menuOpen = false;
    menuPage = PAGE_MAIN;
    statsOpen = false;
    idle = false;
    Job *job = (Job *)calloc(1, sizeof(Job));
    job->kind = menuKind;
    job->level = level;
    if (dailyMenu && job->kind < 0) memcpy(job->day, dailyDay, 11);
    job->archive = job->day[0] && strcmp(job->day, todayKey().s) != 0;
    game_pause(&game, nowMs());
    stopTimer();
    wasGenerating = true;
    pendingLevel = level;
    invalidate();
    HANDLE thread = CreateThread(NULL, 0, generateThread, job, 0, NULL);
    if (thread) CloseHandle(thread);
    else generateThread(job);
}

static DWORD WINAPI generateThread(void *arg) {
    Job *job = (Job *)arg;
    job->puzzle = (int *)calloc(81, sizeof(int));
    if (job->kind >= 0) {
        job->shaped = (Variant *)malloc(sizeof(Variant));
        variant_init(job->shaped, job->kind, random32());
        variant_generate(job->shaped, job->level, job->puzzle);
    } else {
        job->worker = (Sudoku *)malloc(sizeof(Sudoku));
        sudoku_init(job->worker, ((uint64_t)random32() << 32) ^ random32());
        if (job->day[0]) sudoku_seed(job->worker, dailySeed(job->day, job->level));
        sudoku_generate(job->worker, job->level, job->puzzle);
    }
    PostMessageW(window, WM_GENERATED, 0, (LPARAM)job);
    return 0;
}

void generated(Job *job) {
    stashHalf();
    if (!job->shaped && !job->day[0]) prefSet(halfKey(job->level), "");
    useVariant(job->shaped);
    game_start(&game, job->puzzle, job->shaped ? job->shaped->solution : job->worker->solution, job->level);
    game.rating = job->shaped ? 0 : job->worker->rating;
    memcpy(dailyDate, job->day, 11);
    dailyArchive = job->archive;
    recorded = false;
    reviewOffered = false;
    pricesFetched = false;
    if (!job->shaped) recordStart(job->level);
    saveGame();
    pendingLevel = -1;
    free(job->puzzle);
    free(job->worker);
    free(job);
    invalidate();
}

void resumeHalf(int level) {
    if (!(playingHalf() && game.level == level)) {
        char *half = _strdup(prefStr(halfKey(level)));
        if (!game_half(half, level)) {
            free(half);
            prefSet(halfKey(level), "");
            invalidate();
            return;
        }
        stashHalf();
        useVariant(NULL);
        game_load_half(&game, half, level);
        free(half);
        prefSet(halfKey(level), "");
        dailyDate[0] = 0;
        dailyArchive = false;
        recorded = false;
        reviewOffered = false;
        pricesFetched = false;
        game.rating = sudoku_rate(&engine, game.given);
        saveGame();
    }
    closeMenu();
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

static float toDip(int px) {
    return px * 96.f / dpi;
}

static int toPx(float dip) {
    return (int)lroundf(dip * dpi / 96.f);
}

static void resized() {
    RECT rc;
    GetClientRect(window, &rc);
    viewW = toDip(rc.right - rc.left);
    viewH = toDip(rc.bottom - rc.top);
    layoutWidth(viewW, viewH);
    invalidate();
}

static void savePlacement() {
    WINDOWPLACEMENT wp;
    wp.length = sizeof wp;
    if (!GetWindowPlacement(window, &wp)) return;
    RECT r = wp.rcNormalPosition;
    char buf[96];
    snprintf(buf, sizeof buf, "%ld,%ld,%ld,%ld,%d", r.left, r.top, r.right, r.bottom, wp.showCmd == SW_SHOWMAXIMIZED ? 1 : 0);
    prefSet("wp", buf);
}

static bool restorePlacement(int show) {
    long l, t, r, b;
    int maximized;
    if (sscanf(prefStr("wp"), "%ld,%ld,%ld,%ld,%d", &l, &t, &r, &b, &maximized) != 5) return false;
    RECT rect = {l, t, r, b};
    if (r - l < 200 || b - t < 200 || !MonitorFromRect(&rect, MONITOR_DEFAULTTONULL)) return false;
    WINDOWPLACEMENT wp;
    memset(&wp, 0, sizeof wp);
    wp.length = sizeof wp;
    wp.rcNormalPosition = rect;
    wp.showCmd = maximized ? SW_SHOWMAXIMIZED : show;
    return SetWindowPlacement(window, &wp) != 0;
}

const char *selftestMode;
static int selftestStep;
float shotW, shotH;
static int demoDigit;

static void snapshot(const char *name) {
    const char *dir = getenv("BARESUDOKU_SHOTS");
    if (!dir) return;
    if (!wic) {
        fprintf(stderr, "snapshot %s: no WIC\n", name);
        return;
    }
    float saveW = viewW, saveH = viewH;
    if (shotW > 0) {
        viewW = shotW;
        viewH = shotH;
        layoutWidth(viewW, viewH);
    }
    UINT pw = (UINT)lroundf(viewW), ph = (UINT)lroundf(viewH);
    Canvas shot;
    memset(&shot, 0, sizeof shot);
    Canvas *saved = canvas;
    HRESULT hr = E_FAIL;
    if (canvasOpen(&shot, pw, ph, 1)) {
        canvas = &shot;
        paintAll();
        GdipFlush(shot.graphics, FlushIntentionSync);
        canvas = saved;
        hr = S_OK;
    }
    uint8_t *pixels = (uint8_t *)malloc((size_t)pw * ph * 4);
    if (hr == S_OK && pixels) {
        for (UINT y = 0; y < ph; y++) {
            memcpy(pixels + (size_t)y * pw * 4, shot.bits + (size_t)y * (size_t)shot.stride, (size_t)pw * 4);
            for (UINT x = 0; x < pw; x++) pixels[((size_t)y * pw + x) * 4 + 3] = 255;
        }
    } else {
        hr = E_FAIL;
    }
    IWICBitmap *bitmap = NULL;
    if (hr == S_OK) hr = wic->CreateBitmapFromMemory(pw, ph, GUID_WICPixelFormat32bppBGRA, pw * 4, pw * ph * 4, pixels, &bitmap);
    if (hr != S_OK) fprintf(stderr, "snapshot %s: render failed %08lx\n", name, (unsigned long)hr);
    if (hr == S_OK) {
        Str path = format(L"%ls\\%ls.png", widen(dir).s, widen(name).s);
        IWICStream *stream = NULL;
        IWICBitmapEncoder *encoder = NULL;
        IWICBitmapFrameEncode *frame = NULL;
        if (wic->CreateStream(&stream) == S_OK && stream->InitializeFromFilename(path.s, GENERIC_WRITE) == S_OK &&
            wic->CreateEncoder(GUID_ContainerFormatPng, NULL, &encoder) == S_OK && encoder->Initialize(stream, WICBitmapEncoderNoCache) == S_OK &&
            encoder->CreateNewFrame(&frame, NULL) == S_OK && frame->Initialize(NULL) == S_OK) {
            WICPixelFormatGUID pixelFormat = GUID_WICPixelFormat32bppBGRA;
            frame->SetSize(pw, ph);
            frame->SetPixelFormat(&pixelFormat);
            frame->WriteSource(bitmap, NULL);
            frame->Commit();
            encoder->Commit();
        } else {
            fprintf(stderr, "snapshot %s: png failed\n", name);
        }
        if (frame) frame->Release();
        if (encoder) encoder->Release();
        if (stream) stream->Release();
    }
    if (bitmap) bitmap->Release();
    free(pixels);
    canvasFree(&shot);
    viewW = saveW;
    viewH = saveH;
    layoutWidth(viewW, viewH);
}

static void press(float x, float y) {
    downAt(x, y);
    upAt(x, y);
}

static void pressMenu(int target) {
    layoutMenu();
    Box r = menuRectOf(target);
    if (r.w <= 0 && !variantsOpen) {
        bool levels = (target >= 400 && target < 405) || (target >= 470 && target < 475) || target == 415 || target == 416 || target == 417 || target == 406 || target == MENU_CLASSIC;
        bool settings = target == 405 || target == 408 || target == 419 || (target >= 460 && target < 460 + THEMES);
        menuPage = levels ? PAGE_LEVELS : settings ? PAGE_SETTINGS : PAGE_MAIN;
        layoutMenu();
        r = menuRectOf(target);
    }
    press(r.x + r.w / 2, r.y + r.h / 2);
}

static void pressCell(int i) {
    press(boardX + (i % game.n + 0.5f) * cell, boardY + (i / game.n + 0.5f) * cell);
}

static void pressKey(int i) {
    press(keyX[i] + keyW / 2, keyY[i] + keyH / 2);
}

static void pressTool(int i) {
    press(toolX[i] + toolW / 2, toolY + toolH / 2);
}

static void pressMenuButton() {
    press(topX + topW - topH * 0.45f, topY + topH / 2);
}

void selftestNext(int delayMs) {
    SetTimer(window, TIMER_SELFTEST, (UINT)delayMs, NULL);
}

static int supportPhase;

static void supportTest() {
    int delay = 600;
    int phase = supportPhase;
    if (phase == 0) {
        snapshot("support-0-menu");
    } else if (phase == 1) {
        pressMenu(MENU_BUY);
        pressMenu(MENU_TIP);
        pressMenu(MENU_TIP + 2);
        snapshot("support-1-pressed");
    } else if (phase == 2) {
        pressMenu(MENU_SETTINGS);
        pressMenu(MENU_RESTORE);
        snapshot("support-2-settings");
        pressMenu(MENU_BACK);
    } else if (phase == 3) {
        handleKey(VK_DOWN);
        handleKey(VK_DOWN);
        snapshot("support-3-keyboard");
    } else if (phase == 4) {
        pressMenu(400);
    } else if (phase == 5 || phase == 7 || phase == 11) {
        if (game.active && !game.solved) {
            pressTool(4);
            pressTool(4);
            delay = 20;
            supportPhase--;
        } else {
            delay = 2200;
        }
    } else if (phase == 6) {
        snapshot("support-4-card");
        pressMenu(400);
    } else if (phase == 8) {
        snapshot("support-5-rate-no-auto-open");
        unlockSupporter();
        invalidate();
    } else if (phase == 9) {
        snapshot("support-6-supporter");
    } else if (phase == 10) {
        pressMenu(400);
    } else if (phase == 12) {
        snapshot("support-8-paid-no-auto-open");
    }
    supportPhase++;
    const wchar_t *status = supportStatus();
    fprintf(stderr, "supporttest %d: menu=%d page=%d rows=%d supporter=%d active=%d solved=%d rate=%d prices=%d asked=%d focus=%d cursor=%d target=%d status=%ls\n", phase, menuOpen, menuPage, menuRows, supporter, game.active, game.solved, reviewOffered, pricesFetched, productsAsked, keyboardFocus, menuCursor, menuFlatTarget(menuCursor), status ? status : L"-");
    if (phase < 12) selftestNext(delay);
    else PostMessageW(window, WM_CLOSE, 0, 0);
}

static int dailyPhase;
static int dailyGivens[81];

static bool sameGivens() {
    for (int i = 0; i < 81; i++) if (game.given[i] != dailyGivens[i]) return false;
    return true;
}

static void openMenuForTest() {
    if (!menuOpen) pressMenuButton();
}

static void dailyTest() {
    int delay = 600;
    int phase = dailyPhase;
    if (phase == 0) {
        fprintf(stderr, "dailytest launch: daily=%d date=%s day=%s solved=%d\n", dailyMenu, dailyDate, dailyDay, game.active && game.solved);
        openMenuForTest();
        if (!dailyMenu) pressMenu(409);
        pressMenu(402);
    } else if (phase == 1 || phase == 4) {
        if (phase == 1 && dailyGivens[0] == 0 && dailyGivens[80] == 0) for (int i = 0; i < 81; i++) dailyGivens[i] = game.given[i];
        if (game.active && !game.solved) {
            pressTool(4);
            pressTool(4);
            delay = 20;
            dailyPhase--;
        } else {
            delay = 2200;
        }
    } else if (phase == 2) {
        fprintf(stderr, "dailytest solved: daily=%d date=%s\n", dailyMenu, dailyDate);
        openMenuForTest();
        pressMenu(402);
    } else if (phase == 3) {
        fprintf(stderr, "dailytest new game: daily=%d date=%s same=%d\n", dailyMenu, dailyDate, sameGivens());
        openMenuForTest();
        pressMenu(409);
        pressMenu(402);
    } else if (phase == 5) {
        fprintf(stderr, "dailytest saved: daily=%d date=%s same=%d solved=%d\n", dailyMenu, dailyDate, sameGivens(), game.solved);
    }
    dailyPhase++;
    if (phase < 5) selftestNext(delay);
    else PostMessageW(window, WM_CLOSE, 0, 0);
}

static int halfGivens[81];

static int filledCells() {
    int n = 0;
    for (int i = 0; i < 81; i++) if (game.value[i] != 0) n++;
    return n;
}

static void halvesTest(int step) {
    static int filled, errors;
    if (step == 0) {
        openMenuForTest();
        pressMenu(400);
    } else if (step == 1) {
        pressTool(4);
        pressTool(4);
        filled = filledCells();
        memcpy(halfGivens, game.given, sizeof halfGivens);
        openMenuForTest();
        pressMenu(401);
    } else if (step == 2) {
        fprintf(stderr, "halves medium: level=%d g0=%d g1=%d\n", game.level, prefStr("g0")[0] != 0, prefStr("g1")[0] != 0);
        openMenuForTest();
        pressMenu(405);
        errors = game.showErrors;
        layoutMenu();
        fprintf(stderr, "halves menu: row0=%d,%d row1=%d\n", menuItemCount[0], menuItems[0][1], menuItemCount[1]);
        pressMenu(470);
    } else if (step == 3) {
        bool same = memcmp(halfGivens, game.given, sizeof halfGivens) == 0;
        fprintf(stderr, "halves resumed: level=%d same=%d filled=%d/%d errors=%d/%d g0=%d g1=%d menu=%d\n", game.level, same, filledCells(), filled, game.showErrors, errors, prefStr("g0")[0] != 0, prefStr("g1")[0] != 0, menuOpen);
        openMenuForTest();
        pressMenu(400);
    } else if (step == 4) {
        bool same = memcmp(halfGivens, game.given, sizeof halfGivens) == 0;
        fprintf(stderr, "halves new easy: level=%d same=%d g0=%d g1=%d\n", game.level, same, prefStr("g0")[0] != 0, prefStr("g1")[0] != 0);
        openMenuForTest();
        pressMenu(409);
        layoutMenu();
        int pairs = 0;
        for (int row = 0; row < menuRows; row++) if (menuItemCount[row] == 2 && menuItems[row][1] >= 470 && menuItems[row][1] < 475) pairs++;
        fprintf(stderr, "halves daily menu: resume rows=%d\n", pairs);
        pressMenu(MENU_NEW);
        pressMenu(471);
    } else {
        fprintf(stderr, "halves medium again: level=%d g0=%d g1=%d menu=%d\n", game.level, prefStr("g0")[0] != 0, prefStr("g1")[0] != 0, menuOpen);
    }
    if (step < 5) selftestNext(400);
    else PostMessageW(window, WM_CLOSE, 0, 0);
}

void selftestRun() {
    int step = selftestStep++;
    if (pendingLevel >= 0) {
        selftestStep = step;
        selftestNext(300);
        return;
    }
    if (strcmp(selftestMode, "demo") == 0) {
        int given = 0;
        while (given < 80 && game.given[given] == 0) given++;
        if (step == 0) { forcedDark = 0; applyTheme(); pressMenu(402); }
        else if (step <= 12) pressTool(4);
        else if (step == 13) { pressCell(given); snapshot("1-board"); }
        else if (step == 14) {
            demoDigit = 1;
            for (int d = 2; d <= 9; d++) if (game_remaining(&game, d) > game_remaining(&game, demoDigit)) demoDigit = d;
            pressCell(given);
            pressKey(demoDigit - 1);
            snapshot("2-lock");
        }
        else if (step == 15) { pressKey(demoDigit - 1); pressTool(4); snapshot("3-hint"); }
        else if (step == 16) { pressMenuButton(); snapshot("4-menu"); }
        else if (step == 17) pressMenu(407);
        else if (step == 18) { forcedDark = 1; applyTheme(); snapshot("5-dark"); }
        fprintf(stderr, "demo %d: sel=%d sticky=%d hint=%d menu=%d size=%.0fx%.0f\n", step, game.selected, game.sticky, game.hintKind, menuOpen, viewW, viewH);
        if (step < 18) selftestNext(400);
        else PostMessageW(window, WM_CLOSE, 0, 0);
        return;
    }
    if (strcmp(selftestMode, "solve") == 0) {
        if (step == 0) pressMenu(400);
        else if (game.active && !game.solved) {
            pressTool(4);
            pressTool(4);
        }
        fprintf(stderr, "solvetest %d: active=%d solved=%d\n", step, game.active, game.solved);
        if (game.solved) {
            snapshot("solved");
            layoutMenu();
            fprintf(stderr, "solved menu rows=%d rate=%d stats=%s\n", menuRows, reviewOffered, prefStr("st"));
            PostMessageW(window, WM_CLOSE, 0, 0);
        } else if (step < 400) selftestNext(20);
        return;
    }
    if (strcmp(selftestMode, "variants") == 0) {
        static const int menuSteps[3][2] = {{450, 401}, {451, 402}, {452, 400}};
        int round = step / 5, phase = step % 5;
        if (round < 3) {
            if (phase == 0) { if (!menuOpen) pressMenuButton(); pressMenu(417); }
            else if (phase == 1) pressMenu(menuSteps[round][0]);
            else if (phase == 2) pressMenu(menuSteps[round][1]);
            else if (phase == 3) { pressTool(4); char name[16]; snprintf(name, sizeof name, "v%d-hint", round); snapshot(name); }
            else { pressTool(4); pressTool(3); char name[16]; snprintf(name, sizeof name, "v%d-notes", round); snapshot(name); }
        }
        fprintf(stderr, "variants %d: kind=%d size=%d n=%d active=%d hint=%d menu=%d variantsOpen=%d\n", step, variant ? variant->shape.kind : -1, game.size, game.n, game.active, game.hintKind, menuOpen, variantsOpen);
        if (step < 14) selftestNext(300);
        else PostMessageW(window, WM_CLOSE, 0, 0);
        return;
    }
    if (strcmp(selftestMode, "support") == 0) {
        supportTest();
        return;
    }
    if (strcmp(selftestMode, "themes") == 0) {
        if (step == 0) pressMenu(400);
        else if (step == 1) { pressMenuButton(); snapshot("themes-main"); }
        else if (step == 2) { pressMenu(MENU_NEW); snapshot("themes-new"); }
        else if (step == 3) { pressMenu(MENU_BACK); pressMenu(MENU_SETTINGS); snapshot("themes-settings"); }
        else if (step <= 6) {
            pressMenu(460 + NAVY + step - 4);
            char name[16];
            snprintf(name, sizeof name, "themes-menu-%d", NAVY + step - 4);
            snapshot(name);
            pressMenu(MENU_BACK);
            pressMenu(407);
            pressCell(40);
            snprintf(name, sizeof name, "themes-%d", NAVY + step - 4);
            snapshot(name);
            pressMenuButton();
            pressMenu(MENU_SETTINGS);
        }
        fprintf(stderr, "themestest %d: theme=%d page=%d menu=%d rows=%d\n", step, theme, menuPage, menuOpen, menuRows);
        if (step < 6) selftestNext(500);
        else PostMessageW(window, WM_CLOSE, 0, 0);
        return;
    }
    if (strcmp(selftestMode, "daily") == 0) {
        dailyTest();
        return;
    }
    if (strcmp(selftestMode, "finish") == 0) {
        float rowX = msgX + msgW / 2, rowY = msgY + msgH / 2;
        if (step == 0) { forcedDark = 0; applyTheme(); pressMenu(400); }
        else if (step == 1) {
            int moves = 0;
            for (int i = 0; i < game.size && moves < 3; i++) {
                if (game.value[i] != 0) continue;
                game_select(&game, i);
                game_enter(&game, game.solution[i]);
                moves++;
            }
            game_select(&game, GAME_NONE);
            pressTool(0);
            pressTool(0);
            snapshot("redo");
        } else if (step == 2) { press(rowX, rowY); snapshot("redo-after"); }
        else if (step == 3) {
            for (int i = 0; i < game.size && !game_finishable(&game); i++) {
                if (game.value[i] != 0) continue;
                game_select(&game, i);
                game_enter(&game, game.solution[i]);
            }
            game_select(&game, GAME_NONE);
            finish(true);
            snapshot("finish");
        } else if (step == 4) { press(rowX, rowY); snapshot("finish-done"); }
        fprintf(stderr, "finishtest %d: row=%d redo=%d finishable=%d solved=%d hist=%d\n", step, rowAction(), game.redoCount, game_finishable(&game), game.solved, game.histCount);
        if (step < 4) selftestNext(500);
        else PostMessageW(window, WM_CLOSE, 0, 0);
        return;
    }
    if (strcmp(selftestMode, "halves") == 0) {
        halvesTest(step);
        return;
    }
    if (step == 0) pressMenu(400);
    else if (step == 1) pressKey(2);
    else if (step == 2) pressCell(0);
    else if (step == 3) pressTool(2);
    else if (step == 4) pressCell(1);
    else if (step == 5) pressTool(4);
    else if (step == 6) { pressMenuButton(); snapshot("menu"); }
    else if (step == 7) { handleKey(VK_DOWN); snapshot("menu-keyboard"); }
    else if (step == 8) pressMenu(407);
    else if (step == 9) { pressMenuButton(); pressMenu(411); snapshot("stats"); }
    else if (step == 10) { closeStats(); pressMenu(409); snapshot("daily"); }
    else if (step == 11) { pressMenu(415); pressMenu(460 + 2); snapshot("archive-purple"); }
    fprintf(stderr, "selftest %d: active=%d pending=%d sel=%d sticky=%d note=%d v0=%d given0=%d n1=%d given1=%d hint=%d menu=%d rows=%d theme=%d day=%s\n", step, game.active, pendingLevel, game.selected, game.sticky, game.noteMode, game.value[0], game.given[0], game.notes[1], game.given[1], game.hintKind, menuOpen, menuRows, theme, dailyDay);
    if (step < 11) selftestNext(400);
    else PostMessageW(window, WM_CLOSE, 0, 0);
}

static LRESULT CALLBACK windowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_SIZE:
        if (wParam == SIZE_MINIMIZED) {
            hidden();
            return 0;
        }
        resized();
        return 0;
    case WM_DPICHANGED: {
        dpi = HIWORD(wParam);
        RECT *r = (RECT *)lParam;
        SetWindowPos(hwnd, NULL, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
        resized();
        return 0;
    }
    case WM_GETMINMAXINFO: {
        MINMAXINFO *info = (MINMAXINFO *)lParam;
        info->ptMinTrackSize.x = toPx(420);
        info->ptMinTrackSize.y = toPx(480);
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        if (canvasOpen(&screenCanvas, (UINT)(rc.right - rc.left), (UINT)(rc.bottom - rc.top), dpi / 96.f)) {
            canvas = &screenCanvas;
            paintAll();
            GdipFlush(screenCanvas.graphics, FlushIntentionSync);
            BitBlt(ps.hdc, 0, 0, rc.right - rc.left, rc.bottom - rc.top, screenCanvas.dc, 0, 0, SRCCOPY);
        }
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_LBUTTONDOWN:
        SetCapture(hwnd);
        if (keyboardFocus) {
            keyboardFocus = false;
            invalidate();
        }
        downAt(toDip(GET_X_LPARAM(lParam)), toDip(GET_Y_LPARAM(lParam)));
        return 0;
    case WM_MOUSEMOVE:
        if (GetCapture() == hwnd) moveAt(toDip(GET_X_LPARAM(lParam)), toDip(GET_Y_LPARAM(lParam)));
        return 0;
    case WM_LBUTTONUP:
        if (GetCapture() == hwnd) {
            upAt(toDip(GET_X_LPARAM(lParam)), toDip(GET_Y_LPARAM(lParam)));
            ReleaseCapture();
        }
        return 0;
    case WM_CAPTURECHANGED:
        downTarget = -1;
        return 0;
    case WM_KEYDOWN:
        if (handleKey(wParam)) return 0;
        break;
    case WM_TIMER:
        KillTimer(hwnd, wParam);
        if (wParam == TIMER_CLOCK) {
            timerOn = false;
            run();
        } else if (wParam == TIMER_SELFTEST && selftestMode) {
            selftestRun();
        } else if (wParam == TIMER_STORE) {
            storePoll();
        }
        return 0;
    case WM_ACTIVATE:
        focusChanged(LOWORD(wParam) != WA_INACTIVE && !HIWORD(wParam));
        break;
    case WM_SETTINGCHANGE:
        if (wParam == SPI_SETHIGHCONTRAST || (lParam && wcscmp((const wchar_t *)lParam, L"ImmersiveColorSet") == 0)) {
            applyTheme();
            invalidate();
        }
        break;
    case WM_THEMECHANGED:
        applyTheme();
        invalidate();
        break;
    case WM_GENERATED:
        generated((Job *)lParam);
        return 0;
    case WM_QUERYENDSESSION:
        game_pause(&game, nowMs());
        saveGame();
        savePlacement();
        prefsFlush();
        return TRUE;
    case WM_CLOSE:
        game_pause(&game, nowMs());
        saveGame();
        savePlacement();
        prefsFlush();
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show) {
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    prefsOpen();
    loadTexts();
    restoreState();
    if (!graphicsOpen()) return 1;
    applyTheme();

    WNDCLASSEXW wc;
    memset(&wc, 0, sizeof wc);
    wc.cbSize = sizeof wc;
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = windowProc;
    wc.hInstance = instance;
    wc.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(1));
    wc.hIconSm = (HICON)LoadImageW(instance, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0);
    wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    wc.lpszClassName = L"BareSudoku";
    RegisterClassExW(&wc);

    selftestMode = getenv("BARESUDOKU_SELFTEST");
    const char *size = getenv("BARESUDOKU_SHOT_SIZE");
    if (size && sscanf(size, "%fx%f", &shotW, &shotH) != 2) shotW = shotH = 0;
    HDC screen = GetDC(NULL);
    dpi = (UINT)GetDeviceCaps(screen, LOGPIXELSX);
    ReleaseDC(NULL, screen);
    float clientW = shotW > 0 ? shotW : 1100, clientH = shotH > 0 ? shotH : 760;
    RECT rect = {0, 0, toPx(clientW), toPx(clientH)};
    DWORD style = WS_OVERLAPPEDWINDOW;
    AdjustWindowRectEx(&rect, style, FALSE, 0);
    window = CreateWindowExW(0, L"BareSudoku", text[S_TITLE], style, CW_USEDEFAULT, CW_USEDEFAULT, rect.right - rect.left, rect.bottom - rect.top, NULL, NULL, instance, NULL);
    if (!window) return 1;
    dpi = GetDpiForWindow(window);
    applyTitleBar();
    if (selftestMode || !restorePlacement(show)) ShowWindow(window, show);
    UpdateWindow(window);
    resized();
    shown();
    storeCheckLicense();
    if (selftestMode) selftestNext(800);

    MSG message;
    while (GetMessageW(&message, NULL, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
        prefsFlush();
    }
    prefsFlush();
    return 0;
}
