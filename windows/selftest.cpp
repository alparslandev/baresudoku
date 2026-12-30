#include "app.h"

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
        bool levels = (target >= 400 && target < 405) || (target >= 470 && target < 475) || target == 415 || target == 416 || target > MENU_DAY || target == 417 || target == 406 || target == MENU_CLASSIC;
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
        supporter = false;
        theme = NAVY;
        applyTheme();
        if (!menuOpen) pressMenuButton();
        menuPage = PAGE_MAIN;
        layoutMenu();
        bool perks = menuRectOf(MENU_PERKS).w > 0;
        snapshot("support-0-menu");
        menuPage = PAGE_SETTINGS;
        layoutMenu();
        bool navy = menuRectOf(460 + NAVY).w > 0, paper = menuRectOf(460 + PAPER).w > 0;
        snapshot("support-0-locked-themes");
        menuAction(409);
        layoutMenu();
        bool calendar = menuRectOf(415).w > 0 && menuRectOf(MENU_DAY + monthLength()).w > 0 && menuRectOf(400).w > 0;
        snapshot("support-0-daily");
        menuAction(415);
        menuAction(MENU_DAY + 1);
        layoutMenu();
        bool offered = menuRectOf(MENU_BUY).w > 0 && menuRectOf(MENU_PERKS).w > 0, archive = menuRectOf(400).w > 0;
        snapshot("support-0-locked-daily");
        menuAction(416);
        menuAction(MENU_DAY + atoi(todayKey().s + 8));
        layoutMenu();
        bool back = menuRectOf(400).w > 0 && !menuRectOf(MENU_BUY).w;
        dailyMenu = false;
        menuPage = PAGE_MAIN;
        fprintf(stderr, "support locked: perks=%d navy=%d paper=%d active=%d calendar=%d offered=%d archive=%d back=%d\n", perks, navy, paper, activeTheme(), calendar, offered, archive, back);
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
        if (!menuOpen) pressMenuButton();
        menuPage = PAGE_MAIN;
        layoutMenu();
        fprintf(stderr, "support open: perks=%d active=%d\n", menuRectOf(MENU_PERKS).w > 0, activeTheme());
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

static const char *const WHY_PUZZLES[2][3] = {
    {"000912475149758263257000189000009050905070600030805920600090502014023890092080000", "000010070009750260207000009000009050005070600030800000600000502014023800090080000", "368912475149758263257634189876249351925371648431865927683497512714523896592186734"},
    {"307560082060032005025070630080356027652147398703298560090625003571983246236714859", "007500082060030005000000030080006007050107090700200060090000000500080040230004800", "347561982169832475825479631984356127652147398713298564498625713571983246236714859"}
};

static void whyTest(int step) {
    int pick = getenv("BARESUDOKU_WHY") && strcmp(getenv("BARESUDOKU_WHY"), "swordfish") == 0;
    if (step == 0) {
        forcedDark = getenv("BARESUDOKU_DARK") ? 1 : 0;
        applyTheme();
        int given[81], full[81];
        for (int i = 0; i < 81; i++) {
            given[i] = WHY_PUZZLES[pick][1][i] - '0';
            full[i] = WHY_PUZZLES[pick][2][i] - '0';
        }
        useVariant(NULL);
        game_start(&game, given, full, 3);
        for (int i = 0; i < 81; i++) game.value[i] = WHY_PUZZLES[pick][0][i] - '0';
        menuOpen = false;
        invalidate();
    } else if (step == 1) {
        pressTool(4);
        snapshot("why-0-hint");
    } else if (step == 2) {
        press(msgX + msgW / 2, msgY + msgH / 2);
        snapshot("why-1");
    } else if (whyLive() && whyPageNumber() < whyPages() - 1) {
        whyAct(WHY_NEXT);
        char name[16];
        snprintf(name, sizeof name, "why-%d", whyPageNumber() + 1);
        snapshot(name);
    } else {
        whyAct(WHY_CLOSE);
        snapshot("why-closed");
        pressTool(4);
        snapshot("why-placed");
        fprintf(stderr, "whytest done: pages=%d placed=%d\n", whyPages(), game.value[game.hintCell]);
        PostMessageW(window, WM_CLOSE, 0, 0);
        return;
    }
    fprintf(stderr, "whytest %d: open=%d page=%d pages=%d hint=%d tech=%d\n", step, whyLive(), whyPageNumber(), whyPages(), game.hintKind, game.hintTech);
    selftestNext(400);
}

static int keptGivens[81], keptFilled;

static void keepMove() {
    pressTool(4);
    pressTool(4);
    memcpy(keptGivens, game.given, sizeof keptGivens);
    keptFilled = filledCells();
}

static int resumeRows() {
    int pairs = 0;
    layoutMenu();
    for (int row = 0; row < menuRows; row++) if (menuItemCount[row] == 2 && menuItems[row][1] >= 470 && menuItems[row][1] < 475) pairs++;
    return pairs;
}

