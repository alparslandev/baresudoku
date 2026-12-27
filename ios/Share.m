#include "BoardView.h"

static NSString *const SITE = @"https://baresudoku.com/";

static NSString *digitString(const int *values) {
    char buf[82];
    for (int i = 0; i < 81; i++) buf[i] = (char)('0' + values[i]);
    buf[81] = 0;
    return [NSString stringWithUTF8String:buf];
}

@implementation BoardView (Share)

- (void)explain {
    if ([self showWhy]) {
#if TARGET_OS_TV
        cursor = WHY_NEXT;
#endif
        [self setNeedsDisplay];
        UIAccessibilityPostNotification(UIAccessibilityScreenChangedNotification, nil);
        UIAccessibilityPostNotification(UIAccessibilityAnnouncementNotification, [self whySpoken]);
        return;
    }
#if !TARGET_OS_TV
    NSURL *url = [NSURL URLWithString:[NSString stringWithFormat:@"%@%@solver/?p=%@&hint=%d&tech=%d&d=%d", SITE, [self langPath], digitString(game.value), game.hintCell, game.hintTech, game.hintDigit]];
    [[UIApplication sharedApplication] openURL:url options:@{} completionHandler:nil];
#endif
}

- (BOOL)explainable {
    return game.active && !game_over(&game) && game_hint_active(&game) && game.hintKind == HINT_PLACE && !variant;
}

- (NSString *)langPath {
    return langCode ? [langCode stringByAppendingString:@"/"] : @"";
}

- (BOOL)canShare {
#if TARGET_OS_TV
    return NO;
#else
    return YES;
#endif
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

@end
