#import <UIKit/UIKit.h>
#import <StoreKit/StoreKit.h>
#import <GameKit/GameKit.h>
#include <string.h>
#include <time.h>
#include "Sudoku.h"
#include "Game.h"
#include "Variant.h"
#include "Texts.h"
#include "Awake.h"

enum { THEMES = 8, PAPER = 4, NAVY = 5, OLIVE = 6, PINK = 7, TIPS = 3 };
enum { PAGE_MAIN, PAGE_LEVELS, PAGE_SETTINGS };
enum { MENU_SETTINGS = 421, MENU_BACK = 422, MENU_NEW = 423, MENU_BOARD = 424, MENU_CLASSIC = 425 };
enum { S_UNDO = 4, S_ERASE, S_NOTE, S_FILL, S_HINT, S_NEW, S_ERRORS, S_ON, S_OFF, S_CANCEL, S_SOLVED, S_PREPARING,
    S_WRONG, S_NAKED, S_ROW, S_COL, S_BOX, S_AGAIN, S_TECH, S_TITLE = 28, S_RESTART = 29, S_ROWLABEL = 30, S_COLLABEL = 31, S_LEFT = 32, S_TECH_EXTRA = 33,
    S_MASTER = S_TECH_EXTRA + SUDOKU_TECH_COUNT - 7, S_DAILY, S_SHARE, S_PLAY, S_STATS, S_PLAYED, S_BEST, S_AVERAGE, S_STREAK,
    S_EXPLAIN, S_TIMER, S_COLOR, S_CORNER, S_RATE, S_SUPPORT, S_SUPPORTER, S_SUPPORT_FREE, S_SUPPORT_PERKS, S_BECOME,
    S_TIP, S_RESTORE, S_THANKS, S_STORE_WAIT, S_STORE_FAIL, S_STORE_OFF, S_NOTHING, S_THEME, S_THEME_NAME,
    S_PREV_DAY = S_THEME_NAME + THEMES, S_NEXT_DAY, S_VARIANTS, S_DIAG, S_REVEAL, S_CAGE, S_STORE_WAIT_ANY, S_STORE_OFF_ANY,
    S_VARIANT_NAME, S_LIMIT = S_VARIANT_NAME + 3, S_MISTAKES, S_RESUME, S_SETTINGS, S_FINISH, S_REDO, S_LEADERBOARD };
enum { MENU_MAX = 14, TOOLS = 6 };
enum { ROW_NONE, ROW_FINISH, ROW_REDO, ROW_TARGET = 303, REDO_KEY = 304 };
static const uint32_t PALETTE_LIGHT[7] = {0, 0xFFF1D854, 0xFF85DF99, 0xFF79D2FE, 0xFFFFB9CB, 0xFFFFC295, 0xFFC2B9FF};
static const uint32_t PALETTE_DARK[7] = {0, 0xFF524703, 0xFF085123, 0xFF004A6D, 0xFF712849, 0xFF703505, 0xFF49317A};
static const uint32_t THEME_LIGHT[THEMES][4] = {{0xFF1A73E8, 0xFFD2E3FC, 0xFFAECBFA, 0xFFEEF3FC}, {0xFF188038, 0xFFCEEAD6, 0xFFA8DAB5, 0xFFEEF7F0},
    {0xFF8430CE, 0xFFE9D2FD, 0xFFD7AEFB, 0xFFF6EEFC}, {0xFF00796B, 0xFFC8EBE7, 0xFF9ED9D1, 0xFFEDF7F6}, {0xFF8A4B14, 0xFFE3CC9C, 0xFFD4B47A, 0xFFEADCBD},
    {0xFF7FA6FF, 0xFF253559, 0xFF344B80, 0xFF17223B}, {0xFF5A6B1F, 0xFFCCD8AD, 0xFFB2C487, 0xFFDFE5CF}, {0xFFA53A6C, 0xFFEFC8D6, 0xFFE3A5BD, 0xFFF4DFE6}};
static const uint32_t THEME_DARK[THEMES][4] = {{0xFF8AB4F8, 0xFF2B3A55, 0xFF3B5A8A, 0xFF1E2430}, {0xFF81C995, 0xFF24402E, 0xFF2F5E3F, 0xFF1C2620},
    {0xFFC58AF9, 0xFF3A2B55, 0xFF553B8A, 0xFF241E30}, {0xFF6FD3C6, 0xFF1F4541, 0xFF2A615B, 0xFF1A2726}, {0xFF8A4B14, 0xFFE3CC9C, 0xFFD4B47A, 0xFFEADCBD},
    {0xFF7FA6FF, 0xFF253559, 0xFF344B80, 0xFF17223B}, {0xFF5A6B1F, 0xFFCCD8AD, 0xFFB2C487, 0xFFDFE5CF}, {0xFFA53A6C, 0xFFEFC8D6, 0xFFE3A5BD, 0xFFF4DFE6}};
static const uint32_t ACCENT_HC_LIGHT[THEMES] = {0xFF1353A7, 0xFF13662D, 0xFF6C27A9, 0xFF006358, 0xFF6B3609, 0xFFB9CCFF, 0xFF3F4C12, 0xFF7A2550};
static const uint32_t ACCENT_HC_DARK[THEMES] = {0xFFB9D2FB, 0xFF9ED5AD, 0xFFD4A7FA, 0xFF8FDDD3, 0xFF6B3609, 0xFFB9CCFF, 0xFF3F4C12, 0xFF7A2550};
static const uint32_t PALETTE_PAPER[7] = {0, 0xFFEAC95F, 0xFF96D197, 0xFF82C9FA, 0xFFFFA8C2, 0xFFFEB684, 0xFFC6B5FE};
static const uint32_t PALETTE_OLIVE[7] = {0, 0xFFE6CC63, 0xFF9FCF8F, 0xFF8CC6E6, 0xFFF2AEBB, 0xFFF5B98A, 0xFFC3B6EA};
static const uint32_t PALETTE_PINK[7] = {0, 0xFFECD06A, 0xFF9FD6A3, 0xFF8EC8F2, 0xFFF6A3BD, 0xFFFBB98F, 0xFFC9B4F5};
static const uint32_t PAPER_BG = 0xFFF3E9D2;
static const uint32_t FULL_BG[4] = {PAPER_BG, 0xFF101A2E, 0xFFE8ECDC, 0xFFF9E9EE};
static const float ENTERED_SHADE = 0.2f;
static const int VARIANT_ORDER[3] = {VARIANT_KIND_KILLER, VARIANT_KIND_DIAGONAL, VARIANT_KIND_MINI};
static NSString *const SUPPORTER_PRODUCT = @"com.baresudoku.supporter";
static NSString *const TIP_PRODUCTS[TIPS] = {@"com.baresudoku.tip.small", @"com.baresudoku.tip.medium", @"com.baresudoku.tip.large"};
static NSString *const TIP_HEARTS[TIPS] = {@"\u2665", @"\u2665\u2665", @"\u2665\u2665\u2665"};
static NSString *const ARCHIVE_FIRST = @"2025-01-01";
static const CGFloat SUPPORT_BUTTONS_TOP = 3.2;
static const CGFloat SUPPORT_PANEL_ROWS = SUPPORT_BUTTONS_TOP + 5.2;

static NSString *const EN[] = {@"Easy", @"Medium", @"Hard", @"Expert", @"Undo", @"Erase", @"Notes", @"Fill notes", @"Hint",
    @"New game", @"Show mistakes", @"On", @"Off", @"Cancel", @"Solved!", @"Preparing…", @"This digit is wrong",
    @"Only one candidate here: #", @"Only place for # in this row", @"Only place for # in this column",
    @"Only place for # in this box", @"Tap hint again to place it", @"Locked candidates", @"Pair or triple",
    @"X-Wing", @"Y-Wing", @"Swordfish", @"XYZ-Wing", @"Bare Sudoku", @"Restart", @"Row", @"Column", @"# left",
    @"Skyscraper", @"2-String Kite", @"W-Wing", @"Unique Rectangle",
    @"Naked Quad", @"Hidden Quad", @"Jellyfish", @"Finned X-Wing", @"Finned Swordfish", @"Finned Jellyfish",
    @"Empty Rectangle", @"Remote Pair", @"WXYZ-Wing", @"Unique Rectangle Type 2", @"Unique Rectangle Type 3",
    @"Unique Rectangle Type 4", @"Unique Rectangle Type 5", @"Unique Rectangle Type 6", @"Hidden Rectangle", @"BUG+1",
    @"X-Chain", @"XY-Chain", @"Continuous Nice Loop", @"AIC", @"Grouped AIC", @"Sue de Coq", @"ALS-XZ",
    @"ALS-XY-Wing", @"Death Blossom", @"ALS Chain",
    @"Nishio Forcing Chain", @"Cell Forcing Chain", @"Unit Forcing Chain", @"Dynamic Forcing Net",
    @"Nested Forcing Net", @"Sashimi X-Wing", @"Sashimi Swordfish", @"Sashimi Jellyfish", @"Master",
    @"Daily Sudoku", @"Share", @"Play Sudoku", @"Statistics", @"Solved", @"Best time", @"Average time", @"Daily streak",
    @"Explain", @"Show timer", @"Color", @"Corner", @"★ Rate Bare Sudoku", @"\u2665 Support Bare Sudoku", @"\u2665 Supporter",
    @"Bare Sudoku stays free, with no ads.", @"Supporters get Killer, Diagonal, Mini\u00a06\u00d76, themes and the daily archive.", @"Become a supporter",
    @"Tip", @"Restore purchases", @"Thank you for your support!", @"Waiting for the App Store\u2026", @"Purchase failed",
    @"App Store is not available", @"No purchases to restore", @"Theme", @"Blue", @"Green", @"Purple", @"Teal", @"Beige", @"Navy", @"Olive", @"Pink",
    @"\u2039 Previous day", @"Next day \u203a", @"Variants", @"Only place for # in this diagonal", @"This cell is #",
    @"Cage sum: #", @"Waiting for the store\u2026", @"The store is not available", @"Diagonal Sudoku", @"Killer Sudoku", @"Mini Sudoku 6\u00d76", @"Mistake limit", @"Mistakes", @"Continue", @"Settings", @"Finish", @"Redo", @"Leaderboard"};
enum { TEXT_TOTAL = sizeof(EN) / sizeof(EN[0]) };
static const unsigned char TEXT_SLOTS[] = {0, 1, 2, 3, S_UNDO, S_ERASE, S_NOTE, S_FILL, S_HINT, S_NEW, S_ERRORS, S_ON, S_OFF, S_CANCEL, S_SOLVED,
    S_PREPARING, S_WRONG, S_NAKED, S_ROW, S_COL, S_BOX, S_AGAIN, S_TECH, S_TECH + 1, S_RESTART, S_ROWLABEL, S_COLLABEL, S_LEFT,
    S_MASTER, S_DAILY, S_SHARE, S_PLAY, S_STATS, S_PLAYED, S_BEST, S_AVERAGE, S_STREAK, S_EXPLAIN, S_TIMER, S_COLOR, S_CORNER,
    S_RATE, S_THEME, S_THEME_NAME, S_THEME_NAME + 1, S_THEME_NAME + 2, S_THEME_NAME + 3, S_THEME_NAME + 4, S_LIMIT, S_MISTAKES, S_RESUME,
    S_SUPPORT, S_SUPPORTER, S_SUPPORT_FREE, S_SUPPORT_PERKS, S_BECOME, S_TIP, S_RESTORE, S_THANKS, S_STORE_WAIT, S_STORE_FAIL,
    S_STORE_OFF, S_NOTHING, S_PREV_DAY, S_NEXT_DAY, S_VARIANTS, S_DIAG, S_REVEAL, S_CAGE, S_STORE_WAIT_ANY, S_STORE_OFF_ANY,
    S_SETTINGS, S_THEME_NAME + 5, S_THEME_NAME + 6, S_THEME_NAME + 7, S_FINISH, S_REDO, S_LEADERBOARD};
_Static_assert(sizeof(TEXT_SLOTS) == TEXT_KEYS, "TEXT_SLOTS");
static NSString *localized[TEXT_TOTAL];
static NSString *const DIGITS[] = {@"", @"1", @"2", @"3", @"4", @"5", @"6", @"7", @"8", @"9"};

static Game game;
static Sudoku engine;
static Variant *variant;
static int menuKind = -1;
static int pendingLevel = -1;
static NSString *dailyDate = @"";
static BOOL dailyMenu;
static BOOL showTimer = YES;
static BOOL recorded;
static BOOL pricesFetched;
static BOOL supporter, tipped;
static int theme;
static NSString *dailyDay = @"";
static BOOL dailyArchive;
static BOOL ranked;
static NSString *const SITE = @"https://baresudoku.com/";
static NSString *const REVIEW_URL = @"https://apps.apple.com/app/id6817510508?action=write-review";

