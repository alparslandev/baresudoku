#include "BoardView.h"
#include "Awake.h"

static const int VARIANT_ORDER[VARIANT_KINDS] = {VARIANT_KIND_KILLER, VARIANT_KIND_DIAGONAL, VARIANT_KIND_MINI, VARIANT_KIND_TINY};
static const int VARIANT_ORDER_IDS[VARIANT_KINDS] = {450, 451, 452, 454};
static NSString *const ARCHIVE_FIRST = @"2025-01-01";
static const CGFloat TEXT_ROW_SCALE = 0.62;

int menuKind = -1;

BOOL variantOpen(int kind) {
    return kind >= 0 && (supporter || variant_free_kind(kind));
}

static int variantOfTarget(int target) {
    for (int k = 0; k < VARIANT_KINDS; k++) if (VARIANT_ORDER_IDS[k] == target) return VARIANT_ORDER[k];
    return -1;
}

@implementation BoardView (Menu)

- (BOOL)cancellable {
    return game.active && !game.solved;
}

- (void)addMenuRow:(int)a second:(int)b {
    menuItems[menuRows][0] = a;
    menuItems[menuRows][1] = b;
    menuScale[menuRows] = a == MENU_PERKS || a == MENU_STATUS ? TEXT_ROW_SCALE : 1;
    menuItemCount[menuRows++] = b ? 2 : 1;
}

- (void)buildMenu {
    menuRows = 0;
    if (variantsOpen) {
        for (int k = 0; k < VARIANT_KINDS; k++) if (variantOpen(VARIANT_ORDER[k])) [self addMenuRow:VARIANT_ORDER_IDS[k] second:0];
        [self addMenuRow:453 second:0];
        return;
    }
    BOOL solved = game.active && game.solved;
    BOOL variants = menuKind >= 0;
    if (menuPage == PAGE_LEVELS) {
        int levels = variants ? VARIANT_LEVELS : SUDOKU_LEVELS;
        if (dailyMenu && supporter) [self addMenuRow:415 second:416];
        for (int level = 0; level < levels; level++) [self addMenuRow:400 + level second:!variants && !dailyMenu && hasHalf(level) ? 470 + level : 0];
        if (!dailyMenu) [self addMenuRow:variants ? MENU_CLASSIC : 417 second:variants ? 417 : 0];
        if ([self cancellable]) [self addMenuRow:406 second:0];
        [self addMenuRow:MENU_BACK second:0];
        return;
    }
    if (menuPage == PAGE_SETTINGS) {
        [self addSettingsRows];
        return;
    }
    [self addSupportRows];
    if (solved) {
        if ([self canShare]) [self addMenuRow:412 second:0];
        if ([self canShare]) [self addMenuRow:418 second:0];
        [self addMenuRow:MENU_NEW second:0];
        [self addMenuRow:MENU_BOARD second:0];
        [self addMenuRow:411 second:0];
        return;
    }
    [self addMenuRow:MENU_NEW second:0];
    [self addMenuRow:MENU_BOARD second:0];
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
    int best = bestBefore(game.level, a[game.level * 4 + 3]);
    return best > 0 ? [NSString stringWithFormat:@"%@: %@", text[S_BEST], [self clockString:(int64_t)best * 1000]] : nil;
}

- (void)layoutMenu {
    CGFloat w = self.bounds.size.width, h = self.bounds.size.height;
    CGFloat base = MIN(w - insetL - insetR, h - insetT - insetB);
    menuW = base * 0.82;
    [self buildMenu];
    CGFloat titleRows = 0.4 + [self titleLines] * 0.6;
    CGFloat units = 0;
    for (int row = 0; row < menuRows; row++) units += menuScale[row];
    menuRowH = MIN(base * 0.095, (h - insetT - insetB) * 0.94 / (titleRows + units + 0.4));
    menuTitleH = menuRowH * titleRows;
    CGFloat total = menuTitleH + units * menuRowH + menuRowH * 0.4;
    menuX = insetL + (w - insetL - insetR - menuW) / 2;
    menuTop = insetT + (h - insetT - insetB - total) / 2;
}

- (CGFloat)menuRowY:(int)row {
    CGFloat y = menuTop + menuTitleH;
    for (int k = 0; k < row; k++) y += menuScale[k] * menuRowH;
    return y;
}

