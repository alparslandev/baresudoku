#include "BoardView.h"

int pendingLevel = -1;
BOOL recorded;
BOOL pricesFetched;

@implementation BoardView (Play)

- (void)act:(int)t {
    if (t >= 100 && t < 109 && t - 99 > game.n) return;
    BOOL changed = NO;
    if (t >= 100 && t < 109 && colorMode) changed = t - 99 <= 7 && game_paint(&game, t - 99 <= 6 ? t - 99 : 0);
    else if (t >= 100 && t < 109) changed = game_key(&game, t - 99);
    else if (t == 200) changed = game_undo(&game);
    else if (t == REDO_KEY) changed = game_redo(&game);
    else if (t == ROW_TARGET) {
        int row = [self rowAction];
        changed = row == ROW_FINISH ? game_finish(&game) : row == ROW_REDO && game_redo(&game);
    }
    else if (t == 201) changed = colorMode ? game_paint(&game, 0) : game_erase(&game);
    else if (t == 202) {
        game_cycle_notes(&game);
        changed = YES;
    } else if (t == 205) {
        colorMode = !colorMode;
        game.sticky = 0;
        game.brush = GAME_NONE;
        changed = YES;
    }
    else if (t == 203) changed = game_fill_notes(&game);
    else if (t == 204) changed = variant ? game_hint_variant(&game, variant) : game_hint(&game, &engine);
    else if (t == 300) {
        [self openMenu];
        return;
    } else if (t >= WHY_PREV && t <= WHY_BODY) {
        [self whyAct:t];
        return;
    } else if (t == 302) {
        [self explain];
        return;
    }
    [self finish:changed];
}

- (void)finish:(BOOL)changed {
    if (game.solved) {
        int64_t now = nowMs();
        game_pause(&game, now);
        [self stopTimer];
        if (!recorded) {
            recorded = YES;
            int seconds = (int)(game_time(&game, now) / 1000);
            if (!variant) recordSolved(game.level, seconds, dailyDate, dailyArchive, !game.assisted && !game.slips);
            if (ranked && !variant && !dailyDate.length && !game.assisted && game.slips <= GAME_MISTAKES) postScore(game.level, seconds);
            dailyMenu = NO;
            [self requestReviewIfDue];
            loadStore();
        }
    } else if (game.active && game_lost(&game)) {
        game_pause(&game, nowMs());
        [self stopTimer];
        if (changed && !menuOpen) [self openMenu];
    } else if (game.active && !pricesFetched && pricesDue()) {
        pricesFetched = YES;
        loadStore();
    }
    if (changed) saveGame();
    [self setNeedsDisplay];
    NSString *message = game.active && game_hint_active(&game) ? [self hintMessage] : nil;
    if (message && ![message isEqualToString:axLastMessage]) UIAccessibilityPostNotification(UIAccessibilityAnnouncementNotification, message);
    axLastMessage = message;
    if (game.solved) UIAccessibilityPostNotification(UIAccessibilityScreenChangedNotification, nil);
}

- (void)startGame:(int)level {
    if (pendingLevel >= 0) return;
    menuOpen = NO;
    menuPage = PAGE_MAIN;
    statsOpen = NO;
    idle = NO;
    int kind = variantOpen(menuKind) ? menuKind : -1;
    NSString *day = dailyMenu && kind < 0 ? (supporter ? dailyDay : todayKey()) : @"";
    BOOL archive = day.length > 0 && ![day isEqualToString:todayKey()];
    game_pause(&game, nowMs());
    [self stopTimer];
    wasGenerating = YES;
    pendingLevel = level;
    [self setNeedsDisplay];
    UIAccessibilityPostNotification(UIAccessibilityScreenChangedNotification, nil);
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
        int *puzzle = calloc(81, sizeof(int));
        Variant *shaped = NULL;
        Sudoku *worker = NULL;
        if (kind >= 0) {
            shaped = malloc(sizeof(Variant));
            variant_init(shaped, kind, arc4random());
            variant_generate(shaped, level, puzzle);
        } else {
            worker = malloc(sizeof(Sudoku));
            sudoku_init(worker, ((uint64_t)arc4random() << 32) ^ arc4random());
            if (day.length) sudoku_seed(worker, dailySeed(day, level));
            sudoku_generate(worker, level, puzzle);
        }
        dispatch_async(dispatch_get_main_queue(), ^{
            stashHalf();
            if (!shaped && !day.length) putHalf(level, nil);
            useVariant(shaped);
            game_start(&game, puzzle, shaped ? shaped->solution : worker->solution, level);
            game.rating = shaped ? 0 : worker->rating;
            free(puzzle);
            free(worker);
            dailyDate = day;
            dailyArchive = archive;
            ranked = !shaped && !day.length;
            recorded = NO;
            pricesFetched = NO;
            if (!shaped) recordStart(level);
            saveGame();
            pendingLevel = -1;
            [current setNeedsDisplay];
            UIAccessibilityPostNotification(UIAccessibilityScreenChangedNotification, nil);
        });
    });
}

@end
