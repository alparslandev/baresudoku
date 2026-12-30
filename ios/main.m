#include <string.h>
#include "BoardView.h"

BoardView *current;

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
        SEL run = strcmp(mode, "demo") == 0 ? @selector(demo:) : strcmp(mode, "solve") == 0 ? @selector(solveTest:) : strcmp(mode, "support") == 0 ? @selector(supportTest:) : strcmp(mode, "variants") == 0 ? @selector(variants:) : strcmp(mode, "color") == 0 ? @selector(colorTest:) : strcmp(mode, "cross") == 0 ? @selector(crossTest:) : strcmp(mode, "why") == 0 ? @selector(whyTest:) : strcmp(mode, "lives") == 0 ? @selector(livesTest:) : strcmp(mode, "themes") == 0 ? @selector(themesTest:) : strcmp(mode, "finish") == 0 ? @selector(finishTest:) : strcmp(mode, "icons") == 0 ? @selector(iconsTest:) : strcmp(mode, "kept") == 0 ? @selector(keptTest:) : @selector(selftest:);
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
    menuKind = variant && variantOpen(variant->shape.kind) ? variant->shape.kind : -1;
    showTimer = ![[defaults stringForKey:@"t"] isEqualToString:@"0"];
    tipped = [defaults boolForKey:@"tp"];
    theme = MAX(0, MIN(THEMES - 1, (int)[defaults integerForKey:@"th"]));
    dailyArchive = game.active && [defaults boolForKey:@"da"];
    ranked = game.active && [defaults boolForKey:@"gr"];
    loadHalves(defaults);
    startBoard();
    selectDay(supporter && dailyMenu ? dailyDate : todayKey());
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