- (CGRect)menuItemRect:(int)row item:(int)item {
    int n = menuItemCount[row];
    CGFloat side = menuRowH * 0.4, gap = menuRowH * 0.12;
    if (menuItems[row][0] == 441) return [self themeRect:item inRow:[self menuRowRect:row]];
    CGFloat w = (menuW - 2 * side - gap * (n - 1)) / n;
    return CGRectMake(menuX + side + item * (w + gap), [self menuRowY:row], w, menuRowH * menuScale[row]);
}

- (CGRect)menuRowRect:(int)row {
    CGFloat side = menuRowH * 0.4;
    return CGRectMake(menuX + side, [self menuRowY:row], menuW - 2 * side, menuRowH * menuScale[row]);
}

- (BOOL)menuText:(int)target {
    return target == 441 || target == MENU_PERKS || target == MENU_STATUS;
}

- (CGRect)menuRectOf:(int)target {
    for (int row = 0; row < menuRows; row++) {
        for (int item = 0; item < menuItemCount[row]; item++) if (menuItems[row][item] == target) return [self menuItemRect:row item:item];
    }
    return CGRectZero;
}

- (int)menuFlatCount {
    int n = 0;
    for (int row = 0; row < menuRows; row++) for (int item = 0; item < menuItemCount[row]; item++) if (![self menuText:menuItems[row][item]]) n++;
    return n;
}

- (int)menuFlatTarget:(int)index {
    for (int row = 0; row < menuRows; row++) {
        for (int item = 0; item < menuItemCount[row]; item++) {
            if ([self menuText:menuItems[row][item]]) continue;
            if (index-- == 0) return menuItems[row][item];
        }
    }
    return -1;
}

- (NSString *)gameName {
    return variant ? [self variantName:variant->shape.kind] : @"";
}

- (NSString *)variantName:(int)kind {
    return text[kind == VARIANT_KIND_TINY ? S_VARIANT_TINY : S_VARIANT_NAME + kind];
}

