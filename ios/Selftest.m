#include "BoardView.h"

#ifdef SELFTEST

@implementation BoardView (Selftest)

- (CGPoint)menuPointOf:(int)target {
    [self layoutMenu];
    CGRect r = [self menuRectOf:target];
    if (CGRectIsEmpty(r) && !variantsOpen) {
        BOOL levels = (target >= 400 && target < 405) || (target >= 470 && target < 475) || target == 415 || target == 416 || target > MENU_DAY || target == 417 || target == 406 || target == MENU_CLASSIC;
        BOOL settings = target == 405 || target == 408 || target == 419 || target == MENU_RESTORE || (target >= 460 && target < 460 + THEMES);
        menuPage = levels ? PAGE_LEVELS : settings ? PAGE_SETTINGS : PAGE_MAIN;
        [self layoutMenu];
        r = [self menuRectOf:target];
    }
    return CGPointMake(CGRectGetMidX(r), CGRectGetMidY(r));
}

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
    if (step == 0) {
        [self snapshot:@"support-0-menu"];
        [self press:[self menuPointOf:409]];
        [self snapshot:@"support-0-daily"];
        [self press:[self menuPointOf:MENU_DAY + 1]];
        [self snapshot:@"support-0-locked-daily"];
        NSLog(@"supporttest locked: buy=%d levels=%d", !CGRectIsEmpty([self menuRectOf:MENU_BUY]), !CGRectIsEmpty([self menuRectOf:400]));
        [self press:[self menuPointOf:MENU_BACK]];
    }
    else if (step == 1) { [self press:[self menuPointOf:MENU_TIP]]; [self snapshot:@"support-1"]; }
    else if (step == 2) { setSupporter(YES); [self applyTheme]; [self setNeedsDisplay]; [self snapshot:@"support-2-supporter"]; }
    else if (step == 3) { [self press:[self menuPointOf:MENU_SETTINGS]]; [self press:[self menuPointOf:461]]; [self snapshot:@"support-2-settings"]; [self press:[self menuPointOf:MENU_BACK]]; }
    else if (step == 4) { [self press:[self menuPointOf:409]]; [self press:[self menuPointOf:MENU_DAY + 1]]; [self snapshot:@"support-3-archive"]; }
    else if (step == 5) [self press:[self menuPointOf:401]];
    else if (step == 6) [self snapshot:@"support-4-board"];
    else if (step == 7) { [self press:menuButton]; [self snapshot:@"support-5-menu"]; }
    NSLog(@"supporttest %d: menu=%d rows=%d supporter=%d theme=%d day=%@ daily=%@ archive=%d status=%@", step, menuOpen, menuRows, supporter, theme, dailyDay, dailyDate, dailyArchive, [self supportStatus]);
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
    static const int menuSteps[4][2] = {{450, 401}, {451, 402}, {452, 400}, {454, 400}};
    CGPoint hint = CGPointMake(toolX[4] + toolW / 2, toolY + toolH / 2);
    int round = step / 5, phase = step % 5;
    if (round < 4) {
        if (phase == 0) { if (!menuOpen) [self press:CGPointMake(topX + topW - topH * 0.45, topY + topH / 2)]; [self press:[self menuPointOf:417]]; }
        else if (phase == 1) [self press:[self menuPointOf:menuSteps[round][0]]];
        else if (phase == 2) [self press:[self menuPointOf:menuSteps[round][1]]];
        else if (phase == 3) { [self press:hint]; [self snapshot:[NSString stringWithFormat:@"v%d-hint", round]]; [self axDump:step]; }
        else { [self press:hint]; [self press:CGPointMake(toolX[3] + toolW / 2, toolY + toolH / 2)]; [self snapshot:[NSString stringWithFormat:@"v%d-notes", round]]; }
    }
    if (step == 20) {
        setSupporter(NO);
        [self storeChanged];
        if (!menuOpen) [self press:CGPointMake(topX + topW - topH * 0.45, topY + topH / 2)];
        [self press:[self menuPointOf:417]];
        [self layoutMenu];
        NSLog(@"variants free: open=%d rows=%d killer=%d diagonal=%d mini=%d tiny=%d", variantsOpen, menuRows, !CGRectIsEmpty([self menuRectOf:450]), !CGRectIsEmpty([self menuRectOf:451]), !CGRectIsEmpty([self menuRectOf:452]), !CGRectIsEmpty([self menuRectOf:454]));
        [self snapshot:@"v-free-menu"];
    } else if (step == 21) {
        [self press:[self menuPointOf:454]];
        [self press:[self menuPointOf:400]];
    } else if (step == 22) {
        [self snapshot:@"v-free-tiny"];
        [self axDump:step];
    }
    NSLog(@"variants %d: kind=%d size=%d n=%d active=%d hint=%d menu=%d variantsOpen=%d", step, variant ? variant->shape.kind : -1, game.size, game.n, game.active, game.hintKind, menuOpen, variantsOpen);
    if (step < 22) [self performSelector:@selector(variants:) withObject:@(step + 1) afterDelay:1.0];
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