static int64_t nowMs(void) {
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

static void useVariant(Variant *next) {
    if (variant != next) free(variant);
    variant = next;
    game_set_shape(&game, next ? &next->shape : NULL);
}

static BOOL restoreVariant(NSUserDefaults *defaults) {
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

static void saveGame(void) {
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

static UIViewController *boardLogin;
static BOOL boardWanted;

static void showBoard(void) {
    [[GKAccessPoint shared] triggerAccessPointWithState:GKGameCenterViewControllerStateLeaderboards handler:^{}];
}

static void startBoard(void) {
    [GKLocalPlayer localPlayer].authenticateHandler = ^(UIViewController *login, NSError *error) {
        boardLogin = login;
        if (![GKLocalPlayer localPlayer].isAuthenticated || !boardWanted) return;
        boardWanted = NO;
        showBoard();
    };
}

static void postScore(int level, int seconds) {
    if (![GKLocalPlayer localPlayer].isAuthenticated || seconds <= 0) return;
    NSString *board = [NSString stringWithFormat:@"com.baresudoku.level%d", level + 1];
    [GKLeaderboard submitScore:seconds context:0 player:[GKLocalPlayer localPlayer] leaderboardIDs:@[board] completionHandler:^(NSError *error) {
        if (error) NSLog(@"[board:post] %@", error.localizedDescription);
    }];
}

static NSString *halves[SUDOKU_LEVELS];

static BOOL playingHalf(void) {
    return game.active && !game_over(&game) && !variant && dailyDate.length == 0;
}

static BOOL hasHalf(int level) {
    return halves[level] != nil || (playingHalf() && game.level == level);
}

static void putHalf(int level, NSString *half) {
    halves[level] = half;
    NSString *key = [NSString stringWithFormat:@"g%d", level];
    if (half) [[NSUserDefaults standardUserDefaults] setObject:half forKey:key];
    else [[NSUserDefaults standardUserDefaults] removeObjectForKey:key];
}

static void stashHalf(void) {
    if (!playingHalf()) return;
    char *encoded = game_encode(&game, nowMs());
    putHalf(game.level, [NSString stringWithUTF8String:encoded]);
    free(encoded);
}

static void loadHalves(NSUserDefaults *defaults) {
    for (int level = 0; level < SUDOKU_LEVELS; level++) {
        NSString *half = [defaults stringForKey:[NSString stringWithFormat:@"g%d", level]];
        halves[level] = half && game_half(half.UTF8String, level) && !(playingHalf() && game.level == level) ? half : nil;
    }
}

static NSString *dateKey(NSDate *date) {
    NSDateComponents *c = [[NSCalendar currentCalendar] components:NSCalendarUnitYear | NSCalendarUnitMonth | NSCalendarUnitDay fromDate:date];
    return [NSString stringWithFormat:@"%04ld-%02ld-%02ld", (long)c.year, (long)c.month, (long)c.day];
}

static NSString *todayKey(void) {
    return dateKey([NSDate date]);
}

static NSDate *dateOf(NSString *day) {
    NSDateComponents *c = [NSDateComponents new];
    c.year = [day substringWithRange:NSMakeRange(0, 4)].integerValue;
    c.month = [day substringWithRange:NSMakeRange(5, 2)].integerValue;
    c.day = [day substringWithRange:NSMakeRange(8, 2)].integerValue;
    return [[NSCalendar currentCalendar] dateFromComponents:c];
}

static NSString *shiftDay(NSString *day, int days) {
    return dateKey([[NSCalendar currentCalendar] dateByAddingUnit:NSCalendarUnitDay value:days toDate:dateOf(day) options:0]);
}

static int dailySeed(NSString *day, int level) {
    int ymd = (int)[day substringWithRange:NSMakeRange(0, 4)].integerValue * 10000 + (int)[day substringWithRange:NSMakeRange(5, 2)].integerValue * 100 + (int)[day substringWithRange:NSMakeRange(8, 2)].integerValue;
    return ymd * 8 + level + 1;
}

static void loadStats(int *a) {
    NSArray *parts = [([[NSUserDefaults standardUserDefaults] stringForKey:@"st"] ?: @"") componentsSeparatedByString:@","];
    for (int i = 0; i < SUDOKU_LEVELS * 4; i++) a[i] = i < (int)parts.count ? MAX(0, [parts[i] intValue]) : 0;
}

static void storeStats(const int *a) {
    NSMutableArray *parts = [NSMutableArray array];
    for (int i = 0; i < SUDOKU_LEVELS * 4; i++) [parts addObject:@(a[i]).stringValue];
    [[NSUserDefaults standardUserDefaults] setObject:[parts componentsJoinedByString:@","] forKey:@"st"];
}

static void recordStart(int level) {
    int a[SUDOKU_LEVELS * 4];
    loadStats(a);
    a[level * 4]++;
    storeStats(a);
}

static NSMutableArray *dayLog(NSString *key) {
    NSMutableArray *days = [NSMutableArray array];
    for (NSString *day in [([[NSUserDefaults standardUserDefaults] stringForKey:key] ?: @"") componentsSeparatedByString:@";"]) if (day.length == 10) [days addObject:day];
    return days;
}

static void logDay(NSString *key, NSString *day) {
    NSMutableArray *days = dayLog(key);
    if ([days containsObject:day]) return;
    [days addObject:day];
    [days sortUsingSelector:@selector(compare:)];
    while (days.count > 800) [days removeObjectAtIndex:0];
    [[NSUserDefaults standardUserDefaults] setObject:[days componentsJoinedByString:@";"] forKey:key];
}

static BOOL daySolved(NSString *day) {
    return [dayLog(@"dl") containsObject:day] || [dayLog(@"dx") containsObject:day];
}

static void recordSolved(int level, int seconds, NSString *day, BOOL archive) {
    int a[SUDOKU_LEVELS * 4];
    loadStats(a);
    a[level * 4 + 1]++;
    a[level * 4 + 2] += seconds;
    if (a[level * 4 + 3] == 0 || seconds < a[level * 4 + 3]) a[level * 4 + 3] = seconds;
    storeStats(a);
    if (day.length) logDay(archive ? @"dx" : @"dl", day);
}

static const int PRICE_FETCH_CELLS_LEFT = 10;

static int cellsLeft(void) {
    int left = 0;
    for (int i = 0; i < game.size; i++) if (!game.value[i]) left++;
    return left;
}

static const int REVIEW_EVERY = 2;

static BOOL reviewDue(int solvedTotal) {
    NSUserDefaults *defaults = [NSUserDefaults standardUserDefaults];
    int asked = (int)[defaults integerForKey:@"rv"];
    if (solvedTotal < REVIEW_EVERY || solvedTotal - asked < REVIEW_EVERY) return NO;
    [defaults setInteger:solvedTotal forKey:@"rv"];
    return YES;
}

static int dailyStreak(void) {
    NSArray *days = dayLog(@"dl");
    NSCalendar *calendar = [NSCalendar currentCalendar];
    NSDate *date = [NSDate date];
    if (![days containsObject:dateKey(date)]) date = [calendar dateByAddingUnit:NSCalendarUnitDay value:-1 toDate:date options:0];
    int n = 0;
    while ([days containsObject:dateKey(date)]) {
        n++;
        date = [calendar dateByAddingUnit:NSCalendarUnitDay value:-1 toDate:date options:0];
    }
    return n;
}

static NSString *digitString(const int *values) {
    char buf[82];
    for (int i = 0; i < 81; i++) buf[i] = (char)('0' + values[i]);
    buf[81] = 0;
    return [NSString stringWithUTF8String:buf];
}

static UIColor *rgb(uint32_t argb) {
    return [UIColor colorWithRed:((argb >> 16) & 255) / 255.0 green:((argb >> 8) & 255) / 255.0 blue:(argb & 255) / 255.0 alpha:(argb >> 24) / 255.0];
}

static UIFont *fontOf(CGFloat size, int style) {
    if (style == 2) return [UIFont monospacedDigitSystemFontOfSize:size weight:UIFontWeightRegular];
    return [UIFont systemFontOfSize:size weight:style == 1 ? UIFontWeightBold : style == 3 ? UIFontWeightSemibold : UIFontWeightRegular];
}

static uint32_t shadeToward(uint32_t color, uint32_t target, float amount) {
    uint32_t out = 0xFF000000;
    for (int shift = 0; shift <= 16; shift += 8) {
        float from = (color >> shift) & 255, to = (target >> shift) & 255;
        out |= (uint32_t)lroundf(from + (to - from) * amount) << shift;
    }
    return out;
}

static CGFloat textWidth(NSString *s, CGFloat size, int style) {
    return [s sizeWithAttributes:@{NSFontAttributeName: fontOf(size, style)}].width;
}

static CGFloat fit(NSString *s, CGFloat size, CGFloat maxWidth) {
    CGFloat w = textWidth(s, size, 0);
    return w > maxWidth ? size * maxWidth / w : size;
}

static void drawText(NSString *s, CGFloat cx, CGFloat cy, CGFloat size, UIColor *color, int style) {
    NSDictionary *attrs = @{NSFontAttributeName: fontOf(size, style), NSForegroundColorAttributeName: color};
    CGSize sz = [s sizeWithAttributes:attrs];
    [s drawAtPoint:CGPointMake(cx - sz.width / 2, cy - sz.height / 2) withAttributes:attrs];
}

static void fillRect(CGFloat l, CGFloat t, CGFloat r, CGFloat b, UIColor *color, CGFloat radius) {
    [color setFill];
    CGRect rect = CGRectMake(l, t, r - l, b - t);
    if (radius > 0) [[UIBezierPath bezierPathWithRoundedRect:rect cornerRadius:radius] fill];
    else UIRectFill(rect);
}

static NSArray *wrapInTwo(NSString *s, CGFloat size, int style, CGFloat maxWidth) {
    if (textWidth(s, size, style) <= maxWidth) return @[s];
    NSUInteger middle = s.length / 2, best = NSNotFound;
    for (NSUInteger i = 0; i < s.length; i++) {
        if ([s characterAtIndex:i] != ' ') continue;
        if (best == NSNotFound || labs((long)i - (long)middle) < labs((long)best - (long)middle)) best = i;
    }
    if (best == NSNotFound) return @[s];
    return @[[s substringToIndex:best], [s substringFromIndex:best + 1]];
}

static void strokeSetup(CGContextRef c, UIColor *color, CGFloat width) {
    CGContextSetStrokeColorWithColor(c, color.CGColor);
    CGContextSetLineWidth(c, width);
    CGContextSetLineCap(c, kCGLineCapRound);
    CGContextSetLineJoin(c, kCGLineJoinRound);
}

enum { G_NONE = -1, G_HEART, G_PLUS, G_PLAY, G_CHART, G_CALENDAR, G_GEAR, G_BACK, G_SHARE, G_CLOSE, G_TROPHY, G_STAR, G_EYE, G_CLOCK, G_RESTORE };

static const float GLYPH_PATHS[] = {
    0, 0, 0.56f, 2, -0.16f, 0.44f, -0.62f, 0.14f, -0.62f, -0.2f, 2, -0.62f, -0.44f, -0.44f, -0.58f, -0.26f, -0.58f, 2, -0.13f, -0.58f, -0.03f, -0.5f, 0, -0.4f, 2, 0.03f, -0.5f, 0.13f, -0.58f, 0.26f, -0.58f, 2, 0.44f, -0.58f, 0.62f, -0.44f, 0.62f, -0.2f, 2, 0.62f, 0.14f, 0.16f, 0.44f, 0, 0.56f, 3,
    0, 0, -0.58f, 1, 0, 0.58f, 0, -0.58f, 0, 1, 0.58f, 0,
    0, -0.32f, -0.56f, 1, 0.56f, 0, 1, -0.32f, 0.56f, 3,
    0, -0.62f, 0.6f, 1, 0.62f, 0.6f, 0, -0.36f, 0.36f, 1, -0.36f, 0.06f, 0, 0, 0.36f, 1, 0, -0.56f, 0, 0.36f, 0.36f, 1, 0.36f, -0.22f,
    0, -0.58f, -0.42f, 1, 0.58f, -0.42f, 1, 0.58f, 0.6f, 1, -0.58f, 0.6f, 3, 0, -0.58f, -0.1f, 1, 0.58f, -0.1f, 0, -0.28f, -0.64f, 1, -0.28f, -0.3f, 0, 0.28f, -0.64f, 1, 0.28f, -0.3f, 5, 0.24f, 0.27f, 0.1f,
    0, 0.425f, -0.114f, 1, 0.622f, -0.099f, 1, 0.622f, 0.099f, 1, 0.425f, 0.114f, 1, 0.381f, 0.22f, 1, 0.51f, 0.37f, 1, 0.37f, 0.51f, 1, 0.22f, 0.381f, 1, 0.114f, 0.425f, 1, 0.099f, 0.622f, 1, -0.099f, 0.622f, 1, -0.114f, 0.425f, 1, -0.22f, 0.381f, 1, -0.37f, 0.51f, 1, -0.51f, 0.37f, 1, -0.381f, 0.22f, 1, -0.425f, 0.114f, 1, -0.622f, 0.099f, 1, -0.622f, -0.099f, 1, -0.425f, -0.114f, 1, -0.381f, -0.22f, 1, -0.51f, -0.37f, 1, -0.37f, -0.51f, 1, -0.22f, -0.381f, 1, -0.114f, -0.425f, 1, -0.099f, -0.622f, 1, 0.099f, -0.622f, 1, 0.114f, -0.425f, 1, 0.22f, -0.381f, 1, 0.37f, -0.51f, 1, 0.51f, -0.37f, 1, 0.381f, -0.22f, 3, 4, 0, 0, 0.17f,
    0, 0.2f, -0.52f, 1, -0.32f, 0, 1, 0.2f, 0.52f,
    0, -0.24f, -0.16f, 1, -0.5f, -0.16f, 1, -0.5f, 0.62f, 1, 0.5f, 0.62f, 1, 0.5f, -0.16f, 1, 0.24f, -0.16f, 0, 0, 0.22f, 1, 0, -0.64f, 0, -0.25f, -0.4f, 1, 0, -0.64f, 1, 0.25f, -0.4f,
    0, -0.46f, -0.46f, 1, 0.46f, 0.46f, 0, 0.46f, -0.46f, 1, -0.46f, 0.46f,
    0, -0.38f, -0.58f, 1, 0.38f, -0.58f, 1, 0.38f, -0.2f, 2, 0.38f, 0.05f, 0.2f, 0.2f, 0, 0.2f, 2, -0.2f, 0.2f, -0.38f, 0.05f, -0.38f, -0.2f, 3, 0, 0.38f, -0.46f, 1, 0.6f, -0.46f, 1, 0.6f, -0.32f, 2, 0.6f, -0.16f, 0.5f, -0.07f, 0.37f, -0.06f, 0, -0.38f, -0.46f, 1, -0.6f, -0.46f, 1, -0.6f, -0.32f, 2, -0.6f, -0.16f, -0.5f, -0.07f, -0.37f, -0.06f, 0, 0, 0.2f, 1, 0, 0.6f, 0, -0.3f, 0.6f, 1, 0.3f, 0.6f,
    0, 0, -0.6f, 1, 0.165f, -0.167f, 1, 0.628f, -0.144f, 1, 0.266f, 0.147f, 1, 0.388f, 0.594f, 1, 0, 0.34f, 1, -0.388f, 0.594f, 1, -0.266f, 0.147f, 1, -0.628f, -0.144f, 1, -0.165f, -0.167f, 3,
    0, -0.64f, 0, 2, -0.38f, -0.44f, 0.38f, -0.44f, 0.64f, 0, 2, 0.38f, 0.44f, -0.38f, 0.44f, -0.64f, 0, 3, 4, 0, 0, 0.18f,
    4, 0, 0.07f, 0.52f, 0, -0.16f, -0.62f, 1, 0.16f, -0.62f, 0, 0, -0.62f, 1, 0, -0.45f, 0, 0, 0.07f, 1, 0.2f, -0.13f,
    0, 0.45f, -0.21f, 2, 0.555f, -0.028f, 0.541f, 0.2f, 0.413f, 0.367f, 2, 0.285f, 0.533f, 0.069f, 0.607f, -0.135f, 0.552f, 2, -0.338f, 0.498f, -0.488f, 0.326f, -0.516f, 0.118f, 2, -0.543f, -0.091f, -0.442f, -0.295f, -0.26f, -0.4f, 0, 0.398f, 0.085f, 1, 0.45f, -0.21f, 1, 0.732f, -0.107f
};
static const int GLYPH_START[] = {0, 46, 58, 68, 92, 127, 228, 237, 270, 282, 350, 381, 403, 425, 465};

static void drawGlyph(int kind, CGFloat cx, CGFloat cy, CGFloat s, UIColor *color) {
    CGContextRef c = UIGraphicsGetCurrentContext();
    strokeSetup(c, color, s * 0.18);
    CGContextSetFillColorWithColor(c, color.CGColor);
    const float *v = GLYPH_PATHS + GLYPH_START[kind], *end = GLYPH_PATHS + GLYPH_START[kind + 1];
    while (v < end) {
        int op = (int)*v++;
        if (op == 0) CGContextMoveToPoint(c, cx + v[0] * s, cy + v[1] * s);
        else if (op == 1) CGContextAddLineToPoint(c, cx + v[0] * s, cy + v[1] * s);
        else if (op == 2) CGContextAddCurveToPoint(c, cx + v[0] * s, cy + v[1] * s, cx + v[2] * s, cy + v[3] * s, cx + v[4] * s, cy + v[5] * s);
        else if (op == 3) CGContextClosePath(c);
        else if (op == 4) CGContextAddEllipseInRect(c, CGRectMake(cx + (v[0] - v[2]) * s, cy + (v[1] - v[2]) * s, v[2] * 2 * s, v[2] * 2 * s));
        else {
            CGContextStrokePath(c);
            CGContextFillEllipseInRect(c, CGRectMake(cx + (v[0] - v[2]) * s, cy + (v[1] - v[2]) * s, v[2] * 2 * s, v[2] * 2 * s));
        }
        v += op == 2 ? 6 : op >= 4 ? 3 : op == 3 ? 0 : 2;
    }
    CGContextStrokePath(c);
}

static NSString *glyphless(NSString *label, int glyph) {
    NSString *mark = glyph == G_HEART ? @"\u2665 " : glyph == G_STAR ? @"\u2605 " : nil;
    return mark && [label hasPrefix:mark] ? [label substringFromIndex:mark.length] : label;
}

static void drawLabel(NSString *label, int glyph, CGRect r, CGFloat size, UIColor *color, int style) {
    CGFloat maxWidth = r.size.width * 0.9, cy = CGRectGetMidY(r);
    if (glyph != G_NONE) {
        NSString *bare = glyphless(label, glyph);
        CGFloat font = fit(bare, size, maxWidth), width = textWidth(bare, font, style);
        CGFloat s = font * 0.62, gap = font * 0.42, room = s * 1.3 + gap;
        CGFloat spare = maxWidth - width;
        if (spare < room && spare >= room * 0.6) {
            s *= spare / room;
            gap *= spare / room;
            room = spare;
        }
        if (spare >= room) {
            CGFloat left = CGRectGetMidX(r) - (width + room) / 2;
            drawGlyph(glyph, left + s * 0.65, cy, s, color);
            drawText(bare, left + room + width / 2, cy, font, color, style);
            return;
        }
    }
    drawText(label, CGRectGetMidX(r), cy, fit(label, size, maxWidth), color, style);
}

@interface BoardView : UIView {
    NSString *const *text;
    NSString *langCode;
    BOOL dark, highContrast;
    int forcedStyle, menuPage;
    UIColor *cBg, *cLine, *cThick, *cGiven, *cEntered, *cWrong, *cNote, *cUnit, *cSame, *cSelected, *cKey, *cKeyText, *cMuted, *cPanel, *cDim, *cAccent, *cCorner, *cDiag;
    UIColor *palette[7];
    CGFloat insetL, insetT, insetR, insetB;
    BOOL landscape;
    CGFloat boardX, boardY, boardSize, cell;
    CGFloat topX, topY, topW, topH;
    CGFloat msgX, msgY, msgW, msgH;
    CGFloat toolX[TOOLS], toolY, toolW, toolH, toolInset;
    CGFloat keyX[9], keyY[9], keyW, keyH;
    CGFloat keyDigit, keyCount, keySlopTop, keySlopBottom, keySlopSide, keyInset;
    BOOL menuOpen, wasGenerating, statsOpen, idle, colorMode, variantsOpen;
    int layoutN;
    int downTarget;
    NSTimer *timer;
    CGFloat menuX, menuW, menuTop, menuRowH, menuTitleH;
    int menuRows;
    int menuItems[MENU_MAX][THEMES + 1], menuItemCount[MENU_MAX];
    CGFloat statsX, statsW, statsTop, statsRowH;
    int statsLines;
    BOOL supportOpen;
    CGFloat supportX, supportW, supportTop, supportRowH;
    int cursor, menuCursor, supportCursor;
    NSMutableDictionary *axElements;
    NSString *axLastMessage;
#ifdef SELFTEST
    int demoDigit;
#endif
}
- (BOOL)handlePress:(UIPress *)press;
- (void)activateTarget:(int)t;
- (void)shown;
- (void)hidden;
- (void)focusChanged:(BOOL)focused;
- (void)storeChanged;
@end

static BoardView *current;

@interface SupporterTransactions : NSObject
+ (void)observe:(NSString *)product changed:(void (^)(BOOL))changed;
@end

@interface Store : NSObject <SKProductsRequestDelegate, SKPaymentTransactionObserver>
@end

static Store *store;
static NSMutableDictionary<NSString *, SKProduct *> *products;
static SKProductsRequest *productsRequest;
static BOOL productsAsked;
static int storeStatus;

static void setSupporter(BOOL active) {
    supporter = active;
    [[NSUserDefaults standardUserDefaults] setBool:active forKey:@"sp"];
    if (!active && storeStatus == S_THANKS) storeStatus = 0;
}

static void rememberTip(void) {
    tipped = YES;
    [[NSUserDefaults standardUserDefaults] setBool:YES forKey:@"tp"];
}

@implementation Store
- (void)load {
    if (productsRequest || products.count > 0) return;
    productsAsked = YES;
    NSMutableSet *ids = [NSMutableSet setWithObject:SUPPORTER_PRODUCT];
    for (int i = 0; i < TIPS; i++) [ids addObject:TIP_PRODUCTS[i]];
    productsRequest = [[SKProductsRequest alloc] initWithProductIdentifiers:ids];
    productsRequest.delegate = self;
    [productsRequest start];
}

- (void)productsRequest:(SKProductsRequest *)request didReceiveResponse:(SKProductsResponse *)response {
    dispatch_async(dispatch_get_main_queue(), ^{
        for (SKProduct *product in response.products) products[product.productIdentifier] = product;
        productsRequest = nil;
        [current storeChanged];
    });
}

- (void)request:(SKRequest *)request didFailWithError:(NSError *)error {
    dispatch_async(dispatch_get_main_queue(), ^{
        productsRequest = nil;
        [current storeChanged];
    });
}

- (void)buy:(NSString *)identifier {
    SKProduct *product = products[identifier];
    if (!product || ![SKPaymentQueue canMakePayments]) {
        storeStatus = S_STORE_OFF;
        [self load];
    } else {
        storeStatus = S_STORE_WAIT;
        [[SKPaymentQueue defaultQueue] addPayment:[SKPayment paymentWithProduct:product]];
    }
    [current storeChanged];
}

- (void)restore {
    storeStatus = S_STORE_WAIT;
    [[SKPaymentQueue defaultQueue] restoreCompletedTransactions];
    [current storeChanged];
}

- (void)paymentQueue:(SKPaymentQueue *)queue updatedTransactions:(NSArray<SKPaymentTransaction *> *)transactions {
    for (SKPaymentTransaction *transaction in transactions) {
        SKPaymentTransactionState state = transaction.transactionState;
        if (state == SKPaymentTransactionStatePurchased || state == SKPaymentTransactionStateRestored) {
            if ([transaction.payment.productIdentifier isEqualToString:SUPPORTER_PRODUCT]) setSupporter(YES);
            else rememberTip();
            storeStatus = S_THANKS;
            [queue finishTransaction:transaction];
        } else if (state == SKPaymentTransactionStateFailed) {
            storeStatus = transaction.error.code == SKErrorPaymentCancelled ? 0 : S_STORE_FAIL;
            [queue finishTransaction:transaction];
        } else if (state == SKPaymentTransactionStateDeferred) {
            storeStatus = S_STORE_WAIT;
        }
    }
    [current storeChanged];
}

- (void)paymentQueue:(SKPaymentQueue *)queue didRevokeEntitlementsForProductIdentifiers:(NSArray<NSString *> *)identifiers {
    if (![identifiers containsObject:SUPPORTER_PRODUCT]) return;
    setSupporter(NO);
    [current storeChanged];
}

- (void)paymentQueueRestoreCompletedTransactionsFinished:(SKPaymentQueue *)queue {
    if (storeStatus == S_STORE_WAIT) storeStatus = supporter ? S_THANKS : S_NOTHING;
    [current storeChanged];
}

- (void)paymentQueue:(SKPaymentQueue *)queue restoreCompletedTransactionsFailedWithError:(NSError *)error {
    storeStatus = error.code == SKErrorPaymentCancelled ? 0 : S_STORE_FAIL;
    [current storeChanged];
}
@end

static NSString *priceOf(NSString *identifier) {
    SKProduct *product = products[identifier];
    if (!product) return nil;
    NSNumberFormatter *formatter = [NSNumberFormatter new];
    formatter.numberStyle = NSNumberFormatterCurrencyStyle;
    formatter.locale = product.priceLocale;
    return [formatter stringFromNumber:product.price];
}

@interface BoardElement : UIAccessibilityElement
@property (nonatomic) int target;
@end

@implementation BoardElement
- (BOOL)accessibilityActivate {
    [(BoardView *)self.accessibilityContainer activateTarget:self.target];
    return YES;
}
@end

static NSString *languageCode(NSString *tag) {
    NSLocale *locale = [NSLocale localeWithLocaleIdentifier:tag];
    NSString *language = locale.languageCode ?: @"";
    NSString *script = locale.scriptCode;
    if ([language isEqualToString:@"zh"]) {
        BOOL traditional = script ? [script isEqualToString:@"Hant"] : [@[@"TW", @"HK", @"MO"] containsObject:locale.countryCode ?: @""];
        return traditional ? @"zh-Hant" : @"zh-Hans";
    }
    if ([language isEqualToString:@"az"] && [script isEqualToString:@"Arab"]) return @"azb";
    if ([language isEqualToString:@"fil"]) return @"tl";
    if ([language isEqualToString:@"no"] || [language isEqualToString:@"nn"]) return @"nb";
    if ([language isEqualToString:@"iw"]) return @"he";
    if ([language isEqualToString:@"in"]) return @"id";
    return language;
}

static NSString *loadTexts(void) {
    for (int i = 0; i < TEXT_TOTAL; i++) localized[i] = EN[i];
    NSData *packed = [NSData dataWithBytesNoCopy:(void *)TEXT_PACK length:sizeof(TEXT_PACK) freeWhenDone:NO];
    NSData *raw = [packed decompressedDataUsingAlgorithm:NSDataCompressionAlgorithmZlib error:nil];
    if (raw.length != TEXT_RAW) return nil;
    const char *bytes = raw.bytes;
    for (NSString *tag in [NSLocale preferredLanguages]) {
        NSString *code = languageCode(tag);
        if ([code isEqualToString:@"en"]) return nil;
        NSData *head = [[NSString stringWithFormat:@"\x1e%@\n", code] dataUsingEncoding:NSUTF8StringEncoding];
        NSRange found = [raw rangeOfData:head options:0 range:NSMakeRange(0, raw.length)];
        if (found.location == NSNotFound) continue;
        NSUInteger at = NSMaxRange(found);
        for (int key = 0; key < TEXT_KEYS; key++) {
            NSUInteger end = at;
            while (end < raw.length && bytes[end] != '\n') end++;
            NSString *value = [[NSString alloc] initWithBytes:bytes + at length:end - at encoding:NSUTF8StringEncoding];
            if (value.length) localized[TEXT_SLOTS[key]] = value;
            at = end + 1;
        }
        return code;
    }
    return nil;
}

@implementation BoardView

- (instancetype)initWithFrame:(CGRect)frame {
    self = [super initWithFrame:frame];
    text = localized;
    langCode = loadTexts();
    downTarget = -1;
    cursor = 40;
    menuOpen = !game.active && pendingLevel < 0;
    wasGenerating = pendingLevel >= 0;
    awake_input(nowMs());
    self.contentMode = UIViewContentModeRedraw;
#if !TARGET_OS_TV
    self.multipleTouchEnabled = NO;
#endif
    [self applyTheme];
#if TARGET_OS_TV
    UISwipeGestureRecognizerDirection directions[] = {UISwipeGestureRecognizerDirectionUp, UISwipeGestureRecognizerDirectionDown, UISwipeGestureRecognizerDirectionLeft, UISwipeGestureRecognizerDirectionRight};
    for (int i = 0; i < 4; i++) {
        UISwipeGestureRecognizer *swipe = [[UISwipeGestureRecognizer alloc] initWithTarget:self action:@selector(swipe:)];
        swipe.direction = directions[i];
        [self addGestureRecognizer:swipe];
    }
#endif
    return self;
}

static BOOL themeOpen(int k) {
    return supporter || k == 0 || k == PAPER;
}

static int activeTheme(void) {
    return themeOpen(theme) ? theme : 0;
}

- (void)applyTheme {
    int active = activeTheme();
    BOOL paper = active == PAPER;
    int forced = active == NAVY ? 2 : active >= PAPER ? 1 : 0;
    if (forced != forcedStyle && self.window) {
        forcedStyle = forced;
        self.window.overrideUserInterfaceStyle = forced == 2 ? UIUserInterfaceStyleDark : forced == 1 ? UIUserInterfaceStyleLight : UIUserInterfaceStyleUnspecified;
    }
    dark = active == NAVY || (active < PAPER && self.traitCollection.userInterfaceStyle == UIUserInterfaceStyleDark);
    if (dark) {
        cBg = rgb(0xFF121212); cLine = rgb(0xFF3A3A3A); cThick = rgb(0xFFB0B0B0); cGiven = rgb(0xFFF0F0F0);
        cWrong = rgb(0xFFF28B82); cNote = rgb(0xFFA0A0A0); cKey = rgb(0xFF1F1F1F); cKeyText = rgb(0xFFF0F0F0);
        cMuted = rgb(0xFF707070); cPanel = rgb(0xFF1F1F1F); cDim = rgb(0x99000000); cCorner = rgb(0xFFFFAB70); cDiag = rgb(0xFF211D2B);
    } else {
        cBg = rgb(0xFFFFFFFF); cLine = rgb(0xFFD0D0D0); cThick = rgb(0xFF303030); cGiven = rgb(0xFF202124);
        cWrong = rgb(0xFFD93025); cNote = rgb(0xFF5F6368); cKey = rgb(0xFFF1F3F4); cKeyText = rgb(0xFF202124);
        cMuted = rgb(0xFF9AA0A6); cPanel = rgb(0xFFFFFFFF); cDim = rgb(0x66000000); cCorner = rgb(0xFFC2410C); cDiag = rgb(0xFFF3F0FB);
    }
    if (paper) {
        cBg = rgb(PAPER_BG); cLine = rgb(0xFFCDBC99); cThick = rgb(0xFF3E3426); cGiven = rgb(0xFF2A2219);
        cWrong = rgb(0xFFB3261E); cNote = rgb(0xFF6A5D4D); cKey = rgb(0xFFE8DCC0); cKeyText = rgb(0xFF2A2219);
        cMuted = rgb(0xFF9C8E76); cPanel = rgb(0xFFF8F1E2); cCorner = rgb(0xFFA33B0A); cDiag = rgb(0xFFECE0C4);
    } else if (active == NAVY) {
        cBg = rgb(FULL_BG[1]); cLine = rgb(0xFF2A3756); cThick = rgb(0xFFC3CCE0); cGiven = cKeyText = rgb(0xFFE8EDF7);
        cWrong = rgb(0xFFFF8A80); cNote = cMuted = rgb(0xFF97A3BB); cKey = cPanel = rgb(0xFF1B2741); cDiag = rgb(0xFF1E2A47);
    } else if (active == OLIVE) {
        cBg = rgb(FULL_BG[2]); cLine = rgb(0xFFBCC6A6); cThick = rgb(0xFF2F3826); cGiven = cKeyText = rgb(0xFF1F2617);
        cWrong = rgb(0xFFB3261E); cNote = rgb(0xFF5C6650); cKey = rgb(0xFFDBE1CB); cMuted = rgb(0xFF8A937C);
        cPanel = rgb(0xFFF2F5EA); cCorner = rgb(0xFF9A3A0A); cDiag = rgb(0xFFDDE3CB);
    } else if (active == PINK) {
        cBg = rgb(FULL_BG[3]); cLine = rgb(0xFFE0BCCB); cThick = rgb(0xFF3F2A33); cGiven = cKeyText = rgb(0xFF2D1C23);
        cWrong = rgb(0xFFC62828); cNote = rgb(0xFF765A65); cKey = rgb(0xFFF1D9E1); cMuted = rgb(0xFFA38893);
        cPanel = rgb(0xFFFDF3F6); cCorner = rgb(0xFFA33B0A); cDiag = rgb(0xFFF3DCE4);
    }
    int toneIndex = active;
    const uint32_t *tone = dark ? THEME_DARK[toneIndex] : THEME_LIGHT[toneIndex];
    cAccent = rgb(tone[0]);
    cEntered = rgb(shadeToward(tone[0], dark ? 0xFFFFFFFF : 0xFF000000, ENTERED_SHADE));
    highContrast = self.traitCollection.accessibilityContrast == UIAccessibilityContrastHigh;
    if (highContrast && dark) {
        cLine = rgb(0xFF636363); cThick = rgb(0xFFE0E0E0); cGiven = cKeyText = rgb(0xFFFFFFFF);
        cWrong = rgb(0xFFF8C4BF); cNote = rgb(0xFFD0D0D0); cMuted = rgb(0xFFB2B2B2); cCorner = rgb(0xFFFFC49B);
        cEntered = cAccent = rgb(ACCENT_HC_DARK[toneIndex]);
    } else if (highContrast) {
        cLine = rgb(0xFF929292); cThick = rgb(0xFF000000); cGiven = cKeyText = rgb(0xFF000000);
        cWrong = rgb(0xFF942119); cNote = rgb(0xFF4B4E52); cMuted = rgb(0xFF5B5E62); cCorner = rgb(0xFF8A2E09);
        cEntered = cAccent = rgb(ACCENT_HC_LIGHT[toneIndex]);
    }
    cSame = rgb(tone[1]);
    cSelected = rgb(tone[2]);
    cUnit = rgb(tone[3]);
    for (int k = 1; k <= GAME_COLORS; k++) palette[k] = rgb(dark ? PALETTE_DARK[k] : paper ? PALETTE_PAPER[k] : active == OLIVE ? PALETTE_OLIVE[k] : active == PINK ? PALETTE_PINK[k] : PALETTE_LIGHT[k]);
    self.backgroundColor = cBg;
}

- (void)didMoveToWindow {
    [super didMoveToWindow];
    [self applyTheme];
    [self setNeedsDisplay];
}

- (void)traitCollectionDidChange:(UITraitCollection *)previous {
    [super traitCollectionDidChange:previous];
    [self applyTheme];
    [self setNeedsDisplay];
}

- (void)safeAreaInsetsDidChange {
    [self setNeedsLayout];
}

- (void)layoutSubviews {
    [super layoutSubviews];
    UIEdgeInsets safe = self.safeAreaInsets;
    insetL = safe.left;
    insetT = safe.top;
    insetR = safe.right;
    insetB = safe.bottom;
    [self layoutWidth:self.bounds.size.width height:self.bounds.size.height];
    [self setNeedsDisplay];
}

- (void)syncLayout {
    if (layoutN != game.n) [self layoutWidth:self.bounds.size.width height:self.bounds.size.height];
    if (cursor < 100 && cursor >= game.size) cursor = game.size / 2;
    if (cursor >= 100 + game.n && cursor < 109) cursor = 99 + game.n;
    if (cursor == ROW_TARGET && [self rowAction] == ROW_NONE) cursor = 200;
}

- (int)rowAction {
    if (!game.active || game_over(&game) || pendingLevel >= 0 || game_hint_active(&game)) return ROW_NONE;
    if (game_finishable(&game)) return ROW_FINISH;
    return game_can_redo(&game) ? ROW_REDO : ROW_NONE;
}

- (NSString *)rowLabel {
    int row = [self rowAction];
    return row == ROW_FINISH ? text[S_FINISH] : row == ROW_REDO ? text[S_REDO] : nil;
}

- (CGRect)rowRect {
    NSString *label = [self rowLabel];
    if (!label) return CGRectZero;
    CGFloat h = msgH * 0.74;
    CGFloat size = fit(label, msgH * 0.36, msgW * 0.7);
    CGFloat w = MIN(msgW, textWidth(label, size, 3) + h * 1.4);
    return CGRectMake(msgX + (msgW - w) / 2, msgY + (msgH - h) / 2, w, h);
}

- (void)layoutWidth:(CGFloat)w height:(CGFloat)h {
    int n = game.n;
    layoutN = n;
    CGFloat left = insetL;
    CGFloat top = insetT;
    CGFloat cw = w - insetL - insetR;
    CGFloat ch = h - insetT - insetB;
    if (cw <= 0 || ch <= 0) return;
    CGFloat pad = MIN(cw, ch) * 0.03;
    landscape = cw > ch;
    if (landscape) {
        boardSize = MIN(ch - 2 * pad, cw * 0.55);
        boardX = left + pad;
        boardY = top + (ch - boardSize) / 2;
        CGFloat px = boardX + boardSize + pad * 2;
        CGFloat pw = left + cw - pad - px;
        topX = px; topW = pw; topY = boardY; topH = boardSize * 0.11;
        msgX = px; msgW = pw; msgY = topY + topH + pad; msgH = boardSize * 0.11;
        toolW = pw / TOOLS; toolH = boardSize * 0.2; toolY = msgY + msgH + pad; toolInset = toolW * 0.06;
        for (int i = 0; i < TOOLS; i++) toolX[i] = px + i * toolW;
        CGFloat ky = toolY + toolH + pad;
        keyW = pw / 3; keyInset = keyW * 0.06;
        keyH = (boardY + boardSize - ky) / (n / 3);
        for (int i = 0; i < n; i++) {
            keyX[i] = px + (i % 3) * keyW;
            keyY[i] = ky + (i / 3) * keyH;
        }
        keyDigit = keyH * 0.5; keyCount = keyH * 0.2;
        keySlopTop = 0; keySlopBottom = 0; keySlopSide = 0;
    } else {
        topH = cw * 0.10; msgH = cw * 0.09; toolH = cw * 0.17;
        CGFloat keyMin = cw * 0.15, keyMax = cw * 0.22;
        CGFloat fixed = topH + msgH + toolH + keyMin;
        CGFloat side = cw * 0.0135;
        boardSize = MIN(cw - 2 * side, ch - 2 * pad - fixed - 3 * pad);
        CGFloat spare = ch - 2 * pad - fixed - 3 * pad - boardSize;
        keyH = keyMin + MIN(spare, keyMax - keyMin);
        spare -= keyH - keyMin;
        boardX = left + (cw - boardSize) / 2;
        topX = boardX; topW = boardSize; topY = top + pad + spare / 3;
        boardY = topY + topH + pad;
        toolY = boardY + boardSize + pad * 2;
        msgX = boardX; msgW = boardSize; msgY = toolY + toolH;
        CGFloat edge = boardSize * 0.27 / (n * n);
        CGFloat rowX = boardX - edge, rowW = boardSize + edge * 2;
        keyInset = 0.5;
        keyW = (rowW + keyInset * 2) / n;
        toolInset = rowW / 148;
        toolW = (rowW + toolInset * 2) / TOOLS;
        for (int i = 0; i < TOOLS; i++) toolX[i] = rowX - toolInset + i * toolW;
        for (int i = 0; i < n; i++) {
            keyX[i] = rowX - keyInset + i * keyW;
            keyY[i] = msgY + msgH;
        }
        keyDigit = MIN(keyH * 0.5, keyW * 1.05); keyCount = MIN(keyH * 0.2, keyW * 0.36);
        keySlopTop = pad / 2; keySlopBottom = MIN(keyH * 0.3, pad + spare * 2 / 3); keySlopSide = (cw - boardSize) / 2;
    }
    cell = boardSize / n;
}

- (BOOL)overlay {
    return menuOpen || (game.active && game.solved);
}

- (BOOL)cancellable {
    return game.active && !game.solved;
}

- (void)drawRect:(CGRect)rect {
    [cBg setFill];
    UIRectFill(self.bounds);
    [self syncLayout];
    BOOL generating = pendingLevel >= 0;
    if (wasGenerating && !generating) {
        wasGenerating = NO;
        awake_input(nowMs());
        [self resumeIfAllowed];
    }
    [self drawTop:generating];
    if (generating) {
        drawText(text[S_PREPARING], boardX + boardSize / 2, boardY + boardSize / 2, cell * 0.55, cMuted, 0);
    } else if (game.active) {
        [self drawBoard];
    }
    [self drawMessage];
    [self drawTools];
    [self drawKeys];
#if TARGET_OS_TV
    if (!generating && ![self overlay]) [self drawRing:[self targetRect:cursor]];
#endif
    if ([self overlay]) {
        if (statsOpen) [self drawStats];
        else if (supportOpen) [self drawSupport];
        else [self drawMenu];
    }
}

- (void)drawBoard {
    int n = game.n;
    const VariantShape *shape = variant ? &variant->shape : NULL;
    BOOL diagonal = shape && shape->kind == VARIANT_KIND_DIAGONAL;
    int sel = game.selected;
    int selValue = sel >= 0 && game.value[sel] != 0 ? game.value[sel] : game.sticky;
    int selBit = selValue == 0 ? 0 : sudoku_bit(selValue);
    BOOL crossOn = game.active && game_hint_active(&game) && game.hintKind == HINT_PLACE;
    for (int i = 0; i < game.size; i++) {
        int row = i / n, col = i % n;
        UIColor *color = nil;
        if (game.color[i] != 0) color = palette[game.color[i]];
        else if (i == sel) color = cSelected;
        else if (selValue != 0 && (game.value[i] == selValue || (game.value[i] == 0 && ((game.notes[i] | game.corner[i]) & selBit) != 0))) color = cSame;
        else if (game_lit(&game, shape, i)) color = cUnit;
        else if (diagonal && (row == col || row + col == n - 1)) color = cDiag;
        if (!color) continue;
        CGFloat x = boardX + col * cell;
        CGFloat y = boardY + row * cell;
        fillRect(x, y, x + cell, y + cell, color, 0);
    }
    int noteRows = n / 3;
    BOOL killer = shape && shape->kind == VARIANT_KIND_KILLER;
    CGFloat noteL = killer ? cell * 0.1 : 0, noteT = killer ? cell * 0.27 : 0;
    CGFloat noteW = killer ? cell * 0.8 : cell, noteH = killer ? cell * 0.65 : cell;
    CGFloat noteSize = killer ? cell * 0.2 : cell * 0.28;
    for (int i = 0; i < game.size; i++) {
        CGFloat x0 = boardX + (i % n) * cell;
        CGFloat y0 = boardY + (i / n) * cell;
        int v = game.value[i];
        if (v != 0) {
            BOOL given = game.given[i] != 0;
            BOOL wrong = game_conflict(&game, i) || game_wrong(&game, i);
            drawText(DIGITS[v], x0 + cell / 2, y0 + cell / 2, cell * 0.62, wrong ? cWrong : given ? cGiven : cEntered, given ? 1 : 3);
            if (wrong) fillRect(x0 + cell * 0.3, y0 + cell * 0.84, x0 + cell * 0.7, y0 + cell * 0.9, cWrong, cell * 0.03);
        } else if ((game.notes[i] | game.corner[i] | (crossOn ? game.hintCross[i] : 0)) != 0) {
            int cross = crossOn ? game.hintCross[i] : 0;
            for (int d = 1; d <= n; d++) {
                int b = sudoku_bit(d);
                if (((game.notes[i] | game.corner[i] | cross) & b) == 0) continue;
                CGFloat nx = x0 + noteL + ((d - 1) % 3 + 0.5) * noteW / 3;
                CGFloat ny = y0 + noteT + ((d - 1) / 3 + 0.5) * noteH / noteRows;
                if (cross & b) {
                    [self drawCrossed:d x:nx y:ny size:noteSize];
                    continue;
                }
                BOOL same = d == selValue;
                BOOL corner = (game.corner[i] & b) != 0;
                drawText(DIGITS[d], nx, ny, noteSize, same ? cEntered : corner ? cCorner : cNote, same || corner ? 1 : 0);
            }
        }
    }
    if (killer) [self drawCages:shape];
    int boxH = shape ? shape->boxH : 3, boxW = shape ? shape->boxW : 3;
    CGContextRef c = UIGraphicsGetCurrentContext();
    CGContextSetLineCap(c, kCGLineCapButt);
    for (int pass = 0; pass < 2; pass++) {
        BOOL thick = pass == 1;
        CGContextSetStrokeColorWithColor(c, (thick ? cThick : cLine).CGColor);
        CGContextSetLineWidth(c, cell * (thick ? 0.06 : 0.02) * 9 / n);
        for (int k = 0; k <= n; k++) {
            CGFloat p = k * cell;
            if ((k % boxH == 0) == thick) {
                CGContextMoveToPoint(c, boardX, boardY + p);
                CGContextAddLineToPoint(c, boardX + boardSize, boardY + p);
            }
            if ((k % boxW == 0) == thick) {
                CGContextMoveToPoint(c, boardX + p, boardY);
                CGContextAddLineToPoint(c, boardX + p, boardY + boardSize);
            }
        }
        CGContextStrokePath(c);
    }
    if (sel >= 0 && (highContrast || game.color[sel] != 0)) {
        CGFloat w = cell * 0.08;
        CGContextSetStrokeColorWithColor(c, cAccent.CGColor);
        CGContextSetLineWidth(c, w);
        CGContextStrokeRect(c, CGRectMake(boardX + (sel % n) * cell + w / 2, boardY + (sel / n) * cell + w / 2, cell - w, cell - w));
    }
}

- (void)drawCages:(const VariantShape *)shape {
    int n = shape->n;
    CGFloat inset = cell * 0.07;
    CGContextRef c = UIGraphicsGetCurrentContext();
    CGContextSaveGState(c);
    CGContextSetLineCap(c, kCGLineCapButt);
    CGContextSetStrokeColorWithColor(c, cNote.CGColor);
    CGContextSetLineWidth(c, MAX(1, cell * 0.035));
    CGFloat dash[2] = {cell * 0.09, cell * 0.06};
    CGContextSetLineDash(c, 0, dash, 2);
    for (int i = 0; i < shape->size; i++) {
        int k = shape->cageOf[i];
        if (k < 0) continue;
        int row = i / n, col = i % n;
        CGFloat l = boardX + col * cell + inset, r = boardX + (col + 1) * cell - inset;
        CGFloat t = boardY + row * cell + inset, b = boardY + (row + 1) * cell - inset;
        if (row == 0 || shape->cageOf[i - n] != k) { CGContextMoveToPoint(c, l, t); CGContextAddLineToPoint(c, r, t); }
        if (row == n - 1 || shape->cageOf[i + n] != k) { CGContextMoveToPoint(c, l, b); CGContextAddLineToPoint(c, r, b); }
        if (col == 0 || shape->cageOf[i - 1] != k) { CGContextMoveToPoint(c, l, t); CGContextAddLineToPoint(c, l, b); }
        if (col == n - 1 || shape->cageOf[i + 1] != k) { CGContextMoveToPoint(c, r, t); CGContextAddLineToPoint(c, r, b); }
    }
    CGContextStrokePath(c);
    CGContextRestoreGState(c);
    CGFloat size = cell * 0.2;
    for (int i = 0; i < shape->size; i++) {
        if (!variant_cage_head(shape, i)) continue;
        NSString *sum = @(shape->cageSum[shape->cageOf[i]]).stringValue;
        CGFloat w = textWidth(sum, size, 1);
        CGFloat x = boardX + (i % n) * cell + inset * 0.5;
        CGFloat y = boardY + (i / n) * cell + inset * 0.5;
        UIColor *back = game.color[i] != 0 ? palette[game.color[i]] : i == game.selected ? cSelected : cBg;
        fillRect(x, y, x + w + size * 0.3, y + size * 1.15, back, 0);
        drawText(sum, x + size * 0.15 + w / 2, y + size * 0.58, size, cGiven, 1);
    }
}

- (void)drawKeys {
    CGFloat inset = keyInset;
    for (int d = 1; d <= game.n; d++) {
        CGFloat x = keyX[d - 1];
        CGFloat y = keyY[d - 1];
        if (colorMode) {
            BOOL locked = d <= 7 && game.brush == (d <= 6 ? d : 0);
            CGFloat ring = locked ? keyW * 0.08 : 0;
            if (locked) fillRect(x + inset, y + inset, x + keyW - inset, y + keyH - inset, cAccent, keyW * 0.15);
            fillRect(x + inset + ring, y + inset + ring, x + keyW - inset - ring, y + keyH - inset - ring, d <= 6 ? palette[d] : d == 7 ? cKey : cBg, keyW * 0.15 - ring);
            if (d <= 7) drawText(d <= 6 ? DIGITS[d] : @"\u00d7", x + keyW / 2, y + keyH / 2, keyDigit * 0.84, cKeyText, 0);
            continue;
        }
        BOOL on = d == game.sticky;
        fillRect(x + inset, y + inset, x + keyW - inset, y + keyH - inset, on ? cAccent : cKey, keyW * 0.15);
        int left = game.active ? MAX(0, game_remaining(&game, d)) : game.n;
        drawText(DIGITS[d], x + keyW / 2, y + keyH * 0.42, keyDigit, on ? cBg : left > 0 ? cKeyText : cMuted, 0);
        if (left > 0) drawText(DIGITS[left], x + keyW / 2, y + keyH * 0.8, keyCount, on ? cBg : cMuted, 0);
    }
}

- (int)targetAt:(CGPoint)p {
    [self syncLayout];
    int n = game.n;
    CGFloat x = p.x, y = p.y;
    if (x >= boardX && x < boardX + boardSize && y >= boardY && y < boardY + boardSize) {
        return MIN(n - 1, (int)((y - boardY) / cell)) * n + MIN(n - 1, (int)((x - boardX) / cell));
    }
    if (x >= msgX && x < msgX + msgW && y >= msgY && y < msgY + msgH && [self rowAction] != ROW_NONE) return ROW_TARGET;
    for (int i = 0; i < n; i++) {
        CGFloat keyLeft = keyX[i] - (i == 0 ? keySlopSide : 0);
        CGFloat keyRight = keyX[i] + keyW + (i == n - 1 ? keySlopSide : 0);
        if (x >= keyLeft && x < keyRight && y >= keyY[i] - keySlopTop && y < keyY[i] + keyH + keySlopBottom) return 100 + i;
    }
    for (int i = 0; i < TOOLS; i++) {
        if (x >= toolX[i] && x < toolX[i] + toolW && y >= toolY && y < toolY + toolH) return 200 + i;
    }
    if (x >= topX && x < topX + topW && y >= topY && y < topY + topH) return 300;
    if ([self explainable] && x >= msgX && x < msgX + msgW && y >= msgY && y < msgY + msgH) return 302;
    return -1;
}

- (void)drawCrossed:(int)d x:(CGFloat)nx y:(CGFloat)ny size:(CGFloat)size {
    drawText(DIGITS[d], nx, ny, size, cWrong, 1);
    CGContextRef c = UIGraphicsGetCurrentContext();
    CGFloat r = size * 0.43;
    strokeSetup(c, cWrong, cell * 0.03);
    CGContextMoveToPoint(c, nx - r, ny + r);
    CGContextAddLineToPoint(c, nx + r, ny - r);
    CGContextStrokePath(c);
}

- (BOOL)explainable {
#if TARGET_OS_TV
    return NO;
#else
    return game.active && !game_over(&game) && game_hint_active(&game) && game.hintKind == HINT_PLACE && !variant;
#endif
}

- (NSString *)langPath {
    return langCode ? [langCode stringByAppendingString:@"/"] : @"";
}

- (void)touchesBegan:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    if (touches.anyObject.type == UITouchTypeIndirect) return;
    [self downAt:[touches.anyObject locationInView:self]];
}

- (void)touchesMoved:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    if (touches.anyObject.type == UITouchTypeIndirect) return;
    [self moveAt:[touches.anyObject locationInView:self]];
}

- (void)touchesEnded:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    if (touches.anyObject.type == UITouchTypeIndirect) return;
    [self upAt:[touches.anyObject locationInView:self]];
}