static void keptReport(const char *name) {
    fprintf(stderr, "kept %s: kind=%d level=%d date=%d same=%d filled=%d menu=%d\n", name, variant ? variant->shape.kind : -1, game.level, (int)strlen(dailyDate), memcmp(keptGivens, game.given, sizeof keptGivens) == 0, filledCells() == keptFilled, menuOpen);
}

static void keptTest(int step) {
    static const int KINDS_SHOWN[4] = {450, 451, 452, 454};
    int kind = step / 4 - 1, phase = step % 4;
    if (step == 0) {
        supporter = true;
        openMenuForTest();
        pressMenu(409);
        pressMenu(401);
    } else if (step == 1) {
        keepMove();
        openMenuForTest();
        pressMenu(MENU_NEW);
        pressMenu(402);
    } else if (step == 2) {
        openMenuForTest();
        pressMenu(409);
        fprintf(stderr, "kept daily rows=%d\n", resumeRows());
        snapshot("kept-daily");
        pressMenu(471);
    } else if (step == 3) {
        keptReport("daily");
    } else if (kind < 4 && phase == 0) {
        openMenuForTest();
        pressMenu(MENU_NEW);
        pressMenu(417);
        pressMenu(KINDS_SHOWN[kind]);
        pressMenu(400);
    } else if (kind < 4 && phase == 1) {
        keepMove();
        openMenuForTest();
        pressMenu(MENU_NEW);
        pressMenu(MENU_CLASSIC);
        pressMenu(402);
    } else if (kind < 4 && phase == 2) {
        openMenuForTest();
        pressMenu(MENU_NEW);
        pressMenu(417);
        pressMenu(KINDS_SHOWN[kind]);
        fprintf(stderr, "kept variant rows=%d\n", resumeRows());
        if (kind == 2) snapshot("kept-mini");
        pressMenu(470);
    } else if (kind < 4) {
        keptReport("variant");
        openMenuForTest();
        pressMenu(MENU_NEW);
        if (menuKind >= 0) pressMenu(MENU_CLASSIC);
        pressMenu(402);
    } else {
        for (int i = 0; i < game.size; i++) {
            if (game.value[i] != 0) continue;
            game_select(&game, i);
            game_enter(&game, game.solution[i]);
        }
        finish(true);
        layoutMenu();
        bool daily = false, settings = false;
        for (int row = 0; row < menuRows; row++) {
            daily = daily || menuItems[row][0] == 409;
            settings = settings || menuItems[row][0] == MENU_SETTINGS;
        }
        snapshot("kept-solved");
        pressMenu(MENU_SETTINGS);
        int settingsPage = menuPage;
        pressMenu(MENU_BACK);
        pressMenu(409);
        fprintf(stderr, "kept solved: daily=%d settings=%d opened=%d,%d solved=%d\n", daily, settings, settingsPage == PAGE_SETTINGS, menuPage == PAGE_LEVELS && dailyMenu, game.solved);
        PostMessageW(window, WM_CLOSE, 0, 0);
        return;
    }
    selftestNext(400);
}

void selftestRun() {
    int step = selftestStep++;
    if (pendingLevel >= 0) {
        selftestStep = step;
        selftestNext(300);
        return;
    }
    if (strcmp(selftestMode, "why") == 0) {
        whyTest(step);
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
        static const int menuSteps[4][2] = {{450, 401}, {451, 402}, {452, 400}, {454, 400}};
        int round = step / 5, phase = step % 5;
        if (round < 4) {
            if (phase == 0) {
                if (round == 0) {
                    supporter = false;
                    menuKind = -1;
                    if (!menuOpen) pressMenuButton();
                    menuPage = PAGE_LEVELS;
                    layoutMenu();
                    bool offered = menuRectOf(417).w > 0;
                    snapshot("v-locked");
                    pressMenu(417);
                    layoutMenu();
                    fprintf(stderr, "variants locked: offered=%d opened=%d killer=%d diagonal=%d mini=%d tiny=%d\n", offered, variantsOpen, menuRectOf(450).w > 0, menuRectOf(451).w > 0, menuRectOf(452).w > 0, menuRectOf(454).w > 0);
                    snapshot("v-free-menu");
                    variantsOpen = false;
                    supporter = true;
                }
                if (!menuOpen) pressMenuButton();
                pressMenu(417);
            }
            else if (phase == 1) pressMenu(menuSteps[round][0]);
            else if (phase == 2) pressMenu(menuSteps[round][1]);
            else if (phase == 3) { pressTool(4); char name[16]; snprintf(name, sizeof name, "v%d-hint", round); snapshot(name); }
            else { pressTool(4); pressTool(3); char name[16]; snprintf(name, sizeof name, "v%d-notes", round); snapshot(name); }
        }
        fprintf(stderr, "variants %d: kind=%d size=%d n=%d active=%d hint=%d menu=%d variantsOpen=%d\n", step, variant ? variant->shape.kind : -1, game.size, game.n, game.active, game.hintKind, menuOpen, variantsOpen);
        if (step < 19) selftestNext(300);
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
    if (strcmp(selftestMode, "kept") == 0) {
        keptTest(step);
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
