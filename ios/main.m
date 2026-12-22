#import <StoreKit/StoreKit.h>
#include <string.h>
#include <time.h>
#include "BoardView.h"
#include "Awake.h"





BoardView *current;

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
        else [self drawMenu];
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

- (CGRect)targetRect:(int)t {
    if (t < 100) return CGRectMake(boardX + (t % game.n) * cell, boardY + (t / game.n) * cell, cell, cell);
    if (t < 109) return CGRectMake(keyX[t - 100], keyY[t - 100], keyW, keyH);
    if (t < 200 + TOOLS) return CGRectMake(toolX[t - 200], toolY, toolW, toolH);
    if (t == ROW_TARGET) return [self rowRect];
    return CGRectMake(topX + topW - topH * 0.9, topY, topH * 0.9, topH);
}

- (CGPoint)menuPointOf:(int)target {
    [self layoutMenu];
    CGRect r = [self menuRectOf:target];
#ifdef SELFTEST
    if (CGRectIsEmpty(r) && !variantsOpen) {
        BOOL levels = (target >= 400 && target < 405) || (target >= 470 && target < 475) || target == 415 || target == 416 || target == 417 || target == 406 || target == MENU_CLASSIC;
        BOOL settings = target == 405 || target == 408 || target == 419 || target == MENU_RESTORE || (target >= 460 && target < 460 + THEMES);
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
    if (step == 0) [self snapshot:@"support-0-menu"];
    else if (step == 1) { [self press:[self menuPointOf:MENU_TIP]]; [self snapshot:@"support-1"]; }
    else if (step == 2) { setSupporter(YES); [self applyTheme]; [self setNeedsDisplay]; [self snapshot:@"support-2-supporter"]; }
    else if (step == 3) { [self press:[self menuPointOf:MENU_SETTINGS]]; [self press:[self menuPointOf:461]]; [self snapshot:@"support-2-settings"]; [self press:[self menuPointOf:MENU_BACK]]; }
    else if (step == 4) { [self press:[self menuPointOf:409]]; [self press:[self menuPointOf:415]]; [self snapshot:@"support-3-archive"]; }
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
    startStore();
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