- (void)downAt:(CGPoint)p {
    [self input];
    if ([self overlay]) {
        downTarget = statsOpen ? [self statsTargetAt:p] : supportOpen ? [self supportTargetAt:p] : [self menuTargetAt:p];
        return;
    }
    if (pendingLevel >= 0) return;
    int t = [self targetAt:p];
    downTarget = t;
    if (t >= 0 && t < 100) [self finish:game_tap(&game, t)];
}

- (void)moveAt:(CGPoint)p {
    if ([self overlay] || pendingLevel >= 0) return;
    int t = [self targetAt:p];
    if (t >= 0 && t < 100 && t != downTarget) {
        downTarget = -1;
        if (game.active && game.selected != t) {
            game_select(&game, t);
            [self setNeedsDisplay];
        }
    }
}

- (void)upAt:(CGPoint)p {
    if ([self overlay]) {
        int t = statsOpen ? [self statsTargetAt:p] : supportOpen ? [self supportTargetAt:p] : [self menuTargetAt:p];
        if (t == downTarget) {
            if (statsOpen) [self closeStats];
            else if (supportOpen) [self supportAction:downTarget];
            else [self menuAction:downTarget];
        }
        downTarget = -1;
        return;
    }
    int t = [self targetAt:p];
    if (t >= 100 && t == downTarget) [self act:t];
    downTarget = -1;
}

