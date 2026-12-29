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

bool wasGenerating;
bool shared;

static int cellsLeft() {
    int left = 0;
    for (int i = 0; i < game.size; i++) if (!game.value[i]) left++;
    return left;
}

void finish(bool changed) {
    if (game.solved) {
        int64_t now = nowMs();
        game_pause(&game, now);
        stopTimer();
        if (!recorded) {
            recorded = true;
            shared = false;
            if (!variant) recordSolved(game.level, (int)(game_time(&game, now) / 1000), dailyDate, dailyArchive, !game.assisted && !game.slips);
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
    if (showWhy()) {
        invalidate();
        return;
    }
    wchar_t digits[82];
    digitString(game.value, digits);
    Str url = format(L"%ls%lssolver/?p=%ls&hint=%d&tech=%d&d=%d", SITE, langPath(), digits, game.hintCell, game.hintTech, game.hintDigit);
    openUrl(url.s);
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
    job->kind = variantOpen(menuKind) ? menuKind : -1;
    job->level = level;
    if (dailyMenu && job->kind < 0) memcpy(job->day, supporter ? dailyDay : todayKey().s, 11);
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
