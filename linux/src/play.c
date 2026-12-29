#include "app.h"

static const char SITE[] = "https://baresudoku.com/";

uint32_t random32(void) {
    return g_random_int();
}

Game game;
Sudoku engine;
Variant *variant;
int pendingLevel = -1;
char dailyDate[11];
bool recorded;
bool dailyArchive;

void useVariant(Variant *next) {
    if (variant != next) free(variant);
    variant = next;
    game_set_shape(&game, next ? &next->shape : NULL);
}

bool wasGenerating;
bool shared;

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
        }
    } else if (game.active && game_lost(&game)) {
        game_pause(&game, nowMs());
        stopTimer();
        if (changed && !menuOpen) openMenu();
    }
    if (changed) saveGame();
    invalidate();
}

void openExplain(void) {
    if (showWhy()) {
        invalidate();
        return;
    }
    char digits[82];
    digitString(game.value, digits);
    Str url = format("%s%ssolver/?p=%s&hint=%d&tech=%d&d=%d", SITE, langPath(), digits, game.hintCell, game.hintTech, game.hintDigit);
    openUrl(url.s);
}

static Str shareText(void) {
    Str level = levelText(), clock = clockString(game_time(&game, 0));
    Str result = format("%s · %s", level.s, clock.s);
    if (variant) return format("%s · %s\n%s%s", gameName(), result.s, SITE, langPath());
    if (dailyDate[0]) {
        Str date = dateText(dailyDate);
        Str query = dailyArchive ? format("?d=%s", dailyDate) : format("%s", "");
        return format("%s %s · %s\n%s%sdaily/%s", text[S_DAILY], date.s, result.s, SITE, langPath(), query.s);
    }
    char digits[82];
    digitString(game.given, digits);
    return format("%s · %s\n%s%s?p=%s", text[S_TITLE], result.s, SITE, langPath(), digits);
}

void share(void) {
    Str s = shareText();
    copyText(s.s);
    shared = true;
    invalidate();
}

static void generated(Job *job) {
    stashHalf();
    if (!job->shaped && !job->day[0]) prefSet(halfKey(job->level), "");
    useVariant(job->shaped);
    game_start(&game, job->puzzle, job->shaped ? job->shaped->solution : job->worker->solution, job->level);
    game.rating = job->shaped ? 0 : job->worker->rating;
    memcpy(dailyDate, job->day, 11);
    dailyArchive = job->archive;
    recorded = false;
    if (!job->shaped) recordStart(job->level);
    saveGame();
    pendingLevel = -1;
    free(job->puzzle);
    free(job->worker);
    free(job);
    invalidate();
}

static gboolean deliver(void *data) {
    generated(data);
    return G_SOURCE_REMOVE;
}

static void *generateThread(void *arg) {
    Job *job = arg;
    job->puzzle = calloc(81, sizeof(int));
    if (job->kind >= 0) {
        job->shaped = malloc(sizeof(Variant));
        variant_init(job->shaped, job->kind, random32());
        variant_generate(job->shaped, job->level, job->puzzle);
    } else {
        job->worker = malloc(sizeof(Sudoku));
        sudoku_init(job->worker, ((uint64_t)random32() << 32) ^ random32());
        if (job->day[0]) sudoku_seed(job->worker, dailySeed(job->day, job->level));
        sudoku_generate(job->worker, job->level, job->puzzle);
    }
    g_idle_add(deliver, job);
    return NULL;
}

void startGame(int level) {
    if (pendingLevel >= 0) return;
    menuOpen = false;
    menuPage = PAGE_MAIN;
    statsOpen = false;
    idle = false;
    Job *job = calloc(1, sizeof(Job));
    job->kind = menuKind;
    job->level = level;
    if (dailyMenu && job->kind < 0) memcpy(job->day, dailyDay, 11);
    job->archive = job->day[0] && strcmp(job->day, todayKey().s) != 0;
    game_pause(&game, nowMs());
    stopTimer();
    wasGenerating = true;
    pendingLevel = level;
    invalidate();
    GThread *thread = g_thread_try_new("generate", generateThread, job, NULL);
    if (thread) g_thread_unref(thread);
    else generateThread(job);
}

void resumeHalf(int level) {
    if (!(playingHalf() && game.level == level)) {
        char *half = g_strdup(prefStr(halfKey(level)));
        if (!game_half(half, level)) {
            g_free(half);
            prefSet(halfKey(level), "");
            invalidate();
            return;
        }
        stashHalf();
        useVariant(NULL);
        game_load_half(&game, half, level);
        g_free(half);
        prefSet(halfKey(level), "");
        dailyDate[0] = 0;
        dailyArchive = false;
        recorded = false;
        game.rating = sudoku_rate(&engine, game.given);
        saveGame();
    }
    closeMenu();
}
