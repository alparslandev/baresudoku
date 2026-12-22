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