- (void)touchesCancelled:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    downTarget = -1;
}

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
    } else if (t == 302) {
#if !TARGET_OS_TV
        NSURL *url = [NSURL URLWithString:[NSString stringWithFormat:@"%@%@solver/?p=%@&hint=%d&tech=%d&d=%d", SITE, [self langPath], digitString(game.value), game.hintCell, game.hintTech, game.hintDigit]];
        [[UIApplication sharedApplication] openURL:url options:@{} completionHandler:nil];
#endif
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
            if (!variant) recordSolved(game.level, seconds, dailyDate, dailyArchive);
            if (ranked && !variant && !dailyDate.length && !game.assisted) postScore(game.level, seconds);
            dailyMenu = NO;
            [self requestReviewIfDue];
            [store load];
        }
    } else if (game.active && game_lost(&game)) {
        game_pause(&game, nowMs());
        [self stopTimer];
        if (changed && !menuOpen) [self openMenu];
    } else if (game.active && !pricesFetched && cellsLeft() <= PRICE_FETCH_CELLS_LEFT) {
        pricesFetched = YES;
        [store load];
    }
    if (changed) saveGame();
    [self setNeedsDisplay];
    NSString *message = game.active && game_hint_active(&game) ? [self hintMessage] : nil;
    if (message && ![message isEqualToString:axLastMessage]) UIAccessibilityPostNotification(UIAccessibilityAnnouncementNotification, message);
    axLastMessage = message;
    if (game.solved) UIAccessibilityPostNotification(UIAccessibilityScreenChangedNotification, nil);
}

- (void)shown {
    awake_input(nowMs());
    [self resumeIfAllowed];
}

- (void)hidden {
    game_pause(&game, nowMs());
    [self stopTimer];
    [self setNeedsDisplay];
}

- (void)focusChanged:(BOOL)focused {
    if (focused) {
        [self resumeIfAllowed];
        return;
    }
    game_pause(&game, nowMs());
    [self stopTimer];
    saveGame();
    [self setNeedsDisplay];
}

- (BOOL)focused {
    UIWindow *window = self.window;
    return window && window.isKeyWindow && window.windowScene.activationState == UISceneActivationStateForegroundActive;
}

- (void)input {
    awake_input(nowMs());
    if (idle) {
        idle = NO;
        [self resumeIfAllowed];
    }
}

- (void)resumeIfAllowed {
    if (![self overlay] && !idle && pendingLevel < 0 && [self focused]) game_resume(&game, nowMs());
    [self run];
    [self setNeedsDisplay];
}

- (void)stopTimer {
    [timer invalidate];
    timer = nil;
    awake_release();
}

- (void)run {
    [timer invalidate];
    timer = nil;
    if (!game.running) {
        awake_release();
        return;
    }
    int64_t now = nowMs();
    if (awake_expired(now)) {
        idle = YES;
        game_pause(&game, now);
        awake_release();
        saveGame();
        [self setNeedsDisplay];
        return;
    }
    awake_hold();
    [self setNeedsDisplay];
    timer = [NSTimer scheduledTimerWithTimeInterval:1 target:self selector:@selector(run) userInfo:nil repeats:NO];
}

- (NSString *)hintMessage {
    if (game.hintKind == HINT_WRONG) return text[S_WRONG];
    int u = game.hintUnit;
    NSString *s = [text[u == 0 ? S_ROW : u == 1 ? S_COL : u == 2 ? S_BOX : u == 4 ? S_DIAG : u == 5 ? S_REVEAL : S_NAKED] stringByReplacingOccurrencesOfString:@"#" withString:DIGITS[game.hintDigit]];
    int t = game.hintTech;
    if (t > 0) s = [NSString stringWithFormat:@"%@ (%@)", s, text[t < 7 ? S_TECH + t - 1 : S_TECH_EXTRA + t - 7]];
    return s;
}

- (void)drawRowAction {
    int row = [self rowAction];
    if (row == ROW_NONE) return;
    NSString *label = [self rowLabel];
    CGRect r = [self rowRect];
    CGFloat radius = r.size.height / 2;
    UIColor *ink = cAccent;
    if (row == ROW_FINISH) {
        fillRect(r.origin.x, r.origin.y, CGRectGetMaxX(r), CGRectGetMaxY(r), cAccent, radius);
        ink = cBg;
    } else if (highContrast) {
        CGContextRef c = UIGraphicsGetCurrentContext();
        CGFloat w = MAX(1.5, msgH * 0.04);
        strokeSetup(c, cAccent, w);
        CGContextAddPath(c, [UIBezierPath bezierPathWithRoundedRect:CGRectInset(r, w / 2, w / 2) cornerRadius:radius - w / 2].CGPath);
        CGContextStrokePath(c);
    } else {
        fillRect(r.origin.x, r.origin.y, CGRectGetMaxX(r), CGRectGetMaxY(r), cSame, radius);
    }
    drawText(label, CGRectGetMidX(r), CGRectGetMidY(r), fit(label, msgH * 0.36, msgW * 0.7), ink, 3);
}

- (void)drawMessage {
    if (!game.active) return;
    if (!game_hint_active(&game)) {
        [self drawRowAction];
        return;
    }
    NSString *first = [self hintMessage];
    CGFloat cx = msgX + msgW / 2;
    CGFloat size = msgH * 0.36;
    if (game.hintKind != HINT_PLACE) {
        drawText(first, cx, msgY + msgH / 2, fit(first, size, msgW * 0.96), cWrong, 0);
        return;
    }
    NSString *second = text[S_AGAIN];
    drawText(first, cx, msgY + msgH * 0.3, fit(first, size, msgW * 0.96), cAccent, 0);
    if (![self explainable]) {
        drawText(second, cx, msgY + msgH * 0.72, fit(second, size * 0.9, msgW * 0.96), cMuted, 0);
        return;
    }
    NSString *link = [NSString stringWithFormat:@"  %@ \u203a", text[S_EXPLAIN]];
    CGFloat small = fit([second stringByAppendingString:link], size * 0.9, msgW * 0.96);
    CGFloat w1 = textWidth(second, small, 0), w2 = textWidth(link, small, 0);
    CGFloat left = cx - (w1 + w2) / 2;
    drawText(second, left + w1 / 2, msgY + msgH * 0.72, small, cMuted, 0);
    drawText(link, left + w1 + w2 / 2, msgY + msgH * 0.72, small, cAccent, 0);
}

- (void)drawIcon:(int)kind cx:(CGFloat)cx cy:(CGFloat)cy size:(CGFloat)s color:(UIColor *)color {
    CGContextRef c = UIGraphicsGetCurrentContext();
    strokeSetup(c, color, s * 0.18);
    if (kind == 0) {
        CGContextMoveToPoint(c, cx + s * 0.65, cy);
        CGContextAddLineToPoint(c, cx - s * 0.6, cy);
        CGContextMoveToPoint(c, cx - s * 0.1, cy - s * 0.5);
        CGContextAddLineToPoint(c, cx - s * 0.6, cy);
        CGContextAddLineToPoint(c, cx - s * 0.1, cy + s * 0.5);
    } else if (kind == 1) {
        CGContextMoveToPoint(c, cx + s * 0.686, cy - s * 0.234);
        CGContextAddLineToPoint(c, cx + s * 0.234, cy - s * 0.686);
        CGContextAddLineToPoint(c, cx - s * 0.686, cy + s * 0.234);
        CGContextAddLineToPoint(c, cx - s * 0.234, cy + s * 0.686);
        CGContextClosePath(c);
        CGContextMoveToPoint(c, cx + s * 0.134, cy + s * 0.318);
        CGContextAddLineToPoint(c, cx - s * 0.318, cy - s * 0.134);
    } else if (kind == 2) {
        CGContextSetLineWidth(c, s * 0.3);
        CGContextMoveToPoint(c, cx - s * 0.3, cy + s * 0.3);
        CGContextAddLineToPoint(c, cx + s * 0.5, cy - s * 0.5);
        CGContextStrokePath(c);
        CGContextSetLineWidth(c, s * 0.1);
        CGContextMoveToPoint(c, cx - s * 0.3, cy + s * 0.3);
        CGContextAddLineToPoint(c, cx - s * 0.62, cy + s * 0.62);
    } else if (kind == 3) {
        [color setFill];
        for (int k = 0; k < 9; k++) {
            CGFloat r = s * 0.12;
            [[UIBezierPath bezierPathWithOvalInRect:CGRectMake(cx + (k % 3 - 1) * s * 0.5 - r, cy + (k / 3 - 1) * s * 0.5 - r, 2 * r, 2 * r)] fill];
        }
        return;
    } else if (kind == 5) {
        CGContextAddEllipseInRect(c, CGRectMake(cx - s * 0.62, cy - s * 0.62, s * 1.24, s * 1.24));
        CGContextStrokePath(c);
        [color setFill];
        CGFloat dots[3][2] = {{-0.25, -0.18}, {0.08, -0.32}, {0.3, 0.05}};
        for (int k = 0; k < 3; k++) {
            CGFloat r = s * 0.11;
            [[UIBezierPath bezierPathWithOvalInRect:CGRectMake(cx + dots[k][0] * s - r, cy + dots[k][1] * s - r, 2 * r, 2 * r)] fill];
        }
        return;
    } else {
        CGContextAddEllipseInRect(c, CGRectMake(cx - s * 0.45, cy - s * 0.15 - s * 0.45, s * 0.9, s * 0.9));
        CGContextStrokePath(c);
        CGContextMoveToPoint(c, cx - s * 0.22, cy + s * 0.48);
        CGContextAddLineToPoint(c, cx + s * 0.22, cy + s * 0.48);
        CGContextMoveToPoint(c, cx - s * 0.15, cy + s * 0.7);
        CGContextAddLineToPoint(c, cx + s * 0.15, cy + s * 0.7);
    }
    CGContextStrokePath(c);
}

- (NSString *)toolLabel:(int)i {
    if (i == 5) return text[S_COLOR];
    if (i == 2 && game.noteMode && game.cornerMode) return text[S_CORNER];
    return text[S_UNDO + i];
}

- (void)drawTools {
    CGFloat inset = toolInset;
    BOOL playable = game.active && !game_over(&game);
    if (!playable) colorMode = NO;
    for (int i = 0; i < TOOLS; i++) {
        CGFloat x = toolX[i];
        BOOL on = (i == 2 && game.noteMode) || (i == 4 && game.active && game_hint_active(&game) && game.hintKind == HINT_PLACE) || (i == 5 && colorMode);
        BOOL enabled = playable && (i != 0 || game.histCount > 0);
        BOOL filled = on && highContrast;
        fillRect(x + inset, toolY + inset, x + toolW - inset, toolY + toolH - inset, filled ? cAccent : on ? cSame : cKey, toolW * 0.15);
        UIColor *color = filled ? cBg : !enabled ? cMuted : i == 2 && game.cornerMode ? cCorner : on ? cAccent : cKeyText;
        [self drawIcon:i cx:x + toolW / 2 cy:toolY + toolH * 0.38 size:toolH * 0.3 color:color];
        NSString *label = [self toolLabel:i];
        drawText(label, x + toolW / 2, toolY + toolH * 0.78, fit(label, toolH * 0.17, toolW * 0.88), color, 0);
    }
}

- (void)drawTop:(BOOL)generating {
    int level = generating ? pendingLevel : game.active ? game.level : -1;
    CGFloat size = topH * 0.42;
    CGFloat cy = topY + topH / 2;
    if (level >= 0) {
        NSString *s = generating ? [self levelName:level] : [self levelText];
        drawText(s, topX + topH * 0.2 + textWidth(s, size, 1) / 2, cy, size, cKeyText, 1);
    }
    if (game.active && !generating && showTimer) {
        BOOL paused = !game.running && !game_over(&game) && ![self overlay];
        drawText([self clockString:game_time(&game, nowMs())], topX + topW / 2, cy, size, highContrast ? (paused ? cMuted : cKeyText) : paused ? [cMuted colorWithAlphaComponent:0.4] : cMuted, 2);
    }
    if (game.active && !generating && game.limited) {
        NSString *count = [self mistakeCount];
        CGFloat clock = showTimer ? textWidth([self clockString:game_time(&game, nowMs())], size, 2) / 2 + size * 0.6 + textWidth(count, size, 2) / 2 : 0;
        drawText(count, topX + topW / 2 + clock, cy, size, cWrong, 2);
    }
    CGFloat mx = topX + topW - topH * 0.45;
    CGContextRef c = UIGraphicsGetCurrentContext();
    strokeSetup(c, cKeyText, topH * 0.07);
    for (int k = -1; k <= 1; k++) {
        CGContextMoveToPoint(c, mx - topH * 0.22, cy + k * topH * 0.17);
        CGContextAddLineToPoint(c, mx + topH * 0.22, cy + k * topH * 0.17);
    }
    CGContextStrokePath(c);
}

