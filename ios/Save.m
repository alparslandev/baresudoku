#include "BoardView.h"

Game game;
Sudoku engine;
Variant *variant;
NSString *dailyDate = @"";
BOOL dailyArchive;
BOOL ranked;
enum { DAILY_HALVES = 40 };
static NSString *const CAGES_END = @"#", *const DAILY_PREFIX = @"d2";

int64_t nowMs(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

static NSString *cageText(const VariantShape *shape) {
    NSMutableArray *cells = [NSMutableArray array], *sums = [NSMutableArray array];
    for (int c = 0; c < shape->size; c++) [cells addObject:@(shape->cageOf[c]).stringValue];
    for (int k = 0; k < shape->cageCount; k++) [sums addObject:@(shape->cageSum[k]).stringValue];
    return [NSString stringWithFormat:@"%@;%@", [cells componentsJoinedByString:@","], [sums componentsJoinedByString:@","]];
}

static int readCages(VariantShape *shape, NSString *text) {
    NSArray *parts = [text componentsSeparatedByString:@";"];
    if (parts.count != 2) return 0;
    NSArray *cells = [parts[0] componentsSeparatedByString:@","], *sums = [parts[1] componentsSeparatedByString:@","];
    if ((int)cells.count != shape->size || sums.count < 1 || sums.count > VARIANT_MAX_CAGES) return 0;
    int count = (int)sums.count;
    int cageOf[VARIANT_MAX_CELLS], cageSum[VARIANT_MAX_CAGES], members[VARIANT_MAX_CAGES] = {0};
    NSCharacterSet *digits = [NSCharacterSet characterSetWithCharactersInString:@"-0123456789"];
    for (int k = 0; k < count; k++) {
        NSString *s = sums[k];
        if (s.length == 0 || [s stringByTrimmingCharactersInSet:digits].length) return 0;
        cageSum[k] = s.intValue;
        if (cageSum[k] < 1 || cageSum[k] > 45) return 0;
    }
    for (int c = 0; c < shape->size; c++) {
        NSString *s = cells[c];
        if (s.length == 0 || [s stringByTrimmingCharactersInSet:digits].length) return 0;
        cageOf[c] = s.intValue;
        if (cageOf[c] < -1 || cageOf[c] >= count) return 0;
        if (cageOf[c] >= 0 && ++members[cageOf[c]] > 9) return 0;
    }
    for (int k = 0; k < count; k++) if (members[k] == 0) return 0;
    variant_set_cages(shape, cageOf, cageSum, count);
    return 1;
}

void useVariant(Variant *next) {
    if (variant != next) free(variant);
    variant = next;
    game_set_shape(&game, next ? &next->shape : NULL);
}

BOOL restoreVariant(NSUserDefaults *defaults) {
    useVariant(NULL);
    NSString *kindText = [defaults stringForKey:@"vk"] ?: @"";
    if (kindText.length == 0) return YES;
    int kind = kindText.intValue;
    if (![kindText isEqualToString:@(kind).stringValue] || kind < 0 || kind >= VARIANT_KINDS) return NO;
    Variant *v = malloc(sizeof(Variant));
    variant_init(v, kind, arc4random());
    if (kind == VARIANT_KIND_KILLER && !readCages(&v->shape, [defaults stringForKey:@"vc"] ?: @"")) {
        free(v);
        return NO;
    }
    useVariant(v);
    return YES;
}

void saveGame(void) {
    char *encoded = game_encode(&game, nowMs());
    NSUserDefaults *defaults = [NSUserDefaults standardUserDefaults];
    [defaults setObject:[NSString stringWithUTF8String:encoded] forKey:@"g"];
    [defaults setObject:dailyDate forKey:@"dd"];
    [defaults setObject:variant ? @(variant->shape.kind).stringValue : @"" forKey:@"vk"];
    [defaults setObject:variant && variant->shape.kind == VARIANT_KIND_KILLER ? cageText(&variant->shape) : @"" forKey:@"vc"];
    [defaults setBool:dailyArchive forKey:@"da"];
    [defaults setBool:ranked forKey:@"gr"];
    free(encoded);
}

static NSString *halfKey(int kind, NSString *day, int level) {
    if (kind >= 0) return [NSString stringWithFormat:@"v%d%d", kind, level];
    return day.length ? [NSString stringWithFormat:@"d%@.%d", day, level] : [NSString stringWithFormat:@"g%d", level];
}

static NSString *playingKey(void) {
    if (!game.active || game_over(&game)) return @"";
    return halfKey(variant ? variant->shape.kind : -1, dailyDate, game.level);
}

static NSString *menuKey(int level) {
    return halfKey(menuKind, dailyMenu ? dailyDay : @"", level);
}

BOOL hasHalf(int level) {
    NSString *key = menuKey(level);
    return [key isEqualToString:playingKey()] || [[NSUserDefaults standardUserDefaults] stringForKey:key];
}

void dropHalf(int kind, NSString *day, int level) {
    [[NSUserDefaults standardUserDefaults] removeObjectForKey:halfKey(kind, day, level)];
}

static void dropOldestDaily(NSString *kept) {
    NSUserDefaults *defaults = [NSUserDefaults standardUserDefaults];
    int count = 0;
    NSString *oldest = nil;
    for (NSString *key in [defaults dictionaryRepresentation]) {
        if (![key hasPrefix:DAILY_PREFIX]) continue;
        count++;
        if (![key isEqualToString:kept] && (!oldest || [key compare:oldest] == NSOrderedAscending)) oldest = key;
    }
    if (count > DAILY_HALVES) [defaults removeObjectForKey:oldest];
}

void stashHalf(void) {
    NSString *key = playingKey();
    if (!key.length) return;
    char *encoded = game_encode(&game, nowMs());
    NSString *cages = variant && variant->shape.kind == VARIANT_KIND_KILLER ? [cageText(&variant->shape) stringByAppendingString:CAGES_END] : @"";
    [[NSUserDefaults standardUserDefaults] setObject:[cages stringByAppendingString:[NSString stringWithUTF8String:encoded]] forKey:key];
    free(encoded);
    if ([key hasPrefix:DAILY_PREFIX]) dropOldestDaily(key);
}

void loadHalves(NSUserDefaults *defaults) {
    for (int level = 0; level < SUDOKU_LEVELS; level++) {
        NSString *key = halfKey(-1, @"", level);
        if ([key isEqualToString:playingKey()] || !game_half([defaults stringForKey:key].UTF8String, level, NULL)) dropHalf(-1, @"", level);
    }
}

static BOOL loadHalf(int kind, NSString *half, int level) {
    Variant *shaped = NULL;
    BOOL caged = YES;
    NSRange end = [half rangeOfString:CAGES_END];
    if (kind >= 0) {
        shaped = malloc(sizeof(Variant));
        variant_init(shaped, kind, arc4random());
        if (kind == VARIANT_KIND_KILLER) caged = end.length && readCages(&shaped->shape, [half substringToIndex:end.location]);
    }
    NSString *moves = end.length ? [half substringFromIndex:NSMaxRange(end)] : half;
    const VariantShape *shape = shaped ? &shaped->shape : NULL;
    if (!caged || !game_half(moves.UTF8String, level, shape)) {
        free(shaped);
        return NO;
    }
    stashHalf();
    useVariant(shaped);
    return game_load_half(&game, moves.UTF8String, level, shape);
}

@implementation BoardView (Save)

- (void)resumeHalf:(int)level {
    NSString *key = menuKey(level), *day = dailyMenu ? dailyDay : @"";
    if (![key isEqualToString:playingKey()]) {
        BOOL loaded = loadHalf(menuKind, [[NSUserDefaults standardUserDefaults] stringForKey:key] ?: @"", level);
        dropHalf(menuKind, day, level);
        if (!loaded) {
            [self setNeedsDisplay];
            UIAccessibilityPostNotification(UIAccessibilityLayoutChangedNotification, nil);
            return;
        }
        dailyDate = day;
        dailyArchive = day.length > 0 && ![day isEqualToString:todayKey()];
        ranked = NO;
        recorded = NO;
        pricesFetched = NO;
        game.rating = variant ? 0 : sudoku_rate(&engine, game.given);
        saveGame();
    }
    [self closeMenu];
}

@end
