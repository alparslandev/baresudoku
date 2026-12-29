#import <GameKit/GameKit.h>
#include "BoardView.h"

static UIViewController *boardLogin;
static BOOL boardWanted;
static const int fastestBelievableSeconds[] = {1, 1, 1, 1, 180};

static void showBoard(void) {
    [[GKAccessPoint shared] triggerAccessPointWithState:GKGameCenterViewControllerStateLeaderboards handler:^{}];
}

void startBoard(void) {
    [GKLocalPlayer localPlayer].authenticateHandler = ^(UIViewController *login, NSError *error) {
        boardLogin = login;
        if (![GKLocalPlayer localPlayer].isAuthenticated || !boardWanted) return;
        boardWanted = NO;
        showBoard();
    };
}

void postScore(int level, int seconds) {
    if (![GKLocalPlayer localPlayer].isAuthenticated || seconds < fastestBelievableSeconds[level]) return;
    NSString *board = [NSString stringWithFormat:@"com.baresudoku.level%d", level + 1];
    [GKLeaderboard submitScore:seconds context:0 player:[GKLocalPlayer localPlayer] leaderboardIDs:@[board] completionHandler:^(NSError *error) {
        if (error) NSLog(@"[board:post] %@", error.localizedDescription);
    }];
}

@implementation BoardView (Leaderboard)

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

@end