- (BOOL)canShare {
#if TARGET_OS_TV
    return NO;
#else
    return YES;
#endif
}

- (void)addMenuRow:(int)a second:(int)b {
    menuItems[menuRows][0] = a;
    menuItems[menuRows][1] = b;
    menuItemCount[menuRows++] = b ? 2 : 1;
}

- (void)buildMenu {
    menuRows = 0;
    if (variantsOpen) {
        for (int k = 0; k < 4; k++) [self addMenuRow:450 + k second:0];
        return;
    }
    BOOL solved = game.active && game.solved;
    BOOL variants = menuKind >= 0;
    if (menuPage == PAGE_LEVELS) {
        int levels = variants ? VARIANT_LEVELS : SUDOKU_LEVELS;
        if (dailyMenu && supporter) [self addMenuRow:415 second:416];
        for (int level = 0; level < levels; level++) [self addMenuRow:400 + level second:!variants && !dailyMenu && hasHalf(level) ? 470 + level : 0];
        if (supporter && !dailyMenu) [self addMenuRow:variants ? MENU_CLASSIC : 417 second:variants ? 417 : 0];
        if ([self cancellable]) [self addMenuRow:406 second:0];
        [self addMenuRow:MENU_BACK second:0];
        return;
    }
    if (menuPage == PAGE_SETTINGS) {
        [self addMenuRow:405 second:408];
        [self addMenuRow:419 second:0];
        [self addMenuRow:MENU_BOARD second:0];
        menuItems[menuRows][0] = 441;
        for (int slot = 0; slot < [self themeCount]; slot++) menuItems[menuRows][slot + 1] = 460 + [self themeAt:slot];
        menuItemCount[menuRows++] = [self themeCount] + 1;
        [self addMenuRow:MENU_BACK second:0];
        return;
    }
    [self addMenuRow:413 second:0];
    if (solved) {
        if ([self canShare]) [self addMenuRow:412 second:0];
        if ([self canShare]) [self addMenuRow:418 second:0];
        [self addMenuRow:MENU_NEW second:0];
        [self addMenuRow:411 second:0];
        return;
    }
    [self addMenuRow:MENU_NEW second:0];
    [self addMenuRow:411 second:0];
    [self addMenuRow:409 second:0];
    [self addMenuRow:MENU_SETTINGS second:0];
    if ([self cancellable]) [self addMenuRow:407 second:0];
}

- (int)titleLines {
    return (int)[self titleTexts].count;
}

- (NSString *)mistakeCount {
    NSMutableString *s = [NSMutableString string];
    for (int i = 0; i < GAME_MISTAKES; i++) [s appendString:i < GAME_MISTAKES - game.mistakes ? @"\u2665\uFE0E" : @"\u2661"];
    return s;
}

- (NSString *)mistakesLine {
    return [NSString stringWithFormat:@"%@: %d/%d", text[S_MISTAKES], game.mistakes, GAME_MISTAKES];
}

- (NSString *)bestLine {
    if (!game.active || !game.solved || variant) return nil;
    int a[SUDOKU_LEVELS * 4];
    loadStats(a);
    int best = a[game.level * 4 + 3];
    return best > 0 ? [NSString stringWithFormat:@"%@: %@", text[S_BEST], [self clockString:(int64_t)best * 1000]] : nil;
}

- (void)layoutMenu {
    CGFloat w = self.bounds.size.width, h = self.bounds.size.height;
    CGFloat base = MIN(w - insetL - insetR, h - insetT - insetB);
    menuW = base * 0.82;
    [self buildMenu];
    CGFloat titleRows = 0.4 + [self titleLines] * 0.6;
    menuRowH = MIN(base * 0.095, (h - insetT - insetB) * 0.94 / (titleRows + menuRows + 0.4));
    menuTitleH = menuRowH * titleRows;
    CGFloat total = menuTitleH + menuRows * menuRowH + menuRowH * 0.4;
    menuX = insetL + (w - insetL - insetR - menuW) / 2;
    menuTop = insetT + (h - insetT - insetB - total) / 2;
}

- (CGFloat)menuRowY:(int)row {
    return menuTop + menuTitleH + row * menuRowH;
}

- (CGRect)menuItemRect:(int)row item:(int)item {
    int n = menuItemCount[row];
    CGFloat side = menuRowH * 0.4, gap = menuRowH * 0.12;
    if (menuItems[row][0] == 441) return [self themeRect:item inRow:[self menuRowRect:row]];
    CGFloat w = (menuW - 2 * side - gap * (n - 1)) / n;
    return CGRectMake(menuX + side + item * (w + gap), [self menuRowY:row], w, menuRowH);
}

- (CGRect)menuRowRect:(int)row {
    CGFloat side = menuRowH * 0.4;
    return CGRectMake(menuX + side, [self menuRowY:row], menuW - 2 * side, menuRowH);
}

- (int)themeCount {
    return supporter ? THEMES : 2;
}

- (int)themeAt:(int)slot {
    return supporter || slot == 0 ? slot : PAPER;
}

- (CGFloat)themeUnit:(CGRect)row {
    CGFloat h = row.size.height;
    return MIN(h, (row.size.width - h * 0.1) / (THEMES + 2.2));
}

- (CGRect)themeRect:(int)item inRow:(CGRect)row {
    CGFloat h = row.size.height, right = CGRectGetMaxX(row) - h * 0.1, unit = [self themeUnit:row];
    int n = [self themeCount];
    if (item == 0) return CGRectMake(row.origin.x, row.origin.y, right - n * unit - row.origin.x, h);
    return CGRectMake(right - (n - item + 1) * unit, row.origin.y, unit, h);
}

- (UIColor *)themeAccent:(int)k {
    if (highContrast) return rgb((dark ? ACCENT_HC_DARK : ACCENT_HC_LIGHT)[k]);
    return rgb((dark ? THEME_DARK : THEME_LIGHT)[k][0]);
}

- (void)drawThemeRow:(CGRect)row {
    CGFloat h = row.size.height, inset = h * 0.08;
    fillRect(row.origin.x, row.origin.y + inset, CGRectGetMaxX(row), CGRectGetMaxY(row) - inset, cKey, h * 0.25);
    CGRect label = [self themeRect:0 inRow:row];
    NSString *name = [text[S_THEME] stringByAppendingString:@":"];
    drawText(name, CGRectGetMidX(label), CGRectGetMidY(label), fit(name, h * 0.4, label.size.width * 0.9), cKeyText, 0);
    CGFloat unit = [self themeUnit:row], dot = unit * 0.28;
    for (int slot = 0; slot < [self themeCount]; slot++) {
        int k = [self themeAt:slot];
        CGRect r = [self themeRect:slot + 1 inRow:row];
        CGFloat x = CGRectGetMidX(r), y = CGRectGetMidY(r);
        if (k == activeTheme()) {
            CGFloat ring = dot + unit * 0.1;
            fillRect(x - ring, y - ring, x + ring, y + ring, cKeyText, ring);
            ring -= unit * 0.045;
            fillRect(x - ring, y - ring, x + ring, y + ring, cKey, ring);
        }
        fillRect(x - dot, y - dot, x + dot, y + dot, [self themeAccent:k], dot);
        if (k >= PAPER) fillRect(x - dot * 0.72, y - dot * 0.72, x + dot * 0.72, y + dot * 0.72, rgb(FULL_BG[k - PAPER]), dot * 0.72);
    }
}

- (void)setTheme:(int)value {
    theme = value;
    [[NSUserDefaults standardUserDefaults] setInteger:theme forKey:@"th"];
    [self applyTheme];
    [self setNeedsDisplay];
    UIAccessibilityPostNotification(UIAccessibilityLayoutChangedNotification, nil);
}

- (CGRect)menuRectOf:(int)target {
    for (int row = 0; row < menuRows; row++) {
        for (int item = 0; item < menuItemCount[row]; item++) if (menuItems[row][item] == target) return [self menuItemRect:row item:item];
    }
    return CGRectZero;
}

- (int)menuFlatCount {
    int n = 0;
    for (int row = 0; row < menuRows; row++) for (int item = 0; item < menuItemCount[row]; item++) if (menuItems[row][item] != 441) n++;
    return n;
}

- (int)menuFlatTarget:(int)index {
    for (int row = 0; row < menuRows; row++) {
        for (int item = 0; item < menuItemCount[row]; item++) {
            if (menuItems[row][item] == 441) continue;
            if (index-- == 0) return menuItems[row][item];
        }
    }
    return -1;
}

- (NSString *)dateText:(NSString *)day {
    return [NSDateFormatter localizedStringFromDate:dateOf(day) dateStyle:NSDateFormatterLongStyle timeStyle:NSDateFormatterNoStyle];
}

- (NSString *)gameName {
    return variant ? text[S_VARIANT_NAME + variant->shape.kind] : @"";
}

- (NSArray *)titleTexts {
    if (variantsOpen) return @[text[S_VARIANTS]];
    if (menuPage == PAGE_SETTINGS) return @[text[S_SETTINGS]];
    if (menuPage == PAGE_LEVELS) {
        if (dailyMenu) return @[text[S_DAILY], daySolved(dailyDay) ? [NSString stringWithFormat:@"%@ \u2713", [self dateText:dailyDay]] : [self dateText:dailyDay]];
        return @[menuKind >= 0 ? text[S_VARIANT_NAME + menuKind] : text[S_NEW]];
    }
    BOOL solved = game.active && game.solved;
    NSMutableArray *lines = [NSMutableArray array];
    [lines addObject:game.active && game_lost(&game) ? [self mistakesLine] : solved ? text[S_SOLVED] : text[S_TITLE]];
    if (solved) [lines addObject:[NSString stringWithFormat:@"%@%@  %@", variant ? [[self gameName] stringByAppendingString:@" \u00b7 "] : @"", [self levelText], [self clockString:game_time(&game, 0)]]];
    if (solved && dailyDate.length) [lines addObject:[self dateText:dailyDate]];
    NSString *best = [self bestLine];
    if (best) [lines addObject:best];
    if (solved && game.limited) [lines addObject:[self mistakesLine]];
    return lines;
}

- (void)drawMenu {
    [cDim setFill];
    UIRectFillUsingBlendMode(self.bounds, kCGBlendModeNormal);
    [self layoutMenu];
    CGFloat bottom = [self menuRowY:menuRows] + menuRowH * 0.4;
    fillRect(menuX, menuTop, menuX + menuW, bottom, cPanel, menuRowH * 0.3);
    BOOL solved = game.active && game.solved;
    CGFloat cx = menuX + menuW / 2;
    NSArray *lines = [self titleTexts];
    CGFloat y = menuTop + menuRowH * 0.7;
    drawText(lines[0], cx, y, fit(lines[0], menuRowH * 0.5, menuW * 0.9), cKeyText, 1);
    for (NSUInteger k = 1; k < lines.count; k++) {
        y += menuRowH * 0.6;
        BOOL result = solved && k == 1;
        drawText(lines[k], cx, y, fit(lines[k], menuRowH * (result ? 0.38 : 0.34), menuW * 0.9), result ? cAccent : cMuted, 0);
    }
    CGFloat inset = menuRowH * 0.08;
    for (int row = 0; row < menuRows; row++) {
        if (menuItems[row][0] == 441) {
            [self drawThemeRow:[self menuRowRect:row]];
            continue;
        }
        for (int item = 0; item < menuItemCount[row]; item++) {
            CGRect r = [self menuItemRect:row item:item];
            NSString *label = [self menuLabel:menuItems[row][item]];
            fillRect(r.origin.x, r.origin.y + inset, CGRectGetMaxX(r), CGRectGetMaxY(r) - inset, cKey, menuRowH * 0.25);
            drawLabel(label, [self menuGlyph:menuItems[row][item]], r, menuRowH * 0.4, [self menuEnabled:menuItems[row][item]] ? cKeyText : cMuted, 0);
        }
    }
#if TARGET_OS_TV
    menuCursor = MAX(0, MIN([self menuFlatCount] - 1, menuCursor));
    [self drawRing:CGRectInset([self menuRectOf:[self menuFlatTarget:menuCursor]], 0, inset)];
#endif
}

- (int)menuTargetAt:(CGPoint)p {
    [self layoutMenu];
    CGFloat bottom = [self menuRowY:menuRows] + menuRowH * 0.4;
    if (p.x < menuX || p.x > menuX + menuW || p.y < menuTop || p.y > bottom) return 499;
    for (int row = 0; row < menuRows; row++) {
        for (int item = 0; item < menuItemCount[row]; item++) if (CGRectContainsPoint([self menuItemRect:row item:item], p)) return menuItems[row][item];
    }
    return -1;
}

- (void)menuAction:(int)t {
    if (variantsOpen) {
        if (t >= 450 && t <= 452) {
            menuKind = VARIANT_ORDER[t - 450];
            dailyMenu = NO;
        }
        if ((t >= 450 && t <= 453) || t == 499) {
            variantsOpen = NO;
            menuPage = PAGE_LEVELS;
            menuCursor = 0;
            [self setNeedsDisplay];
            UIAccessibilityPostNotification(UIAccessibilityScreenChangedNotification, nil);
        }
        return;
    }
    if (t == MENU_NEW || t == 409) {
        dailyMenu = t == 409;
        if (dailyMenu) {
            menuKind = -1;
            dailyDay = todayKey();
        }
        [self showPage:PAGE_LEVELS];
    } else if (t == MENU_SETTINGS) {
        [self showPage:PAGE_SETTINGS];
    } else if (t == MENU_BACK || (t == 499 && menuPage != PAGE_MAIN)) {
        [self showPage:PAGE_MAIN];
    } else if (t == MENU_CLASSIC) {
        menuKind = -1;
        [self showPage:PAGE_LEVELS];
    } else if (t >= 400 && t < 405) {
        [self startGame:t - 400];
    } else if (t >= 470 && t < 470 + SUDOKU_LEVELS && menuKind < 0 && !dailyMenu) {
        [self resumeHalf:t - 470];
    } else if (t == 405) {
        game.showErrors = !game.showErrors;
        saveGame();
        [self setNeedsDisplay];
    } else if (t == 419) {
        game.limited = !game.limited;
        saveGame();
        [self setNeedsDisplay];
        UIAccessibilityPostNotification(UIAccessibilityLayoutChangedNotification, nil);
    } else if (t == 408) {
        showTimer = !showTimer;
        [[NSUserDefaults standardUserDefaults] setObject:showTimer ? @"1" : @"0" forKey:@"t"];
        [self setNeedsDisplay];
    } else if (t == 417 && supporter) {
        variantsOpen = YES;
        menuCursor = 0;
        [self setNeedsDisplay];
        UIAccessibilityPostNotification(UIAccessibilityScreenChangedNotification, nil);
    } else if (t >= 460 && t < 460 + THEMES && themeOpen(t - 460)) {
        [self setTheme:t - 460];
    } else if (t == 411) {
        statsOpen = YES;
        [self setNeedsDisplay];
        UIAccessibilityPostNotification(UIAccessibilityScreenChangedNotification, nil);
    } else if (t == 412 && game.active && game.solved) {
        [self share];
    } else if (t == 413) {
        [self openSupport];
    } else if (t == MENU_BOARD) {
        [self openBoard];
    } else if (t == 418 && game.active && game.solved) {
#if !TARGET_OS_TV
        [[UIApplication sharedApplication] openURL:[NSURL URLWithString:REVIEW_URL] options:@{} completionHandler:nil];
#endif
    } else if ((t == 415 || t == 416) && supporter && [self menuEnabled:t]) {
        dailyDay = shiftDay(dailyDay, t == 415 ? -1 : 1);
        [self setNeedsDisplay];
        UIAccessibilityPostNotification(UIAccessibilityLayoutChangedNotification, nil);
    } else if (t == 406 && [self cancellable]) {
        game_restart(&game);
        saveGame();
        [self closeMenu];
    } else if ((t == 407 || t == 499) && [self cancellable]) {
        [self closeMenu];
    }
}

- (void)openBoard {
    if ([GKLocalPlayer localPlayer].isAuthenticated) {
        showBoard();
        return;
    }
    UIViewController *root = self.window.rootViewController;
    if (boardLogin && root && !root.presentedViewController) {
        boardWanted = YES;
        UIViewController *login = boardLogin;
        boardLogin = nil;
        [root presentViewController:login animated:YES completion:nil];
        return;
    }
    boardWanted = YES;
    [[UIApplication sharedApplication] openURL:[NSURL URLWithString:UIApplicationOpenSettingsURLString] options:@{} completionHandler:nil];
}

- (void)showPage:(int)page {
    menuPage = page;
    menuCursor = 0;
    [self setNeedsDisplay];
    UIAccessibilityPostNotification(UIAccessibilityScreenChangedNotification, nil);
}

- (NSString *)shareText {
    NSString *result = [NSString stringWithFormat:@"%@ \u00b7 %@", [self levelText], [self clockString:game_time(&game, 0)]];
    if (variant) return [NSString stringWithFormat:@"%@ \u00b7 %@\n%@%@", [self gameName], result, SITE, [self langPath]];
    if (dailyDate.length) return [NSString stringWithFormat:@"%@ %@ \u00b7 %@\n%@%@daily/%@", text[S_DAILY], [self dateText:dailyDate], result, SITE, [self langPath], dailyArchive ? [@"?d=" stringByAppendingString:dailyDate] : @""];
    return [NSString stringWithFormat:@"%@ \u00b7 %@\n%@%@?p=%@", text[S_TITLE], result, SITE, [self langPath], digitString(game.given)];
}

- (void)share {
#if !TARGET_OS_TV
    UIViewController *root = self.window.rootViewController;
    if (!root || root.presentedViewController) return;
    UIActivityViewController *sheet = [[UIActivityViewController alloc] initWithActivityItems:@[[self shareText]] applicationActivities:nil];
    sheet.popoverPresentationController.sourceView = self;
    sheet.popoverPresentationController.sourceRect = [self menuRectOf:412];
    [root presentViewController:sheet animated:YES completion:nil];
#endif
}

- (BOOL)requestReviewIfDue {
#if TARGET_OS_TV
    return NO;
#else
    int a[SUDOKU_LEVELS * 4];
    loadStats(a);
    int total = 0;
    for (int level = 0; level < SUDOKU_LEVELS; level++) total += a[level * 4 + 1];
    if (!reviewDue(total)) return NO;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(1.5 * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{
        UIWindowScene *scene = self.window.windowScene;
        if (scene) [SKStoreReviewController requestReviewInScene:scene];
    });
    return YES;
#endif
}

- (void)layoutStats {
    CGFloat w = self.bounds.size.width, h = self.bounds.size.height;
    CGFloat base = MIN(w - insetL - insetR, h - insetT - insetB);
    statsW = base * 0.9;
    int a[SUDOKU_LEVELS * 4];
    loadStats(a);
    statsLines = 0;
    for (int level = 0; level < SUDOKU_LEVELS; level++) if (a[level * 4] > 0 || a[level * 4 + 1] > 0) statsLines++;
    CGFloat rows = 1.4 + 1 + statsLines + 1.2 + 1.2;
    statsRowH = MIN(base * 0.085, (h - insetT - insetB) * 0.94 / rows);
    statsX = insetL + (w - insetL - insetR - statsW) / 2;
    statsTop = insetT + (h - insetT - insetB - statsRowH * rows) / 2;
}

