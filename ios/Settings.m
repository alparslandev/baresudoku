#include "BoardView.h"

BOOL showTimer = YES;

@implementation BoardView (Settings)

- (void)addSettingsRows {
    [self addMenuRow:405 second:408];
    [self addMenuRow:419 second:0];
    menuItems[menuRows][0] = 441;
    for (int slot = 0; slot < [self themeCount]; slot++) menuItems[menuRows][slot + 1] = 460 + [self themeAt:slot];
    menuScale[menuRows] = 1;
    menuItemCount[menuRows++] = [self themeCount] + 1;
    [self addMenuRow:MENU_RESTORE second:0];
    [self addMenuRow:MENU_BACK second:0];
}

- (void)settingsAction:(int)t {
    if (t == 405) {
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
    }
}

@end
