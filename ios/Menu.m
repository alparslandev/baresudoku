#include "BoardView.h"
#include "Awake.h"

static const int VARIANT_ORDER[VARIANT_KINDS] = {VARIANT_KIND_KILLER, VARIANT_KIND_DIAGONAL, VARIANT_KIND_MINI, VARIANT_KIND_TINY};
static const int VARIANT_ORDER_IDS[VARIANT_KINDS] = {450, 451, 452, 454};
static const int WEEK = 7;
static const CGFloat TEXT_ROW_SCALE = 0.62;
static const CGFloat GAME_ROW_SCALE = 2.3;
#if !TARGET_OS_TV
static NSString *const CAT_URL = @"https://apps.apple.com/app/id6835234160";
static NSString *const CARDS_URL = @"https://links.devdiscipline.com/baresolitaire?from=sudoku";
static NSString *const MEOW_URL = @"https://apps.apple.com/app/id6837762272";
static NSString *const SCENES[] = {@"cat", @"solitaire", @"meow"};
static const uint32_t SCENE_LIGHT[] = {0xFFFDE7CF, 0xFFD3EBDC, 0xFFE2F1D5};
static const uint32_t SCENE_LIGHT_EDGE[] = {0xFFF3D3B0, 0xFFA9D3B9, 0xFFCDE3BB};
static const uint32_t SCENE_DARK[] = {0xFF3A2815, 0xFF0F3324, 0xFF1F3018};
static const uint32_t SCENE_DARK_EDGE[] = {0xFF573E24, 0xFF1F5640, 0xFF33492A};
static const uint32_t SCENE_INK[] = {0xFF191C20, 0xFFF1F3F5};
#endif

static BOOL gameTarget(int target) {
    return target >= MENU_CAT && target <= MENU_MEOW;
}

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
    menuScale[menuRows] = a == MENU_PERKS || a == MENU_STATUS ? TEXT_ROW_SCALE : gameTarget(a) ? GAME_ROW_SCALE : a == MENU_SETTINGS ? 0 : 1;
    menuItemCount[menuRows++] = b ? 2 : 1;
}

- (void)addMonth {
    [self addMenuRow:415 second:MENU_MONTH];
    menuItems[menuRows - 1][2] = 416;
    menuItemCount[menuRows - 1] = 3;
    for (int first = 1, last = monthLength(); first <= last; first += WEEK) {
        int count = MIN(WEEK, last - first + 1);
        [self addMenuRow:MENU_DAY + first second:0];
        for (int k = 1; k < count; k++) menuItems[menuRows - 1][k] = MENU_DAY + first + k;
        menuItemCount[menuRows - 1] = count;
    }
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
        BOOL locked = dailyLocked();
        if (dailyMenu) [self addMonth];
        if (!locked) for (int level = 0; level < levels; level++) [self addMenuRow:400 + level second:!variants && !dailyMenu && hasHalf(level) ? 470 + level : 0];
        if (!dailyMenu) [self addMenuRow:variants ? MENU_CLASSIC : 417 second:variants ? 417 : 0];
        if ([self cancellable] && !locked) [self addMenuRow:406 second:0];
        if (locked) {
            [self addMenuRow:MENU_PERKS second:0];
            [self addMenuRow:MENU_BUY second:0];
            if ([self supportStatus]) [self addMenuRow:MENU_STATUS second:0];
        }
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
    [self addMenuRow:MENU_SETTINGS second:0];
    [self addMenuRow:MENU_NEW second:0];
    [self addMenuRow:MENU_BOARD second:0];
    [self addMenuRow:411 second:0];
    [self addMenuRow:409 second:0];
    if ([self cancellable]) [self addMenuRow:407 second:0];
#if !TARGET_OS_TV
    [self addMenuRow:MENU_MORE second:0];
    [self addMenuRow:MENU_CAT second:MENU_CARDS];
    menuItems[menuRows - 1][2] = MENU_MEOW;
    menuItemCount[menuRows - 1] = 3;
#endif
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
    CGFloat side = menuRowH * 0.4, gap = menuRowH * (gameTarget(menuItems[row][0]) ? 0.24 : 0.12);
    if (menuItems[row][0] == MENU_SETTINGS) return CGRectMake(menuX, menuTop, menuRowH * 1.5, menuTitleH);
    if (menuItems[row][0] == 441) return [self themeRect:item inRow:[self menuRowRect:row]];
    if (menuItems[row][0] == 415) {
        CGFloat arrow = menuRowH * 1.4, wide = menuW - 2 * side, x = menuX + side, y = [self menuRowY:row];
        return item == 0 ? CGRectMake(x, y, arrow, menuRowH) : item == 1 ? CGRectMake(x + arrow, y, wide - 2 * arrow, menuRowH) : CGRectMake(x + wide - arrow, y, arrow, menuRowH);
    }
    if (menuItems[row][0] > MENU_DAY) n = WEEK;
    CGFloat w = (menuW - 2 * side - gap * (n - 1)) / n;
    return CGRectMake(menuX + side + item * (w + gap), [self menuRowY:row], w, menuRowH * menuScale[row]);
}