- (CGRect)statsCloseRect {
    CGFloat y = statsTop + statsRowH * (1.4 + 1 + statsLines + 1.2);
    CGFloat side = statsRowH * 0.4;
    return CGRectMake(statsX + side, y, statsW - 2 * side, statsRowH);
}

- (NSArray *)statsRow:(int)level stats:(const int *)a {
    int p = a[level * 4], s = a[level * 4 + 1], t = a[level * 4 + 2], b = a[level * 4 + 3];
    return @[[self levelName:level], [NSString stringWithFormat:@"%d / %d", s, p], b > 0 ? [self clockString:(int64_t)b * 1000] : @"-", s > 0 ? [self clockString:(int64_t)llround((double)t / s) * 1000] : @"-"];
}

- (void)drawStats {
    [cDim setFill];
    UIRectFillUsingBlendMode(self.bounds, kCGBlendModeNormal);
    [self layoutStats];
    CGRect close = [self statsCloseRect];
    fillRect(statsX, statsTop, statsX + statsW, CGRectGetMaxY(close) + statsRowH * 0.4, cPanel, statsRowH * 0.3);
    CGFloat cx = statsX + statsW / 2;
    drawText(text[S_STATS], cx, statsTop + statsRowH * 0.75, fit(text[S_STATS], statsRowH * 0.55, statsW * 0.9), cKeyText, 1);
    CGFloat colX[4] = {statsX + statsW * 0.2, statsX + statsW * 0.45, statsX + statsW * 0.66, statsX + statsW * 0.86};
    CGFloat colW = statsW * 0.2;
    CGFloat y = statsTop + statsRowH * 1.4 + statsRowH / 2;
    NSString *head[4] = {@"", text[S_PLAYED], text[S_BEST], text[S_AVERAGE]};
    for (int k = 1; k < 4; k++) drawText(head[k], colX[k], y, fit(head[k], statsRowH * 0.3, colW), cMuted, 0);
    int a[SUDOKU_LEVELS * 4];
    loadStats(a);
    for (int level = 0; level < SUDOKU_LEVELS; level++) {
        if (a[level * 4] == 0 && a[level * 4 + 1] == 0) continue;
        y += statsRowH;
        NSArray *cells = [self statsRow:level stats:a];
        for (int k = 0; k < 4; k++) drawText(cells[k], colX[k], y, fit(cells[k], statsRowH * 0.38, k == 0 ? statsW * 0.28 : colW), cKeyText, k == 0 ? 1 : 0);
    }
    NSString *streak = [NSString stringWithFormat:@"%@: %d", text[S_STREAK], dailyStreak()];
    drawText(streak, cx, y + statsRowH * 1.1, fit(streak, statsRowH * 0.38, statsW * 0.9), cMuted, 0);
    fillRect(close.origin.x, close.origin.y + statsRowH * 0.08, CGRectGetMaxX(close), CGRectGetMaxY(close) - statsRowH * 0.08, cKey, statsRowH * 0.25);
    drawLabel(text[S_CANCEL], G_CLOSE, close, statsRowH * 0.4, cKeyText, 0);
#if TARGET_OS_TV
    [self drawRing:close];
#endif
}

- (int)statsTargetAt:(CGPoint)p {
    [self layoutStats];
    CGRect close = [self statsCloseRect];
    if (CGRectContainsPoint(close, p)) return 431;
    if (p.x < statsX || p.x > statsX + statsW || p.y < statsTop || p.y > CGRectGetMaxY(close) + statsRowH * 0.4) return 431;
    return 430;
}

- (NSString *)statsSummary {
    NSMutableString *sb = [NSMutableString stringWithString:text[S_STATS]];
    int a[SUDOKU_LEVELS * 4];
    loadStats(a);
    for (int level = 0; level < SUDOKU_LEVELS; level++) {
        if (a[level * 4] == 0 && a[level * 4 + 1] == 0) continue;
        NSArray *cells = [self statsRow:level stats:a];
        [sb appendFormat:@". %@: %@ %@, %@ %@, %@ %@", cells[0], text[S_PLAYED], cells[1], text[S_BEST], cells[2], text[S_AVERAGE], cells[3]];
    }
    [sb appendFormat:@". %@: %d", text[S_STREAK], dailyStreak()];
    return sb;
}

- (void)closeStats {
    statsOpen = NO;
    [self setNeedsDisplay];
    UIAccessibilityPostNotification(UIAccessibilityScreenChangedNotification, nil);
}

- (BOOL)menuEnabled:(int)target {
    if (target == 415) return [dailyDay compare:ARCHIVE_FIRST] == NSOrderedDescending;
    if (target == 416) return [dailyDay compare:todayKey()] == NSOrderedAscending;
    return YES;
}

- (void)openSupport {
    supportOpen = YES;
    supportCursor = 0;
    storeStatus = 0;
    [store load];
    [self setNeedsDisplay];
    UIAccessibilityPostNotification(UIAccessibilityScreenChangedNotification, nil);
}

- (void)closeSupport {
    supportOpen = NO;
    storeStatus = 0;
    [self setNeedsDisplay];
    UIAccessibilityPostNotification(UIAccessibilityScreenChangedNotification, nil);
}

- (void)storeChanged {
    if (!supporter) {
        variantsOpen = NO;
        menuKind = -1;
        if (dailyMenu) dailyDay = todayKey();
        menuCursor = 0;
    }
    [self applyTheme];
    [self setNeedsDisplay];
    NSString *status = supportOpen ? [self supportStatus] : nil;
    if (status && ![status isEqualToString:axLastMessage]) UIAccessibilityPostNotification(UIAccessibilityAnnouncementNotification, status);
    if (status) axLastMessage = status;
    UIAccessibilityPostNotification(UIAccessibilityLayoutChangedNotification, nil);
}

- (void)layoutSupport {
    CGFloat w = self.bounds.size.width, h = self.bounds.size.height;
    CGFloat base = MIN(w - insetL - insetR, h - insetT - insetB);
    supportW = base * 0.9;
    supportRowH = MIN(base * 0.095, (h - insetT - insetB) * 0.94 / SUPPORT_PANEL_ROWS);
    supportX = insetL + (w - insetL - insetR - supportW) / 2;
    supportTop = insetT + (h - insetT - insetB - supportRowH * SUPPORT_PANEL_ROWS) / 2;
}

- (CGRect)supportRect:(int)target {
    CGFloat side = supportRowH * 0.4, gap = supportRowH * 0.12, full = supportW - 2 * side;
    if (target >= 442 && target < 442 + TIPS) {
        CGFloat w = (full - gap * (TIPS - 1)) / TIPS;
        return CGRectMake(supportX + side + (target - 442) * (w + gap), supportTop + supportRowH * (SUPPORT_BUTTONS_TOP + 1), w, supportRowH);
    }
    if (target >= 460 && target < 460 + THEMES) return [self themeRect:target - 459 inRow:[self supportRect:441]];
    CGFloat row = SUPPORT_BUTTONS_TOP + (target == 441 ? 0 : target == 445 ? 2 : 3.8);
    return CGRectMake(supportX + side, supportTop + supportRowH * row, full, supportRowH);
}

- (NSArray *)supportTargets {
    if (supporter) return @[@460, @461, @462, @463, @464, @442, @443, @444, @445, @446];
    return @[@441, @442, @443, @444, @445, @446];
}

- (NSString *)supportLabel:(int)target spoken:(BOOL)spoken {
    if (target == 441) {
        NSString *price = priceOf(SUPPORTER_PRODUCT);
        return price ? [NSString stringWithFormat:@"%@ \u00b7 %@", text[S_BECOME], price] : text[S_BECOME];
    }
    if (target >= 460 && target < 460 + THEMES) return [NSString stringWithFormat:@"%@: %@", text[S_THEME], text[S_THEME_NAME + target - 460]];
    if (target >= 442 && target < 442 + TIPS) {
        int i = target - 442;
        NSString *price = priceOf(TIP_PRODUCTS[i]);
        if (spoken) return price ? [NSString stringWithFormat:@"%@, %@", text[S_TIP], price] : [NSString stringWithFormat:@"%@ %d", text[S_TIP], i + 1];
        return price ? [NSString stringWithFormat:@"%@ %@", TIP_HEARTS[i], price] : TIP_HEARTS[i];
    }
    return text[target == 445 ? S_RESTORE : S_CANCEL];
}

- (NSString *)supportStatus {
    if (storeStatus) return text[storeStatus];
    if (productsRequest) return text[S_STORE_WAIT];
    if (productsAsked && products.count == 0) return text[S_STORE_OFF];
    return nil;
}

- (void)drawSupport {
    [cDim setFill];
    UIRectFillUsingBlendMode(self.bounds, kCGBlendModeNormal);
    [self layoutSupport];
    CGFloat h = supportRowH;
    fillRect(supportX, supportTop, supportX + supportW, supportTop + h * SUPPORT_PANEL_ROWS, cPanel, h * 0.3);
    CGFloat cx = supportX + supportW / 2;
    NSString *title = text[supporter ? S_SUPPORTER : S_SUPPORT];
    drawText(title, cx, supportTop + h * 0.75, fit(title, h * 0.5, supportW * 0.9), cKeyText, 1);
    drawText(text[S_SUPPORT_FREE], cx, supportTop + h * 1.6, fit(text[S_SUPPORT_FREE], h * 0.32, supportW * 0.9), cMuted, 0);
    CGFloat perkWidth = supportW * 0.9, perkSize = h * 0.42;
    NSArray *perks = wrapInTwo(text[S_SUPPORT_PERKS], perkSize, 1, perkWidth);
    for (NSString *line in perks) {
        CGFloat width = textWidth(line, perkSize, 1);
        if (width > perkWidth) perkSize *= perkWidth / width;
    }
    CGFloat perkY = supportTop + h * (perks.count == 1 ? 2.45 : 2.2);
    for (NSString *line in perks) {
        drawText(line, cx, perkY, perkSize, cKeyText, 1);
        perkY += h * 0.55;
    }
    CGFloat inset = h * 0.08;
    for (int target = 441; target <= 446; target++) {
        CGRect r = [self supportRect:target];
        if (target == 441 && supporter) {
            [self drawThemeRow:r];
            continue;
        }
        BOOL buy = target == 441 && !supporter;
        fillRect(r.origin.x, r.origin.y + inset, CGRectGetMaxX(r), CGRectGetMaxY(r) - inset, buy ? cAccent : cKey, h * 0.25);
        NSString *label = [self supportLabel:target spoken:NO];
        int glyph = buy ? G_HEART : target == 445 ? G_RESTORE : target == 446 ? G_CLOSE : G_NONE;
        drawLabel(label, glyph, r, h * 0.4, buy ? cBg : cKeyText, buy ? 1 : 0);
    }
    NSString *status = [self supportStatus];
    if (status) drawText(status, cx, supportTop + h * (SUPPORT_BUTTONS_TOP + 3.4), fit(status, h * 0.34, supportW * 0.9), storeStatus == S_THANKS ? cAccent : cMuted, 0);
#if TARGET_OS_TV
    NSArray *targets = [self supportTargets];
    supportCursor = MAX(0, MIN((int)targets.count - 1, supportCursor));
    [self drawRing:CGRectInset([self supportRect:[targets[supportCursor] intValue]], 0, inset)];
#endif
}

- (int)supportTargetAt:(CGPoint)p {
    [self layoutSupport];
    if (p.x < supportX || p.x > supportX + supportW || p.y < supportTop || p.y > supportTop + supportRowH * SUPPORT_PANEL_ROWS) return 446;
    for (NSNumber *number in [self supportTargets]) if (CGRectContainsPoint([self supportRect:number.intValue], p)) return number.intValue;
    return 440;
}

- (void)supportAction:(int)t {
    if (t >= 460 && t < 460 + THEMES && themeOpen(t - 460)) [self setTheme:t - 460];
    else if (t == 441 && !supporter) [store buy:SUPPORTER_PRODUCT];
    else if (t >= 442 && t < 442 + TIPS) [store buy:TIP_PRODUCTS[t - 442]];
    else if (t == 445) [store restore];
    else if (t == 446) [self closeSupport];
}