- (NSArray *)titleTexts {
    if (variantsOpen) return @[text[S_VARIANTS]];
    if (menuPage == PAGE_SETTINGS) return @[text[S_SETTINGS]];
    if (menuPage == PAGE_LEVELS) {
        if (dailyMenu) return @[text[S_DAILY], daySolved(dailyDay) ? [NSString stringWithFormat:@"%@ \u2713", [self dateText:dailyDay]] : [self dateText:dailyDay]];
        return @[menuKind >= 0 ? [self variantName:menuKind] : text[S_NEW]];
    }
    BOOL solved = game.active && game.solved;
    NSMutableArray *lines = [NSMutableArray array];
    [lines addObject:game.active && game_lost(&game) ? [self mistakesLine] : solved ? text[S_SOLVED] : text[S_TITLE]];
    if (solved) [lines addObject:[NSString stringWithFormat:@"%@%@  %@", variant ? [[self gameName] stringByAppendingString:@" \u00b7 "] : @"", [self levelText], [self clockString:game_time(&game, 0)]]];
    if (solved && dailyDate.length) [lines addObject:[self dateText:dailyDate]];
    NSString *best = [self bestLine];
    if (best) [lines addObject:best];
    if (solved) [lines addObject:game.limited ? [self mistakesLine] : [NSString stringWithFormat:@"%@: %d", text[S_MISTAKES], game.slips]];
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
        int first = menuItems[row][0];
        if (first == 441) {
            [self drawThemeRow:[self menuRowRect:row]];
            continue;
        }
        if (first == MENU_PERKS || first == MENU_STATUS) {
            CGRect r = [self menuRowRect:row];
            NSString *line = [self menuLabel:first];
            BOOL thanks = first == MENU_STATUS && storeStatus == S_THANKS;
            drawText(line, CGRectGetMidX(r), CGRectGetMidY(r), fit(line, menuRowH * (first == MENU_PERKS ? 0.36 : 0.3), r.size.width), thanks ? cAccent : first == MENU_PERKS ? cKeyText : cMuted, 0);
            continue;
        }
        for (int item = 0; item < menuItemCount[row]; item++) {
            int target = menuItems[row][item];
            CGRect r = [self menuItemRect:row item:item];
            NSString *label = [self menuLabel:target];
            BOOL buy = target == MENU_BUY;
            fillRect(r.origin.x, r.origin.y + inset, CGRectGetMaxX(r), CGRectGetMaxY(r) - inset, buy ? cAccent : cKey, menuRowH * 0.25);
            drawLabel(label, [self menuGlyph:target], r, menuRowH * 0.4, buy ? cBg : [self menuEnabled:target] ? cKeyText : cMuted, buy ? 1 : 0);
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
        int kind = variantOfTarget(t);
        if (variantOpen(kind)) {
            menuKind = kind;
            dailyMenu = NO;
        }
        if (kind >= 0 || t == 453 || t == 499) {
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
    } else if (t == 417 && !dailyMenu) {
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
    } else if (t == MENU_BOARD) {
        [self openBoard];
    } else if ((t == 415 || t == 416) && supporter && [self menuEnabled:t]) {
        dailyDay = shiftDay(dailyDay, t == 415 ? -1 : 1);
        [self setNeedsDisplay];
        UIAccessibilityPostNotification(UIAccessibilityLayoutChangedNotification, nil);
    } else if (t == 406 && [self cancellable]) {
        game_restart(&game);
        ranked = NO;
        saveGame();
        [self closeMenu];
    } else if ((t == 407 || t == 499) && [self cancellable]) {
        [self closeMenu];
    } else {
        [self settingsAction:t];
        [self supportAction:t];
    }
}

- (void)showPage:(int)page {
    menuPage = page;
    menuCursor = 0;
    [self setNeedsDisplay];
    UIAccessibilityPostNotification(UIAccessibilityScreenChangedNotification, nil);
}

- (BOOL)menuEnabled:(int)target {
    if (target == 415) return [dailyDay compare:ARCHIVE_FIRST] == NSOrderedDescending;
    if (target == 416) return [dailyDay compare:todayKey()] == NSOrderedAscending;
    return YES;
}

- (void)openMenu {
    menuOpen = YES;
    menuPage = PAGE_MAIN;
    variantsOpen = NO;
    menuCursor = 0;
    storeStatus = 0;
    loadStore();
    game_pause(&game, nowMs());
    [self stopTimer];
    [self setNeedsDisplay];
    UIAccessibilityPostNotification(UIAccessibilityScreenChangedNotification, nil);
}

- (void)closeMenu {
    menuOpen = NO;
    storeStatus = 0;
    menuPage = PAGE_MAIN;
    statsOpen = NO;
    variantsOpen = NO;
    idle = NO;
    awake_input(nowMs());
    [self resumeIfAllowed];
    UIAccessibilityPostNotification(UIAccessibilityScreenChangedNotification, nil);
}

- (NSString *)levelName:(int)level {
    return text[level < 4 ? level : S_MASTER];
}

- (NSString *)levelText {
    NSString *name = [self levelName:game.level];
    return game.rating > 0 ? [NSString stringWithFormat:@"%@ %@", name, [NSString localizedStringWithFormat:@"%.1f", game.rating / 10.0]] : name;
}

- (int)menuGlyph:(int)target {
    if (target == MENU_BUY) return G_HEART;
    if (target == MENU_RESTORE) return G_RESTORE;
    if (target == 418) return G_STAR;
    if (target == 412) return G_SHARE;
    if (target == MENU_NEW) return G_PLUS;
    if (target == 411) return G_CHART;
    if (target == 409) return G_CALENDAR;
    if (target == MENU_SETTINGS) return G_GEAR;
    if (target == MENU_BOARD) return G_TROPHY;
    if (target == MENU_CLASSIC) return G_PLAY;
    if (target == MENU_BACK || target == 407) return G_BACK;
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
    if (variantOfTarget(target) >= 0) return [self variantName:variantOfTarget(target)];
    if (target == 411) return text[S_STATS];
    if (target == 412) return text[S_SHARE];
    if (target == MENU_BUY || (target >= MENU_TIP && target < MENU_TIP + TIPS)) return [self supportLabel:target spoken:NO];
    if (target == MENU_PERKS) return text[S_SUPPORT_PERKS];
    if (target == MENU_STATUS) return [self supportStatus] ?: @"";
    if (target == MENU_RESTORE) return text[S_RESTORE];
    if (target == 418) return text[S_RATE];
    if (target == 441) return text[S_THEME];
    if (target >= 460 && target < 460 + THEMES) return text[S_THEME_NAME + target - 460];
    if (target == 415 || target == 416) return text[target == 415 ? S_PREV_DAY : S_NEXT_DAY];
    return text[target == 406 ? S_RESTART : S_CANCEL];
}

@end