- (CGRect)menuRowRect:(int)row {
    CGFloat side = menuRowH * 0.4;
    return CGRectMake(menuX + side, [self menuRowY:row], menuW - 2 * side, menuRowH * menuScale[row]);
}

- (BOOL)menuText:(int)target {
    return target == 441 || target == MENU_MONTH || target == MENU_PERKS || target == MENU_STATUS || target == MENU_MORE;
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

- (int)menuStep:(int)from dir:(int)dir {
    int next = from + (dir == 0 || dir == 2 ? -1 : 1), count = [self menuFlatCount];
    if (dir > 1 || !dailyMenu || menuPage != PAGE_LEVELS || variantsOpen || from < 0 || from >= count) return next;
    CGRect here = [self menuRectOf:[self menuFlatTarget:from]];
    CGFloat nearest = CGFLOAT_MAX;
    next = from;
    for (int k = 0; k < count; k++) {
        CGRect there = [self menuRectOf:[self menuFlatTarget:k]];
        CGFloat down = dir == 1 ? there.origin.y - here.origin.y : here.origin.y - there.origin.y;
        if (down < 1) continue;
        CGFloat apart = down * 1000 + fabs(CGRectGetMidX(there) - CGRectGetMidX(here));
        if (apart < nearest) {
            nearest = apart;
            next = k;
        }
    }
    return next;
}

- (NSString *)datedText:(NSString *)day {
    NSString *mark = dayMark(day);
    return mark.length ? [NSString stringWithFormat:@"%@ %@", [self dateText:day], mark] : [self dateText:day];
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
        if (dailyMenu) return @[text[S_DAILY], [self datedText:dailyDay]];
        return @[menuKind >= 0 ? [self variantName:menuKind] : text[S_NEW]];
    }
    BOOL solved = game.active && game.solved;
    NSMutableArray *lines = [NSMutableArray array];
    [lines addObject:game.active && game_lost(&game) ? [self mistakesLine] : solved ? text[S_SOLVED] : text[S_TITLE]];
    if (solved) [lines addObject:[NSString stringWithFormat:@"%@%@  %@", variant ? [[self gameName] stringByAppendingString:@" \u00b7 "] : @"", [self levelText], [self clockString:game_time(&game, 0)]]];
    if (solved && dailyDate.length) [lines addObject:[self datedText:dailyDate]];
    NSString *best = [self bestLine];
    if (best) [lines addObject:best];
    if (solved) [lines addObject:game.limited ? [self mistakesLine] : [NSString stringWithFormat:@"%@: %d", text[S_MISTAKES], game.slips]];
    return lines;
}

- (void)drawDay:(int)target rect:(CGRect)r inset:(CGFloat)inset {
    NSString *day = dayAt(target - MENU_DAY), *mark = dayMark(day);
    BOOL on = [self menuEnabled:target], chosen = [day isEqualToString:dailyDay], today = [day isEqualToString:todayKey()];
    CGFloat cx = CGRectGetMidX(r), cy = CGRectGetMidY(r), corner = menuRowH * 0.2;
    if (today && !chosen) {
        CGFloat edge = menuRowH * 0.05;
        fillRect(r.origin.x - edge, r.origin.y + inset - edge, CGRectGetMaxX(r) + edge, CGRectGetMaxY(r) - inset + edge, cAccent, corner + edge);
    }
    if (on) fillRect(r.origin.x, r.origin.y + inset, CGRectGetMaxX(r), CGRectGetMaxY(r) - inset, chosen ? cAccent : cKey, corner);
    drawText([self menuLabel:target], cx, cy - (mark.length ? menuRowH * 0.13 : 0), menuRowH * 0.36, chosen ? cBg : on ? cKeyText : cMuted, today ? 1 : 0);
    if (mark.length) drawText(mark, cx, cy + menuRowH * 0.22, menuRowH * 0.27, chosen ? cBg : cAccent, 1);
}

