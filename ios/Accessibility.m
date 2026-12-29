#include "BoardView.h"

@implementation BoardElement
- (BOOL)accessibilityActivate {
    [(BoardView *)self.accessibilityContainer activateTarget:self.target];
    return YES;
}
@end

@implementation BoardView (Accessibility)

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
        [self layoutMenu];
        [list addObject:[self axElement:410 frame:CGRectMake(menuX, menuTop, menuW, menuTitleH) label:[[self titleTexts] componentsJoinedByString:@". "] value:nil traits:UIAccessibilityTraitHeader]];
        for (int row = 0; row < menuRows; row++) {
            for (int item = 0; item < menuItemCount[row]; item++) {
                int target = menuItems[row][item];
                UIAccessibilityTraits traits = [self menuText:target] ? UIAccessibilityTraitStaticText : [self menuEnabled:target] ? UIAccessibilityTraitButton : UIAccessibilityTraitButton | UIAccessibilityTraitNotEnabled;
                if (target == MENU_STATUS) traits |= UIAccessibilityTraitUpdatesFrequently;
                if (target == 460 + activeTheme()) traits |= UIAccessibilityTraitSelected;
                if (target > MENU_DAY && [dayAt(target - MENU_DAY) isEqualToString:dailyDay]) traits |= UIAccessibilityTraitSelected;
                NSString *label = target == 415 || target == 416 || target > MENU_DAY ? [self dailySpoken:target] : target >= 470 && target < 470 + SUDOKU_LEVELS ? [NSString stringWithFormat:@"%@, %@", text[S_RESUME], [self levelName:target - 470]] : target >= MENU_TIP && target < MENU_TIP + TIPS ? [self supportLabel:target spoken:YES] : [self menuLabel:target];
                CGRect frame = target == MENU_PERKS || target == MENU_STATUS ? [self menuRowRect:row] : [self menuItemRect:row item:item];
                [list addObject:[self axElement:target frame:frame label:label value:nil traits:traits]];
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
    if ([self whyLive]) {
        [list addObject:[self axElement:WHY_BODY frame:[self whyRect:WHY_BODY] label:[self whySpoken] value:nil traits:UIAccessibilityTraitStaticText]];
        for (int i = 0; i < game.size; i++) {
            NSString *label = [NSString stringWithFormat:@"%@ %d, %@ %d", text[S_ROWLABEL], i / game.n + 1, text[S_COLLABEL], i % game.n + 1];
            [list addObject:[self axElement:i frame:[self targetRect:i] label:label value:game.active ? [self cellValue:i] : nil traits:UIAccessibilityTraitStaticText]];
        }
        for (int t = WHY_PREV; t <= WHY_CLOSE; t++) {
            UIAccessibilityTraits traits = UIAccessibilityTraitButton;
            if ((t == WHY_PREV && whyPage == 0) || (t == WHY_NEXT && whyPage >= (int)whyPages.count - 1)) traits |= UIAccessibilityTraitNotEnabled;
            [list addObject:[self axElement:t frame:[self whyRect:t] label:[self whyLabel:t] value:nil traits:traits]];
        }
        return list;
    }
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
        } else if (t >= 400 && t != 410 && t != 420 && ![self menuText:t]) [self menuAction:t];
        return;
    }
    if (t >= WHY_PREV && t <= WHY_BODY) {
        if ([self whyLive]) [self act:t];
        return;
    }
    if (t < 100) [self finish:game_tap(&game, t)];
    else if (t == 302) {
        if ([self explainable]) [self act:t];
    } else if (t >= 100) [self act:t];
}

@end