- (void)startGame:(int)level {
    if (pendingLevel >= 0) return;
    menuOpen = NO;
    menuPage = PAGE_MAIN;
    statsOpen = NO;
    supportOpen = NO;
    idle = NO;
    int kind = supporter ? menuKind : -1;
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

- (void)openMenu {
    menuOpen = YES;
    menuPage = PAGE_MAIN;
    variantsOpen = NO;
    menuCursor = 0;
    game_pause(&game, nowMs());
    [self stopTimer];
    [self setNeedsDisplay];
    UIAccessibilityPostNotification(UIAccessibilityScreenChangedNotification, nil);
}

- (void)closeMenu {
    menuOpen = NO;
    menuPage = PAGE_MAIN;
    statsOpen = NO;
    supportOpen = NO;
    variantsOpen = NO;
    idle = NO;
    awake_input(nowMs());
    [self resumeIfAllowed];
    UIAccessibilityPostNotification(UIAccessibilityScreenChangedNotification, nil);
}

- (void)moveSelection:(int)dir {
    if (!game.active || game_over(&game)) return;
    int n = game.n;
    int i = game.selected < 0 ? 0 : game.selected;
    int r = i / n, c = i % n;
    if (dir == 0) r = (r + n - 1) % n;
    else if (dir == 1) r = (r + 1) % n;
    else if (dir == 2) c = (c + n - 1) % n;
    else c = (c + 1) % n;
    game_select(&game, r * n + c);
    [self setNeedsDisplay];
}

- (CGRect)targetRect:(int)t {
    if (t < 100) return CGRectMake(boardX + (t % game.n) * cell, boardY + (t / game.n) * cell, cell, cell);
    if (t < 109) return CGRectMake(keyX[t - 100], keyY[t - 100], keyW, keyH);
    if (t < 200 + TOOLS) return CGRectMake(toolX[t - 200], toolY, toolW, toolH);
    if (t == ROW_TARGET) return [self rowRect];
    return CGRectMake(topX + topW - topH * 0.9, topY, topH * 0.9, topH);
}

- (int)neighborOf:(int)from dir:(int)dir {
    CGRect a = [self targetRect:from];
    CGFloat ax = CGRectGetMidX(a), ay = CGRectGetMidY(a);
    int best = from;
    CGFloat bestScore = 1e9;
    BOOL row = [self rowAction] != ROW_NONE;
    for (int t = 0; t <= ROW_TARGET; t++) {
        if (t == from || (t >= game.size && t < 100) || (t >= 100 + game.n && t < 200) || (t >= 200 + TOOLS && t < 300) || t == 301 || t == 302 || (t == ROW_TARGET && !row)) continue;
        CGRect b = [self targetRect:t];
        CGFloat dx = CGRectGetMidX(b) - ax, dy = CGRectGetMidY(b) - ay;
        CGFloat primary = dir == 0 ? -dy : dir == 1 ? dy : dir == 2 ? -dx : dx;
        CGFloat secondary = fabs(dir < 2 ? dx : dy);
        if (primary < cell * 0.4) continue;
        CGFloat score = primary + secondary * 2;
        if (score < bestScore) {
            bestScore = score;
            best = t;
        }
    }
    return best;
}

- (void)drawRing:(CGRect)r {
    CGContextRef c = UIGraphicsGetCurrentContext();
    CGFloat w = cell * 0.08;
    strokeSetup(c, cAccent, w);
    CGContextAddPath(c, [UIBezierPath bezierPathWithRoundedRect:CGRectInset(r, w * 0.6, w * 0.6) cornerRadius:w * 1.5].CGPath);
    CGContextStrokePath(c);
}

- (void)moveCursor:(int)dir {
    if (pendingLevel >= 0) return;
    if ([self overlay]) {
        if (statsOpen) return;
        if (supportOpen) {
            supportCursor = MAX(0, MIN((int)[self supportTargets].count - 1, supportCursor + (dir == 0 || dir == 2 ? -1 : 1)));
            [self setNeedsDisplay];
            return;
        }
        [self layoutMenu];
        menuCursor = MAX(0, MIN([self menuFlatCount] - 1, menuCursor + (dir == 0 || dir == 2 ? -1 : 1)));
    } else {
        cursor = [self neighborOf:cursor dir:dir];
    }
    [self setNeedsDisplay];
}

- (void)swipe:(UISwipeGestureRecognizer *)g {
    UISwipeGestureRecognizerDirection d = g.direction;
    [self moveCursor:d == UISwipeGestureRecognizerDirectionUp ? 0 : d == UISwipeGestureRecognizerDirectionDown ? 1 : d == UISwipeGestureRecognizerDirectionLeft ? 2 : 3];
}

- (BOOL)handlePress:(UIPress *)press {
    int dir = -1, digit = 0, tool = 0;
    BOOL select = NO, menu = NO, play = NO, escape = NO;
    UIKey *key = press.key;
    if (key) {
        UIKeyboardHIDUsage u = key.keyCode;
        if (u >= UIKeyboardHIDUsageKeyboard1 && u <= UIKeyboardHIDUsageKeyboard9) digit = (int)(u - UIKeyboardHIDUsageKeyboard1 + 1);
        else if (u >= UIKeyboardHIDUsageKeypad1 && u <= UIKeyboardHIDUsageKeypad9) digit = (int)(u - UIKeyboardHIDUsageKeypad1 + 1);
        else if (u == UIKeyboardHIDUsageKeyboardUpArrow) dir = 0;
        else if (u == UIKeyboardHIDUsageKeyboardDownArrow) dir = 1;
        else if (u == UIKeyboardHIDUsageKeyboardLeftArrow) dir = 2;
        else if (u == UIKeyboardHIDUsageKeyboardRightArrow) dir = 3;
        else if (u == UIKeyboardHIDUsageKeyboardDeleteOrBackspace || u == UIKeyboardHIDUsageKeyboardDeleteForward) tool = 201;
        else if (u == UIKeyboardHIDUsageKeyboardU) tool = key.modifierFlags & UIKeyModifierShift ? REDO_KEY : 200;
        else if (u == UIKeyboardHIDUsageKeyboardZ && (key.modifierFlags & UIKeyModifierCommand)) tool = key.modifierFlags & UIKeyModifierShift ? REDO_KEY : 200;
        else if (u == UIKeyboardHIDUsageKeyboardN) tool = 202;
        else if (u == UIKeyboardHIDUsageKeyboardF) tool = 203;
        else if (u == UIKeyboardHIDUsageKeyboardH) tool = 204;
        else if (u == UIKeyboardHIDUsageKeyboardC) tool = 205;
        else if (u == UIKeyboardHIDUsageKeyboardEscape) escape = YES;
        else if (u == UIKeyboardHIDUsageKeyboardReturnOrEnter || u == UIKeyboardHIDUsageKeyboardSpacebar) select = YES;
        else return NO;
    } else {
        switch (press.type) {
            case UIPressTypeUpArrow: dir = 0; break;
            case UIPressTypeDownArrow: dir = 1; break;
            case UIPressTypeLeftArrow: dir = 2; break;
            case UIPressTypeRightArrow: dir = 3; break;
            case UIPressTypeSelect: select = YES; break;
            case UIPressTypeMenu: menu = YES; break;
            case UIPressTypePlayPause: play = YES; break;
            default: return NO;
        }
    }
    if (pendingLevel >= 0) return !menu;
    [self input];
    if ([self overlay]) {
        if (statsOpen) {
            if (select || menu || escape || play) {
                [self closeStats];
                return YES;
            }
            return dir >= 0;
        }
        if (supportOpen) {
            if (dir >= 0) [self moveCursor:dir];
            else if (select) [self supportAction:[[self supportTargets][MIN(supportCursor, (int)[self supportTargets].count - 1)] intValue]];
            else if (menu || escape || play) [self closeSupport];
            else return NO;
            return YES;
        }
        if (dir >= 0) {
            [self moveCursor:dir];
            return YES;
        }
        if (select) {
            [self layoutMenu];
            [self menuAction:[self menuFlatTarget:menuCursor]];
            return YES;
        }
        if ((menu || escape) && variantsOpen) {
            [self menuAction:453];
            return YES;
        }
        if ((menu || escape) && menuPage != PAGE_MAIN) {
            [self menuAction:MENU_BACK];
            return YES;
        }
        if ((menu || escape || play) && [self cancellable]) {
            [self closeMenu];
            return YES;
        }
        return !menu;
    }
    if (digit) {
        [self act:99 + digit];
        return YES;
    }
    if (tool) {
        [self act:tool];
        return YES;
    }
    if (escape) {
        if (colorMode) [self act:205];
        else if (game.sticky) [self act:99 + game.sticky];
        else [self openMenu];
        return YES;
    }
    if (play) {
        [self openMenu];
        return YES;
    }
#if TARGET_OS_TV
    if (dir >= 0) {
        [self moveCursor:dir];
        return YES;
    }
    if (select) {
        if (cursor < 100) [self finish:game_tap(&game, cursor)];
        else [self act:cursor];
        return YES;
    }
#else
    if (dir >= 0) {
        [self moveSelection:dir];
        return YES;
    }
#endif
    return NO;
}

- (NSString *)clockString:(int64_t)ms {
    int64_t sec = ms / 1000, min = sec / 60;
    sec %= 60;
    int64_t hour = min / 60;
    min %= 60;
    return hour > 0 ? [NSString stringWithFormat:@"%lld:%02lld:%02lld", hour, min, sec] : [NSString stringWithFormat:@"%lld:%02lld", min, sec];
}

- (NSString *)levelName:(int)level {
    return text[level < 4 ? level : S_MASTER];
}

- (NSString *)levelText {
    NSString *name = [self levelName:game.level];
    return game.rating > 0 ? [NSString stringWithFormat:@"%@ %@", name, [NSString localizedStringWithFormat:@"%.1f", game.rating / 10.0]] : name;
}

- (int)menuGlyph:(int)target {
    if (target == 413) return G_HEART;
    if (target == 418) return G_STAR;
    if (target == 412) return G_SHARE;
    if (target == MENU_NEW) return G_PLUS;
    if (target == 411) return G_CHART;
    if (target == 409) return G_CALENDAR;
    if (target == MENU_SETTINGS) return G_GEAR;
    if (target == MENU_BOARD) return G_TROPHY;
    if (target == 407 || target == MENU_CLASSIC) return G_PLAY;
    if (target == MENU_BACK) return G_BACK;
    if (target == 406) return G_RESTORE;
    if (target == 405) return G_EYE;
    if (target == 408) return G_CLOCK;
    if (target == 419) return G_HEART;
    return G_NONE;
}

- (NSString *)menuLabel:(int)target {
    if (target < 405) return [self levelName:target - 400];
    if (target >= 470 && target < 470 + SUDOKU_LEVELS) return text[S_RESUME];
    if (target == 405) return [NSString stringWithFormat:@"%@: %@", text[S_ERRORS], text[game.showErrors ? S_ON : S_OFF]];
    if (target == 408) return [NSString stringWithFormat:@"%@: %@", text[S_TIMER], text[showTimer ? S_ON : S_OFF]];
    if (target == 419) return [NSString stringWithFormat:@"%@: %@", text[S_LIMIT], game.limited ? [NSString stringWithFormat:@"%d", GAME_MISTAKES] : text[S_OFF]];
    if (target == 409) return text[S_DAILY];
    if (target == MENU_CLASSIC) return text[S_PLAY];
    if (target == MENU_NEW) return text[S_NEW];
    if (target == MENU_SETTINGS) return text[S_SETTINGS];
    if (target == MENU_BACK) return text[S_CANCEL];
    if (target == MENU_BOARD) return text[S_LEADERBOARD];
    if (target == 417) return text[S_VARIANTS];
    if (target >= 450 && target <= 452) return text[S_VARIANT_NAME + VARIANT_ORDER[target - 450]];
    if (target == 411) return text[S_STATS];
    if (target == 412) return text[S_SHARE];
    if (target == 413) return text[supporter ? S_SUPPORTER : S_SUPPORT];
    if (target == 418) return text[S_RATE];
    if (target == 441) return text[S_THEME];
    if (target >= 460 && target < 460 + THEMES) return text[S_THEME_NAME + target - 460];
    if (target == 415 || target == 416) return text[target == 415 ? S_PREV_DAY : S_NEXT_DAY];
    return text[target == 406 ? S_RESTART : S_CANCEL];
}

- (BOOL)isAccessibilityElement {
    return NO;
}

- (BoardElement *)axElement:(int)key frame:(CGRect)frame label:(NSString *)label value:(NSString *)value traits:(UIAccessibilityTraits)traits {
    if (!axElements) axElements = [NSMutableDictionary dictionary];
    BoardElement *e = axElements[@(key)];
    if (!e) {
        e = [[BoardElement alloc] initWithAccessibilityContainer:self];
        e.target = key;
        axElements[@(key)] = e;
    }
    e.accessibilityFrameInContainerSpace = frame;
    e.accessibilityLabel = label;
    e.accessibilityValue = value;
    e.accessibilityTraits = traits;
    return e;
}

- (NSString *)cellValue:(int)i {
    int v = game.value[i];
    if (v != 0) {
        BOOL wrong = game_conflict(&game, i) || game_wrong(&game, i);
        NSString *digit = wrong ? [NSString stringWithFormat:@"%@, %@", DIGITS[v], text[S_WRONG]] : DIGITS[v];
        if (game.color[i]) digit = [NSString stringWithFormat:@"%@, %@ %d", digit, text[S_COLOR], game.color[i]];
        NSString *cage = [self cageLabel:i];
        return cage ? [NSString stringWithFormat:@"%@, %@", digit, cage] : digit;
    }
    NSMutableArray *parts = [NSMutableArray array];
    if (game.notes[i] != 0) {
        NSMutableString *notes = [NSMutableString stringWithString:text[S_NOTE]];
        for (int d = 1; d <= 9; d++) if (game.notes[i] & sudoku_bit(d)) [notes appendFormat:@" %d", d];
        [parts addObject:notes];
    }
    if (game.corner[i] != 0) {
        NSMutableString *corner = [NSMutableString stringWithString:text[S_CORNER]];
        for (int d = 1; d <= 9; d++) if (game.corner[i] & sudoku_bit(d)) [corner appendFormat:@" %d", d];
        [parts addObject:corner];
    }
    if (game.color[i] != 0) [parts addObject:[NSString stringWithFormat:@"%@ %d", text[S_COLOR], game.color[i]]];
    NSString *cage = [self cageLabel:i];
    if (cage) [parts addObject:cage];
    return parts.count ? [parts componentsJoinedByString:@", "] : nil;
}

- (NSString *)cageLabel:(int)i {
    if (!variant || !variant_cage_head(&variant->shape, i)) return nil;
    return [text[S_CAGE] stringByReplacingOccurrencesOfString:@"#" withString:@(variant->shape.cageSum[variant->shape.cageOf[i]]).stringValue];
}

- (NSArray *)accessibilityElements {
    NSMutableArray *list = [NSMutableArray array];
    if (pendingLevel >= 0) {
        [list addObject:[self axElement:420 frame:self.bounds label:text[S_PREPARING] value:nil traits:UIAccessibilityTraitStaticText]];
        return list;
    }
    if ([self overlay]) {
        if (statsOpen) {
            [self layoutStats];
            CGRect close = [self statsCloseRect];
            [list addObject:[self axElement:430 frame:CGRectMake(statsX, statsTop, statsW, close.origin.y - statsTop) label:[self statsSummary] value:nil traits:UIAccessibilityTraitStaticText]];
            [list addObject:[self axElement:431 frame:close label:text[S_CANCEL] value:nil traits:UIAccessibilityTraitButton]];
            return list;
        }
        if (supportOpen) {
            [self layoutSupport];
            NSString *info = [NSString stringWithFormat:@"%@. %@. %@", text[supporter ? S_SUPPORTER : S_SUPPORT], text[S_SUPPORT_FREE], text[S_SUPPORT_PERKS]];
            [list addObject:[self axElement:440 frame:CGRectMake(supportX, supportTop, supportW, supportRowH * (SUPPORT_BUTTONS_TOP - 0.1)) label:info value:nil traits:UIAccessibilityTraitHeader]];
            for (NSNumber *number in [self supportTargets]) {
                int target = number.intValue;
                [list addObject:[self axElement:target frame:[self supportRect:target] label:[self supportLabel:target spoken:YES] value:nil traits:target == 460 + activeTheme() ? UIAccessibilityTraitButton | UIAccessibilityTraitSelected : UIAccessibilityTraitButton]];
            }
            NSString *status = [self supportStatus];
            if (status) [list addObject:[self axElement:447 frame:CGRectMake(supportX, supportTop + supportRowH * (SUPPORT_BUTTONS_TOP + 3), supportW, supportRowH * 0.8) label:status value:nil traits:UIAccessibilityTraitStaticText | UIAccessibilityTraitUpdatesFrequently]];
            return list;
        }
        [self layoutMenu];
        [list addObject:[self axElement:410 frame:CGRectMake(menuX, menuTop, menuW, menuTitleH) label:[[self titleTexts] componentsJoinedByString:@". "] value:nil traits:UIAccessibilityTraitHeader]];
        for (int row = 0; row < menuRows; row++) {
            for (int item = 0; item < menuItemCount[row]; item++) {
                int target = menuItems[row][item];
                UIAccessibilityTraits traits = target == 441 ? UIAccessibilityTraitStaticText : [self menuEnabled:target] ? UIAccessibilityTraitButton : UIAccessibilityTraitButton | UIAccessibilityTraitNotEnabled;
                if (target == 460 + activeTheme()) traits |= UIAccessibilityTraitSelected;
                NSString *label = target >= 470 && target < 470 + SUDOKU_LEVELS ? [NSString stringWithFormat:@"%@, %@", text[S_RESUME], [self levelName:target - 470]] : [self menuLabel:target];
                [list addObject:[self axElement:target frame:[self menuItemRect:row item:item] label:label value:nil traits:traits]];
            }
        }
        return list;
    }
    [self syncLayout];
    BOOL playable = game.active && !game_over(&game);
    NSString *level = variant ? [NSString stringWithFormat:@"%@, %@", [self gameName], [self levelText]] : [self levelText];
    NSString *top = game.active ? (showTimer ? [NSString stringWithFormat:@"%@, %@", level, [self clockString:game_time(&game, nowMs())]] : level) : @"";
    if (game.active && game.limited) top = [NSString stringWithFormat:@"%@, %@", top, [self mistakesLine]];
    [list addObject:[self axElement:301 frame:CGRectMake(topX, topY, topW - topH * 0.9, topH) label:top value:nil traits:UIAccessibilityTraitStaticText | UIAccessibilityTraitUpdatesFrequently]];
    [list addObject:[self axElement:300 frame:[self targetRect:300] label:text[S_NEW] value:nil traits:UIAccessibilityTraitButton]];
    if (game.active && game_hint_active(&game)) {
        NSString *message = [self hintMessage];
        if (game.hintKind == HINT_PLACE) message = [NSString stringWithFormat:@"%@. %@", message, text[S_AGAIN]];
        if ([self explainable]) message = [NSString stringWithFormat:@"%@. %@", message, text[S_EXPLAIN]];
        [list addObject:[self axElement:302 frame:CGRectMake(msgX, msgY, msgW, msgH) label:message value:nil traits:[self explainable] ? UIAccessibilityTraitButton : UIAccessibilityTraitStaticText]];
    }
    if ([self rowAction] != ROW_NONE) [list addObject:[self axElement:ROW_TARGET frame:CGRectMake(msgX, msgY, msgW, msgH) label:[self rowLabel] value:nil traits:UIAccessibilityTraitButton]];
    for (int i = 0; i < game.size; i++) {
        NSString *label = [NSString stringWithFormat:@"%@ %d, %@ %d", text[S_ROWLABEL], i / game.n + 1, text[S_COLLABEL], i % game.n + 1];
        UIAccessibilityTraits traits = UIAccessibilityTraitButton;
        if (i == game.selected) traits |= UIAccessibilityTraitSelected;
        if (!playable) traits |= UIAccessibilityTraitNotEnabled;
        [list addObject:[self axElement:i frame:[self targetRect:i] label:label value:game.active ? [self cellValue:i] : nil traits:traits]];
    }
    for (int d = 1; d <= game.n; d++) {
        if (colorMode) {
            UIAccessibilityTraits traits = UIAccessibilityTraitButton;
            if (d <= 7 && game.brush == (d <= 6 ? d : 0)) traits |= UIAccessibilityTraitSelected;
            if (!playable || d > 7) traits |= UIAccessibilityTraitNotEnabled;
            NSString *label = d <= 6 ? [NSString stringWithFormat:@"%@ %d", text[S_COLOR], d] : d == 7 ? text[S_ERASE] : @"";
            [list addObject:[self axElement:99 + d frame:[self targetRect:99 + d] label:label value:nil traits:traits]];
            continue;
        }
        int left = game.active ? MAX(0, game_remaining(&game, d)) : game.n;
        UIAccessibilityTraits traits = UIAccessibilityTraitButton;
        if (d == game.sticky) traits |= UIAccessibilityTraitSelected;
        if (!playable || left == 0) traits |= UIAccessibilityTraitNotEnabled;
        NSString *value = [text[S_LEFT] stringByReplacingOccurrencesOfString:@"#" withString:[NSString stringWithFormat:@"%d", left]];
        [list addObject:[self axElement:99 + d frame:[self targetRect:99 + d] label:DIGITS[d] value:value traits:traits]];
    }
    for (int i = 0; i < TOOLS; i++) {
        BOOL on = (i == 2 && game.noteMode) || (i == 4 && game.active && game_hint_active(&game) && game.hintKind == HINT_PLACE) || (i == 5 && colorMode);
        BOOL enabled = playable && (i != 0 || game.histCount > 0);
        UIAccessibilityTraits traits = UIAccessibilityTraitButton;
        if (on) traits |= UIAccessibilityTraitSelected;
        if (!enabled) traits |= UIAccessibilityTraitNotEnabled;
        [list addObject:[self axElement:200 + i frame:[self targetRect:200 + i] label:[self toolLabel:i] value:nil traits:traits]];
    }
    return list;
}

- (void)activateTarget:(int)t {
    if (pendingLevel >= 0 || t < 0) return;
    [self input];
    if ([self overlay]) {
        if (statsOpen) {
            if (t == 431) [self closeStats];
        } else if (supportOpen) {
            if (t > 440 && t < 447) [self supportAction:t];
        } else if (t >= 400 && t != 410 && t != 420) [self menuAction:t];
        return;
    }
    if (t < 100) [self finish:game_tap(&game, t)];
    else if (t == 302) {
        if ([self explainable]) [self act:t];
    } else if (t >= 100) [self act:t];
}

- (CGPoint)menuPointOf:(int)target {
    [self layoutMenu];
    CGRect r = [self menuRectOf:target];
#ifdef SELFTEST
    if (CGRectIsEmpty(r) && !variantsOpen) {
        BOOL levels = (target >= 400 && target < 405) || (target >= 470 && target < 475) || target == 415 || target == 416 || target == 417 || target == 406 || target == MENU_CLASSIC;
        BOOL settings = target == 405 || target == 408 || target == 419 || target == MENU_BOARD || (target >= 460 && target < 460 + THEMES);
        menuPage = levels ? PAGE_LEVELS : settings ? PAGE_SETTINGS : PAGE_MAIN;
        [self layoutMenu];
        r = [self menuRectOf:target];
    }
#endif
    return CGPointMake(CGRectGetMidX(r), CGRectGetMidY(r));
}

#ifdef SELFTEST
- (void)axDump:(int)step {
    if (!getenv("BARESUDOKU_AXDUMP")) return;
    for (BoardElement *e in [self accessibilityElements]) {
        CGRect f = e.accessibilityFrameInContainerSpace;
        fprintf(stderr, "ax %d: %d [%s] [%s] traits=%llu frame=%.0f,%.0f %.0fx%.0f\n", step, e.target, e.accessibilityLabel.UTF8String, e.accessibilityValue.UTF8String ?: "", (unsigned long long)e.accessibilityTraits, f.origin.x, f.origin.y, f.size.width, f.size.height);
    }
}

- (void)press:(CGPoint)p {
    [self downAt:p];
    [self upAt:p];
}

- (CGPoint)cellPoint:(int)i {
    return CGPointMake(boardX + (i % game.n + 0.5) * cell, boardY + (i / game.n + 0.5) * cell);
}

- (void)selftest:(NSNumber *)stepNumber {
    int step = stepNumber.intValue;
    if (step == 0) [self press:[self menuPointOf:400]];
    else if (step == 1) [self press:CGPointMake(keyX[2] + keyW / 2, keyY[2] + keyH / 2)];
    else if (step == 2) [self press:[self cellPoint:0]];
    else if (step == 3) [self press:CGPointMake(toolX[2] + toolW / 2, toolY + toolH / 2)];
    else if (step == 4) [self press:[self cellPoint:1]];
    else if (step == 5) [self press:CGPointMake(toolX[4] + toolW / 2, toolY + toolH / 2)];
    else if (step == 6) [self press:CGPointMake(topX + topW - topH * 0.45, topY + topH / 2)];
    else if (step == 7) [self press:[self menuPointOf:407]];
    NSLog(@"selftest %d: active=%d pending=%d sel=%d sticky=%d note=%d v0=%d given0=%d n1=%d given1=%d hint=%d menu=%d rows=%d", step, game.active, pendingLevel, game.selected, game.sticky, game.noteMode, game.value[0], game.given[0], game.notes[1], game.given[1], game.hintKind, menuOpen, menuRows);
    if (step < 7) [self performSelector:@selector(selftest:) withObject:@(step + 1) afterDelay:1.5];
}

- (void)solveTest:(NSNumber *)stepNumber {
    int step = stepNumber.intValue;
    if (step == 0) [self press:[self menuPointOf:400]];
    else if (game.active && !game.solved && pendingLevel < 0) {
        CGPoint hint = CGPointMake(toolX[4] + toolW / 2, toolY + toolH / 2);
        [self press:hint];
        [self press:hint];
    }
    NSLog(@"solvetest %d: active=%d solved=%d", step, game.active, game.solved);
    if (!game.solved && step < 400) [self performSelector:@selector(solveTest:) withObject:@(step + 1) afterDelay:0.3];
}

- (void)themesTest:(NSNumber *)stepNumber {
    int step = stepNumber.intValue;
    if (pendingLevel >= 0) {
        [self performSelector:@selector(themesTest:) withObject:stepNumber afterDelay:0.5];
        return;
    }
    if (step == 0) { setSupporter(YES); [self applyTheme]; [self press:[self menuPointOf:401]]; }
    else if (step == 1) { [self press:CGPointMake(topX + topW - topH * 0.45, topY + topH / 2)]; [self press:[self menuPointOf:MENU_SETTINGS]]; [self snapshot:@"themes-settings"]; }
    else if (step <= 4) { [self setTheme:NAVY + step - 2]; [self press:[self menuPointOf:MENU_BACK]]; [self press:[self menuPointOf:407]]; [self press:CGPointMake(boardX + cell * 4.5, boardY + cell * 4.5)]; [self snapshot:[NSString stringWithFormat:@"themes-%d", NAVY + step - 2]]; [self press:CGPointMake(topX + topW - topH * 0.45, topY + topH / 2)]; [self press:[self menuPointOf:MENU_SETTINGS]]; }
    NSLog(@"themestest %d: theme=%d page=%d menu=%d", step, theme, menuPage, menuOpen);
    if (step < 4) [self performSelector:@selector(themesTest:) withObject:@(step + 1) afterDelay:1.0];
}

- (void)supportTest:(NSNumber *)stepNumber {
    int step = stepNumber.intValue;
    CGPoint menuButton = CGPointMake(topX + topW - topH * 0.45, topY + topH / 2);
    if (step == 0) { [self snapshot:@"support-0-menu"]; [self press:[self menuPointOf:413]]; }
    else if (step == 1) [self snapshot:@"support-1"];
    else if (step == 2) { [self layoutSupport]; CGRect r = [self supportRect:446]; [self press:CGPointMake(CGRectGetMidX(r), CGRectGetMidY(r))]; }
    else if (step == 3) { setSupporter(YES); [self applyTheme]; [self press:[self menuPointOf:413]]; [self layoutSupport]; CGRect r = [self supportRect:461]; [self press:CGPointMake(CGRectGetMidX(r), CGRectGetMidY(r))]; [self snapshot:@"support-2-supporter"]; }
    else if (step == 4) { [self closeSupport]; [self press:[self menuPointOf:409]]; [self press:[self menuPointOf:415]]; [self snapshot:@"support-3-archive"]; }
    else if (step == 5) [self press:[self menuPointOf:401]];
    else if (step == 6) [self snapshot:@"support-4-board"];
    else if (step == 7) { [self press:menuButton]; [self snapshot:@"support-5-menu"]; }
    NSLog(@"supporttest %d: menu=%d support=%d supporter=%d theme=%d day=%@ daily=%@ archive=%d status=%@", step, menuOpen, supportOpen, supporter, theme, dailyDay, dailyDate, dailyArchive, [self supportStatus]);
    [self axDump:step];
    if (step < 7) [self performSelector:@selector(supportTest:) withObject:@(step + 1) afterDelay:1.5];
}

- (void)variants:(NSNumber *)stepNumber {
    int step = stepNumber.intValue;
    if (pendingLevel >= 0) {
        [self performSelector:@selector(variants:) withObject:stepNumber afterDelay:0.5];
        return;
    }
    if (step == 0) setSupporter(YES);
    static const int menuSteps[3][2] = {{450, 401}, {451, 402}, {452, 400}};
    CGPoint hint = CGPointMake(toolX[4] + toolW / 2, toolY + toolH / 2);
    int round = step / 5, phase = step % 5;
    if (round < 3) {
        if (phase == 0) { if (!menuOpen) [self press:CGPointMake(topX + topW - topH * 0.45, topY + topH / 2)]; [self press:[self menuPointOf:417]]; }
        else if (phase == 1) [self press:[self menuPointOf:menuSteps[round][0]]];
        else if (phase == 2) [self press:[self menuPointOf:menuSteps[round][1]]];
        else if (phase == 3) { [self press:hint]; [self snapshot:[NSString stringWithFormat:@"v%d-hint", round]]; [self axDump:step]; }
        else { [self press:hint]; [self press:CGPointMake(toolX[3] + toolW / 2, toolY + toolH / 2)]; [self snapshot:[NSString stringWithFormat:@"v%d-notes", round]]; }
    }
    NSLog(@"variants %d: kind=%d size=%d n=%d active=%d hint=%d menu=%d variantsOpen=%d", step, variant ? variant->shape.kind : -1, game.size, game.n, game.active, game.hintKind, menuOpen, variantsOpen);
    if (step < 14) [self performSelector:@selector(variants:) withObject:@(step + 1) afterDelay:1.0];
}

- (void)snapshot:(NSString *)name {
    const char *dir = getenv("BARESUDOKU_SHOTS");
    if (!dir) return;
    UIGraphicsImageRendererFormat *format = [UIGraphicsImageRendererFormat defaultFormat];
    format.scale = self.traitCollection.displayScale;
    format.opaque = YES;
    UIGraphicsImageRenderer *renderer = [[UIGraphicsImageRenderer alloc] initWithSize:self.bounds.size format:format];
    NSData *png = [renderer PNGDataWithActions:^(UIGraphicsImageRendererContext *context) { [self drawRect:self.bounds]; }];
    [png writeToFile:[NSString stringWithFormat:@"%s/%@.png", dir, name] atomically:YES];
}

- (void)demo:(NSNumber *)stepNumber {
    int step = stepNumber.intValue;
    int given = 0;
    while (given < 80 && game.given[given] == 0) given++;
    CGPoint hint = CGPointMake(toolX[4] + toolW / 2, toolY + toolH / 2);
    if (step == 0) { self.window.overrideUserInterfaceStyle = UIUserInterfaceStyleLight; [self applyTheme]; [self press:[self menuPointOf:402]]; }
    else if (step <= 12) [self press:hint];
    else if (step == 13) { [self press:[self cellPoint:given]]; [self snapshot:@"1-board"]; }
    else if (step == 14) {
        demoDigit = 1;
        for (int d = 2; d <= 9; d++) if (game_remaining(&game, d) > game_remaining(&game, demoDigit)) demoDigit = d;
        [self press:[self cellPoint:given]];
        [self press:CGPointMake(keyX[demoDigit - 1] + keyW / 2, keyY[demoDigit - 1] + keyH / 2)];
        [self snapshot:@"2-lock"];
    }
    else if (step == 15) { [self press:CGPointMake(keyX[demoDigit - 1] + keyW / 2, keyY[demoDigit - 1] + keyH / 2)]; [self press:hint]; [self snapshot:@"3-hint"]; }
    else if (step == 16) { [self press:CGPointMake(topX + topW - topH * 0.45, topY + topH / 2)]; [self snapshot:@"4-menu"]; }
    else if (step == 17) [self press:[self menuPointOf:407]];
    else if (step == 18) self.window.overrideUserInterfaceStyle = UIUserInterfaceStyleDark;
    else if (step == 19) { [self applyTheme]; [self snapshot:@"5-dark"]; }
    NSLog(@"demo %d: sel=%d sticky=%d hint=%d menu=%d size=%.0fx%.0f", step, game.selected, game.sticky, game.hintKind, menuOpen, self.bounds.size.width, self.bounds.size.height);
    [self axDump:step];
    if (step < 19) [self performSelector:@selector(demo:) withObject:@(step + 1) afterDelay:1.5];
}

- (void)crossTest:(NSNumber *)stepNumber {
    int step = stepNumber.intValue;
    CGPoint hint = CGPointMake(toolX[4] + toolW / 2, toolY + toolH / 2);
    int crossed = 0;
    for (int i = 0; i < 81; i++) if (game.hintCross[i]) crossed++;
    BOOL showing = game.active && game_hint_active(&game) && game.hintKind == HINT_PLACE;
    if (step == 0) { self.window.overrideUserInterfaceStyle = getenv("BARESUDOKU_DARK") ? UIUserInterfaceStyleDark : UIUserInterfaceStyleLight; [self applyTheme]; [self press:[self menuPointOf:400 + atoi(getenv("BARESUDOKU_LEVEL") ?: "2")]]; }
    else if (showing && crossed) { [self snapshot:@"cross-hint"]; [self axDump:step]; }
    else if (game.active && !game.solved && pendingLevel < 0) [self press:hint];
    NSLog(@"crosstest %d: hint=%d crossed=%d tech=%d unit=%d", step, game.hintKind, crossed, game.hintTech, game.hintUnit);
    if (!(showing && crossed) && (step == 0 || pendingLevel >= 0 || !game.solved) && step < 400) [self performSelector:@selector(crossTest:) withObject:@(step + 1) afterDelay:step == 0 ? 1.5 : 0.2];
}

- (void)livesTest:(NSNumber *)stepNumber {
    int step = stepNumber.intValue;
    if (step == 0) {
        self.window.overrideUserInterfaceStyle = getenv("BARESUDOKU_DARK") ? UIUserInterfaceStyleDark : UIUserInterfaceStyleLight;
        [self applyTheme];
        if (!menuOpen) [self openMenu];
        if (!game.limited) [self press:[self menuPointOf:419]];
        [self snapshot:@"lives-menu"];
        [self press:[self menuPointOf:400]];
    } else if (game.active && pendingLevel < 0 && !game_over(&game) && game.mistakes < GAME_MISTAKES) {
        int empty = 0;
        while (empty < 80 && game.value[empty] != 0) empty++;
        int d = 1;
        while (d < 9 && (d == game.solution[empty] || game_remaining(&game, d) <= 0)) d++;
        [self press:[self cellPoint:empty]];
        [self press:CGPointMake(keyX[d - 1] + keyW / 2, keyY[d - 1] + keyH / 2)];
        if (game.mistakes == 2) [self snapshot:@"lives-board"];
    } else if (game.active && game_lost(&game) && menuOpen) {
        [self snapshot:@"lives-lost"];
        [self axDump:step];
        [self press:[self menuPointOf:407]];
        [self snapshot:@"lives-frozen"];
    } else if (game.active && game_lost(&game)) {
        [self openMenu];
        [self press:[self menuPointOf:419]];
        [self press:[self menuPointOf:407]];
        [self snapshot:@"lives-off"];
    }
    NSLog(@"livestest %d: limited=%d mistakes=%d lost=%d menu=%d running=%d rows=%d", step, game.limited, game.mistakes, game_lost(&game), menuOpen, game.running, menuRows);
    if (step < 40 && !(step > 1 && !game.limited && game.running)) [self performSelector:@selector(livesTest:) withObject:@(step + 1) afterDelay:step == 0 ? 1.5 : 0.5];
}

- (void)finishTest:(NSNumber *)stepNumber {
    int step = stepNumber.intValue;
    if (pendingLevel >= 0) {
        [self performSelector:@selector(finishTest:) withObject:stepNumber afterDelay:0.5];
        return;
    }
    CGPoint row = CGPointMake(msgX + msgW / 2, msgY + msgH / 2);
    CGPoint undo = CGPointMake(toolX[0] + toolW / 2, toolY + toolH / 2);
    if (step == 0) { self.window.overrideUserInterfaceStyle = UIUserInterfaceStyleLight; [self applyTheme]; [self press:[self menuPointOf:400]]; }
    else if (step == 1) {
        int moves = 0;
        for (int i = 0; i < game.size && moves < 3; i++) {
            if (game.value[i] != 0) continue;
            game_select(&game, i);
            game_enter(&game, game.solution[i]);
            moves++;
        }
        game_select(&game, GAME_NONE);
        [self press:undo];
        [self press:undo];
        [self snapshot:@"redo"];
        [self axDump:step];
    } else if (step == 2) { [self press:row]; [self snapshot:@"redo-after"]; }
    else if (step == 3) {
        for (int i = 0; i < game.size && !game_finishable(&game); i++) {
            if (game.value[i] != 0) continue;
            game_select(&game, i);
            game_enter(&game, game.solution[i]);
        }
        game_select(&game, GAME_NONE);
        [self finish:YES];
        [self snapshot:@"finish"];
        [self axDump:step];
    } else if (step == 4) { [self press:row]; [self snapshot:@"finish-done"]; }
    NSLog(@"finishtest %d: row=%d redo=%d finishable=%d solved=%d hist=%d", step, [self rowAction], game.redoCount, game_finishable(&game), game.solved, game.histCount);
    if (step < 4) [self performSelector:@selector(finishTest:) withObject:@(step + 1) afterDelay:1.0];
}

- (void)iconsTest:(NSNumber *)stepNumber {
    int step = stepNumber.intValue;
    if (pendingLevel >= 0) {
        [self performSelector:@selector(iconsTest:) withObject:stepNumber afterDelay:0.5];
        return;
    }
    CGPoint corner = CGPointMake(topX + topW - topH * 0.45, topY + topH / 2);
    if (step == 0) { self.window.overrideUserInterfaceStyle = getenv("BARESUDOKU_DARK") ? UIUserInterfaceStyleDark : UIUserInterfaceStyleLight; [self applyTheme]; [self press:[self menuPointOf:400]]; }
    else if (step == 1) { [self press:corner]; [self snapshot:@"icons-menu"]; }
    else if (step == 2) { [self press:[self menuPointOf:MENU_SETTINGS]]; [self snapshot:@"icons-settings"]; [self axDump:step]; }
    else if (step == 3) { [self press:[self menuPointOf:MENU_BACK]]; [self press:[self menuPointOf:MENU_NEW]]; [self snapshot:@"icons-levels"]; }
    else if (step == 4) { [self press:[self menuPointOf:MENU_BACK]]; [self press:[self menuPointOf:411]]; [self snapshot:@"icons-stats"]; [self closeStats]; }
    else if (step == 5) { [self press:[self menuPointOf:413]]; [self snapshot:@"icons-support"]; [self closeSupport]; [self closeMenu]; }
    else if (step == 6) {
        for (int i = 0; i < game.size; i++) {
            if (game.value[i] != 0) continue;
            game_select(&game, i);
            game_enter(&game, game.solution[i]);
        }
        game_select(&game, GAME_NONE);
        [self finish:YES];
        if (!menuOpen) [self openMenu];
        menuPage = PAGE_MAIN;
        [self setNeedsDisplay];
        [self snapshot:@"icons-finish"];
    }
    NSLog(@"icons %d: menu=%d page=%d rows=%d solved=%d", step, menuOpen, menuPage, menuRows, game.solved);
    if (step < 6) [self performSelector:@selector(iconsTest:) withObject:@(step + 1) afterDelay:1.0];
}

- (void)colorTest:(NSNumber *)stepNumber {
    int step = stepNumber.intValue;
    int empty[3] = {0, 0, 0}, found = 0;
    for (int i = 0; i < game.size && found < 3; i++) if (game.value[i] == 0) empty[found++] = i;
    CGPoint tool = CGPointMake(toolX[5] + toolW / 2, toolY + toolH / 2);
    CGPoint green = CGPointMake(keyX[1] + keyW / 2, keyY[1] + keyH / 2);
    CGPoint pink = CGPointMake(keyX[3] + keyW / 2, keyY[3] + keyH / 2);
    if (step == 0) { if (!game.active) [self press:[self menuPointOf:402]]; }
    else if (step == 1) { if (game.selected >= 0) [self press:[self cellPoint:game.selected]]; [self press:tool]; [self press:green]; [self snapshot:@"color-1-lock"]; }
    else if (step == 2) { [self press:[self cellPoint:empty[0]]]; [self press:[self cellPoint:empty[1]]]; [self snapshot:@"color-2-brush"]; }
    else if (step == 3) { [self press:green]; [self press:[self cellPoint:empty[2]]]; [self press:pink]; [self snapshot:@"color-3-selected"]; }
    else if (step == 4) { [self press:[self cellPoint:empty[0]]]; [self snapshot:@"color-4-moved"]; }
    NSLog(@"color %d: sel=%d brush=%d paint=%d,%d,%d", step, game.selected, game.brush, game.color[empty[0]], game.color[empty[1]], game.color[empty[2]]);
    [self axDump:step];
    if (step < 4) [self performSelector:@selector(colorTest:) withObject:@(step + 1) afterDelay:1.5];
}
#endif

@end

@interface BoardController : UIViewController
@end

@implementation BoardController
- (void)loadView {
    current = [[BoardView alloc] initWithFrame:CGRectZero];
    self.view = current;
}
- (BOOL)canBecomeFirstResponder {
    return YES;
}
- (void)viewDidAppear:(BOOL)animated {
    [super viewDidAppear:animated];
    [self becomeFirstResponder];
}
- (void)pressesBegan:(NSSet<UIPress *> *)presses withEvent:(UIPressesEvent *)event {
    for (UIPress *press in presses) if ([current handlePress:press]) return;
    [super pressesBegan:presses withEvent:event];
}
@end

@interface SceneDelegate : UIResponder <UIWindowSceneDelegate>
@property (nonatomic, strong) UIWindow *window;
@end

@implementation SceneDelegate
- (void)scene:(UIScene *)scene willConnectToSession:(UISceneSession *)session options:(UISceneConnectionOptions *)options {
    self.window = [[UIWindow alloc] initWithWindowScene:(UIWindowScene *)scene];
    self.window.rootViewController = [BoardController new];
    [self.window makeKeyAndVisible];
#if defined(SELFTEST) && TARGET_OS_MACCATALYST
    UIWindowScene *ws = (UIWindowScene *)scene;
    ws.titlebar.titleVisibility = UITitlebarTitleVisibilityHidden;
    ws.titlebar.toolbar = nil;
    ws.sizeRestrictions.minimumSize = CGSizeMake(1280, 800);
    ws.sizeRestrictions.maximumSize = CGSizeMake(1280, 800);
#endif
}
- (void)sceneDidBecomeActive:(UIScene *)scene {
    [current shown];
#ifdef SELFTEST
    static BOOL started;
    if (getenv("BARESUDOKU_SELFTEST") && !started) {
        started = YES;
        const char *mode = getenv("BARESUDOKU_SELFTEST");
        SEL run = strcmp(mode, "demo") == 0 ? @selector(demo:) : strcmp(mode, "solve") == 0 ? @selector(solveTest:) : strcmp(mode, "support") == 0 ? @selector(supportTest:) : strcmp(mode, "variants") == 0 ? @selector(variants:) : strcmp(mode, "color") == 0 ? @selector(colorTest:) : strcmp(mode, "cross") == 0 ? @selector(crossTest:) : strcmp(mode, "lives") == 0 ? @selector(livesTest:) : strcmp(mode, "themes") == 0 ? @selector(themesTest:) : strcmp(mode, "finish") == 0 ? @selector(finishTest:) : strcmp(mode, "icons") == 0 ? @selector(iconsTest:) : @selector(selftest:);
        [current performSelector:run withObject:@0 afterDelay:1.5];
    }
#endif
}
- (void)sceneWillResignActive:(UIScene *)scene {
    [current hidden];
    saveGame();
}
- (void)sceneDidEnterBackground:(UIScene *)scene {
    saveGame();
}
@end

@interface AppDelegate : UIResponder <UIApplicationDelegate>
@end

@implementation AppDelegate
- (BOOL)application:(UIApplication *)application didFinishLaunchingWithOptions:(NSDictionary *)launchOptions {
    sudoku_init(&engine, ((uint64_t)arc4random() << 32) ^ arc4random());
    game_init(&game);
    NSUserDefaults *defaults = [NSUserDefaults standardUserDefaults];
    if (restoreVariant(defaults)) game_decode(&game, [defaults stringForKey:@"g"].UTF8String);
    if (!game.active) useVariant(NULL);
    dailyDate = game.active ? ([defaults stringForKey:@"dd"] ?: @"") : @"";
    dailyMenu = dailyDate.length > 0 && !game.solved;
    supporter = [defaults boolForKey:@"sp"];
    menuKind = supporter && variant ? variant->shape.kind : -1;
    showTimer = ![[defaults stringForKey:@"t"] isEqualToString:@"0"];
    tipped = [defaults boolForKey:@"tp"];
    theme = MAX(0, MIN(THEMES - 1, (int)[defaults integerForKey:@"th"]));
    dailyArchive = game.active && [defaults boolForKey:@"da"];
    ranked = game.active && [defaults boolForKey:@"gr"];
    loadHalves(defaults);
    startBoard();
    dailyDay = supporter && dailyMenu ? dailyDate : todayKey();
    products = [NSMutableDictionary dictionary];
    store = [Store new];
    [[SKPaymentQueue defaultQueue] addTransactionObserver:store];
    [SupporterTransactions observe:SUPPORTER_PRODUCT changed:^(BOOL active) {
        if (supporter == active) return;
        setSupporter(active);
        [current storeChanged];
    }];
    recorded = game.solved;
    if (game.active && !variant) game.rating = sudoku_rate(&engine, game.given);
    [[NSNotificationCenter defaultCenter] addObserverForName:UIWindowDidResignKeyNotification object:nil queue:nil usingBlock:^(NSNotification *note) {
        [current focusChanged:NO];
    }];
    [[NSNotificationCenter defaultCenter] addObserverForName:UIWindowDidBecomeKeyNotification object:nil queue:nil usingBlock:^(NSNotification *note) { [current focusChanged:YES]; }];
    return YES;
}
@end

int main(int argc, char *argv[]) {
    @autoreleasepool {
        return UIApplicationMain(argc, argv, nil, NSStringFromClass([AppDelegate class]));
    }
}