#if !TARGET_OS_TV
- (void)drawGame:(int)target rect:(CGRect)r {
    int k = target - MENU_CAT;
    CGFloat radius = menuRowH * 0.3, nameH = menuRowH * 0.68;
    CGRect scene = CGRectMake(r.origin.x, r.origin.y, r.size.width, r.size.height - nameH);
    CGContextRef c = UIGraphicsGetCurrentContext();
    UIBezierPath *outline = [UIBezierPath bezierPathWithRoundedRect:r cornerRadius:radius];
    CGContextSaveGState(c);
    [outline addClip];
    [rgb((dark ? SCENE_DARK : SCENE_LIGHT)[k]) setFill];
    UIRectFill(r);
    UIImage *picture = [UIImage imageNamed:SCENES[k]];
    CGFloat zoom = MAX(scene.size.width / picture.size.width, scene.size.height / picture.size.height);
    CGFloat w = picture.size.width * zoom, h = picture.size.height * zoom;
    CGContextClipToRect(c, scene);
    CGContextSetInterpolationQuality(c, kCGInterpolationHigh);
    [picture drawInRect:CGRectMake(CGRectGetMidX(scene) - w / 2, CGRectGetMidY(scene) - h / 2, w, h)];
    CGContextRestoreGState(c);
    [rgb((dark ? SCENE_DARK_EDGE : SCENE_LIGHT_EDGE)[k]) setStroke];
    outline.lineWidth = menuRowH * 0.03;
    [outline stroke];
    NSString *name = [self menuLabel:target];
    drawText(name, CGRectGetMidX(r), CGRectGetMaxY(r) - nameH / 2, fit(name, menuRowH * 0.34, r.size.width * 0.84), rgb(SCENE_INK[dark]), 1);
}
#endif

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
        if (first == MENU_SETTINGS) {
            drawGlyph(G_GEAR, menuX + menuRowH * 0.7, menuTop + menuRowH * 0.7, menuRowH * 0.34, cKeyText);
            continue;
        }
        if (first == MENU_MORE) {
            CGRect r = [self menuRowRect:row];
            NSString *line = [self menuLabel:first];
            drawText(line, CGRectGetMidX(r), CGRectGetMidY(r), fit(line, menuRowH * 0.4, r.size.width), cKeyText, 0);
            continue;
        }
        for (int item = 0; item < menuItemCount[row]; item++) {
            int target = menuItems[row][item];
            CGRect r = [self menuItemRect:row item:item];
#if !TARGET_OS_TV
            if (gameTarget(target)) {
                [self drawGame:target rect:r];
                continue;
            }
#endif
            if (target > MENU_DAY) {
                [self drawDay:target rect:r inset:inset];
                continue;
            }
            NSString *label = [self menuLabel:target];
            if (target == MENU_MONTH) {
                drawText(label, cx, CGRectGetMidY(r), fit(label, menuRowH * 0.4, r.size.width), cKeyText, 1);
                continue;
            }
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
            selectDay(todayKey());
        }
        [self showPage:PAGE_LEVELS];
        if (dailyMenu) menuCursor = [dailyDay substringFromIndex:8].intValue + 1;
    } else if (t == MENU_SETTINGS) {
        [self showPage:PAGE_SETTINGS];
#if !TARGET_OS_TV
    } else if (gameTarget(t)) {
        [[UIApplication sharedApplication] openURL:[NSURL URLWithString:t == MENU_CAT ? CAT_URL : t == MENU_CARDS ? CARDS_URL : MEOW_URL] options:@{} completionHandler:nil];
#endif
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
    } else if ((t == 415 || t == 416 || t > MENU_DAY) && dailyMenu) {
        if (![self menuEnabled:t]) return;
        if (t > MENU_DAY) dailyDay = dayAt(t - MENU_DAY);
        else turnMonth(t == 415 ? -1 : 1);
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
    if (target == 415) return monthTurns(-1);
    if (target == 416) return monthTurns(1);
    if (target > MENU_DAY) return [dayAt(target - MENU_DAY) compare:todayKey()] != NSOrderedDescending;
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
    if (target == MENU_CAT) return [langCode isEqualToString:@"tr"] ? @"Kedi Yapmad\u0131" : @"Cat Didn\u2019t Do It";
    if (target == MENU_CARDS) return @"Bare Solitaire";
    if (target == MENU_MEOW) return @"Now or Meow";
    if (target == MENU_MORE) return text[S_MORE];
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
    if (target == 415 || target == 416) return target == 415 ? @"\u2039" : @"\u203a";
    if (target == MENU_MONTH) return [NSString stringWithFormat:@"%@ \u00b7 %d/%d", [self monthText:dailyMonth], monthSolved(), monthLength()];
    if (target > MENU_DAY) return [NSString stringWithFormat:@"%d", target - MENU_DAY];
    return text[target == 406 ? S_RESTART : S_CANCEL];
}

@end