static const char *const WHY_PUZZLES[2][3] = {
    {"000912475149758263257000189000009050905070600030805920600090502014023890092080000", "000010070009750260207000009000009050005070600030800000600000502014023800090080000", "368912475149758263257634189876249351925371648431865927683497512714523896592186734"},
    {"307560082060032005025070630080356027652147398703298560090625003571983246236714859", "007500082060030005000000030080006007050107090700200060090000000500080040230004800", "347561982169832475825479631984356127652147398713298564498625713571983246236714859"}
};

- (void)whyTest:(NSNumber *)stepNumber {
    int step = stepNumber.intValue;
    int pick = getenv("BARESUDOKU_WHY") && strcmp(getenv("BARESUDOKU_WHY"), "swordfish") == 0;
    if (step == 0) {
        self.window.overrideUserInterfaceStyle = getenv("BARESUDOKU_DARK") ? UIUserInterfaceStyleDark : UIUserInterfaceStyleLight;
        [self applyTheme];
        int given[81], full[81];
        for (int i = 0; i < 81; i++) {
            given[i] = WHY_PUZZLES[pick][1][i] - '0';
            full[i] = WHY_PUZZLES[pick][2][i] - '0';
        }
        useVariant(NULL);
        game_start(&game, given, full, 3);
        for (int i = 0; i < 81; i++) game.value[i] = WHY_PUZZLES[pick][0][i] - '0';
        menuOpen = NO;
        [self setNeedsDisplay];
    } else if (step == 1) {
        [self press:CGPointMake(toolX[4] + toolW / 2, toolY + toolH / 2)];
        [self snapshot:@"why-0-hint"];
    } else if (step == 2) {
        [self act:302];
        [self snapshot:@"why-1"];
        [self axDump:step];
    } else if ([self whyLive] && whyPage < (int)whyPages.count - 1) {
        [self act:WHY_NEXT];
        [self snapshot:[NSString stringWithFormat:@"why-%d", whyPage + 1]];
    } else if (step < 40) {
        [self act:WHY_CLOSE];
        [self snapshot:@"why-closed"];
        [self press:CGPointMake(toolX[4] + toolW / 2, toolY + toolH / 2)];
        [self snapshot:@"why-placed"];
        NSLog(@"whytest done: pages=%d placed=%d", (int)whyPages.count, game.value[game.hintCell]);
        return;
    }
    NSLog(@"whytest %d: open=%d page=%d pages=%d hint=%d tech=%d", step, whyOpen, whyPage, (int)whyPages.count, game.hintKind, game.hintTech);
    [self performSelector:@selector(whyTest:) withObject:@(step + 1) afterDelay:0.8];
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
    else if (step == 1) { [self press:corner]; [self snapshot:@"icons-menu"]; [self axDump:step]; }
    else if (step == 2) { [self press:[self menuPointOf:MENU_SETTINGS]]; [self snapshot:@"icons-settings"]; [self axDump:step]; }
    else if (step == 3) { [self press:[self menuPointOf:MENU_BACK]]; [self press:[self menuPointOf:MENU_NEW]]; [self snapshot:@"icons-levels"]; }
    else if (step == 4) { [self press:[self menuPointOf:MENU_BACK]]; [self press:[self menuPointOf:411]]; [self snapshot:@"icons-stats"]; [self closeStats]; }
    else if (step == 5) { BOOL was = supporter; setSupporter(YES); [self setNeedsDisplay]; [self snapshot:@"icons-supporter"]; setSupporter(was); [self closeMenu]; }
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

static int keptGivens[81], keptValues[81];

- (void)keepMove {
    CGPoint hint = CGPointMake(toolX[4] + toolW / 2, toolY + toolH / 2);
    [self press:hint];
    [self press:hint];
    memcpy(keptGivens, game.given, sizeof keptGivens);
    memcpy(keptValues, game.value, sizeof keptValues);
}

- (void)pressAll:(NSArray<NSNumber *> *)targets {
    if (!menuOpen && !game.solved) [self openMenu];
    for (NSNumber *target in targets) [self press:[self menuPointOf:target.intValue]];
}

- (int)resumeRows {
    int pairs = 0;
    [self layoutMenu];
    for (int row = 0; row < menuRows; row++) if (menuItemCount[row] == 2 && menuItems[row][1] >= 470 && menuItems[row][1] < 475) pairs++;
    return pairs;
}

- (void)keptReport:(NSString *)name {
    size_t bytes = sizeof(int) * (size_t)game.size;
    NSLog(@"kept %@: kind=%d level=%d date=%@ same=%d filled=%d menu=%d", name, variant ? variant->shape.kind : -1, game.level, dailyDate, memcmp(keptGivens, game.given, bytes) == 0, memcmp(keptValues, game.value, bytes) == 0, menuOpen);
}

- (void)keptTest:(NSNumber *)stepNumber {
    int step = stepNumber.intValue, kind = step / 4 - 1, phase = step % 4;
    static const int KINDS_SHOWN[4] = {450, 451, 452, 454};
    if (pendingLevel >= 0) {
        [self performSelector:@selector(keptTest:) withObject:stepNumber afterDelay:0.3];
        return;
    }
    if (step == 0) {
        setSupporter(YES);
        self.window.overrideUserInterfaceStyle = UIUserInterfaceStyleLight;
        [self applyTheme];
        [self pressAll:@[@409, @401]];
    } else if (step == 1) {
        [self keepMove];
        [self pressAll:@[@(MENU_NEW), @402]];
    } else if (step == 2) {
        [self pressAll:@[@409]];
        NSLog(@"kept daily rows=%d", [self resumeRows]);
        [self snapshot:@"kept-daily"];
        [self axDump:step];
        [self pressAll:@[@471]];
    } else if (step == 3) {
        [self keptReport:@"daily"];
    } else if (kind < 4 && phase == 0) {
        [self pressAll:@[@(MENU_NEW), @417, @(KINDS_SHOWN[kind]), @400]];
    } else if (kind < 4 && phase == 1) {
        [self keepMove];
        [self pressAll:@[@(MENU_NEW), @(MENU_CLASSIC), @402]];
    } else if (kind < 4 && phase == 2) {
        [self pressAll:@[@(MENU_NEW), @417, @(KINDS_SHOWN[kind])]];
        NSLog(@"kept variant rows=%d", [self resumeRows]);
        if (kind == 2) [self snapshot:@"kept-mini"];
        [self pressAll:@[@470]];
    } else if (kind < 4) {
        [self keptReport:@"variant"];
        [self pressAll:@[@(MENU_NEW), @(MENU_CLASSIC), @402]];
    } else {
        for (int i = 0; i < game.size; i++) {
            if (game.value[i] != 0) continue;
            game_select(&game, i);
            game_enter(&game, game.solution[i]);
        }
        [self finish:YES];
        [self layoutMenu];
        BOOL daily = !CGRectIsEmpty([self menuRectOf:409]), settings = !CGRectIsEmpty([self menuRectOf:MENU_SETTINGS]);
        [self snapshot:@"kept-solved"];
        [self axDump:step];
        [self pressAll:@[@(MENU_SETTINGS)]];
        BOOL settingsOpened = menuPage == PAGE_SETTINGS;
        [self pressAll:@[@(MENU_BACK), @409]];
        NSLog(@"kept solved: daily=%d settings=%d opened=%d,%d solved=%d", daily, settings, settingsOpened, menuPage == PAGE_LEVELS && dailyMenu, game.solved);
        return;
    }
    [self performSelector:@selector(keptTest:) withObject:@(step + 1) afterDelay:0.4];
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

@end

#endif
