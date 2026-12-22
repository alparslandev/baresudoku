#include "BoardView.h"

Game game;
Sudoku engine;
Variant *variant;
NSString *dailyDate = @"";
BOOL dailyArchive;
BOOL ranked;
static NSString *halves[SUDOKU_LEVELS];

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
    if (![kindText isEqualToString:@(kind).stringValue] || kind < 0 || kind > VARIANT_KIND_MINI) return NO;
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

static BOOL playingHalf(void) {
    return game.active && !game_over(&game) && !variant && dailyDate.length == 0;
}

BOOL hasHalf(int level) {
    return halves[level] != nil || (playingHalf() && game.level == level);
}

void putHalf(int level, NSString *half) {
    halves[level] = half;
    NSString *key = [NSString stringWithFormat:@"g%d", level];
    if (half) [[NSUserDefaults standardUserDefaults] setObject:half forKey:key];
    else [[NSUserDefaults standardUserDefaults] removeObjectForKey:key];
}

void stashHalf(void) {
    if (!playingHalf()) return;
    char *encoded = game_encode(&game, nowMs());
    putHalf(game.level, [NSString stringWithUTF8String:encoded]);
    free(encoded);
}

void loadHalves(NSUserDefaults *defaults) {
    for (int level = 0; level < SUDOKU_LEVELS; level++) {
        NSString *half = [defaults stringForKey:[NSString stringWithFormat:@"g%d", level]];
        halves[level] = half && game_half(half.UTF8String, level) && !(playingHalf() && game.level == level) ? half : nil;
    }
}

@implementation BoardView (Save)

- (void)resumeHalf:(int)level {
    if (!(playingHalf() && game.level == level)) {
        NSString *half = halves[level];
        if (!half || !game_half(half.UTF8String, level)) {
            putHalf(level, nil);
            [self setNeedsDisplay];
            UIAccessibilityPostNotification(UIAccessibilityLayoutChangedNotification, nil);
            return;
        }
        stashHalf();
        useVariant(NULL);
        game_load_half(&game, half.UTF8String, level);
        putHalf(level, nil);
        dailyDate = @"";
        dailyArchive = NO;
        ranked = NO;
        recorded = NO;
        pricesFetched = NO;
        game.rating = sudoku_rate(&engine, game.given);
        saveGame();
    }
    [self closeMenu];
}

@end
