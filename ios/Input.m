#include "BoardView.h"

@implementation BoardView (Input)

- (void)touchesBegan:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    if (touches.anyObject.type == UITouchTypeIndirect) return;
    [self downAt:[touches.anyObject locationInView:self]];
}

- (void)touchesMoved:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    if (touches.anyObject.type == UITouchTypeIndirect) return;
    [self moveAt:[touches.anyObject locationInView:self]];
}

- (void)touchesEnded:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    if (touches.anyObject.type == UITouchTypeIndirect) return;
    [self upAt:[touches.anyObject locationInView:self]];
}

- (void)downAt:(CGPoint)p {
    [self input];
    if ([self overlay]) {
        downTarget = statsOpen ? [self statsTargetAt:p] : [self menuTargetAt:p];
        return;
    }
    if (pendingLevel >= 0) return;
    int t = [self targetAt:p];
    downTarget = t;
    if (t >= 0 && t < 100) [self finish:game_tap(&game, t)];
}

- (void)moveAt:(CGPoint)p {
    if ([self overlay] || pendingLevel >= 0) return;
    int t = [self targetAt:p];
    if (t >= 0 && t < 100 && t != downTarget) {
        downTarget = -1;
        if (game.active && game.selected != t) {
            game_select(&game, t);
            [self setNeedsDisplay];
        }
    }
}

- (void)upAt:(CGPoint)p {
    if ([self overlay]) {
        int t = statsOpen ? [self statsTargetAt:p] : [self menuTargetAt:p];
        if (t == downTarget) {
            if (statsOpen) [self closeStats];
            else [self menuAction:downTarget];
        }
        downTarget = -1;
        return;
    }
    int t = [self targetAt:p];
    if (t >= 100 && t == downTarget) [self act:t];
    downTarget = -1;
}

- (void)touchesCancelled:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    downTarget = -1;
}

- (void)moveSelection:(int)dir {
    if (!game.active || game_over(&game)) return;
    int n = game.n;
    int i = game.selected < 0 ? 0 : game.selected;
    int r = i / n, c = i % n;
    if (dir == 0) r = (r + n - 1) % n;
    else if (dir == 1) r = (r + 1) % n;
    else if (dir == 2) c = (c + n - 1) % n;
    else c = (c + 1) % n;
    game_select(&game, r * n + c);
    [self setNeedsDisplay];
}

- (int)neighborOf:(int)from dir:(int)dir {
    CGRect a = [self targetRect:from];
    CGFloat ax = CGRectGetMidX(a), ay = CGRectGetMidY(a);
    int best = from;
    CGFloat bestScore = 1e9;
    BOOL row = [self rowAction] != ROW_NONE;
    for (int t = 0; t <= ROW_TARGET; t++) {
        if (t == from || (t >= game.size && t < 100) || (t >= 100 + game.n && t < 200) || (t >= 200 + TOOLS && t < 300) || t == 301 || (t == 302 && ![self explainable]) || (t == ROW_TARGET && !row)) continue;
        CGRect b = [self targetRect:t];
        CGFloat dx = CGRectGetMidX(b) - ax, dy = CGRectGetMidY(b) - ay;
        CGFloat primary = dir == 0 ? -dy : dir == 1 ? dy : dir == 2 ? -dx : dx;
        CGFloat secondary = fabs(dir < 2 ? dx : dy);
        if (primary < boardSize / MAX(game.n, 6) * 0.4) continue;
        CGFloat score = primary + secondary * 2;
        if (score < bestScore) {
            bestScore = score;
            best = t;
        }
    }
    return best;
}

- (void)drawRing:(CGRect)r {
    CGContextRef c = UIGraphicsGetCurrentContext();
    CGFloat w = MIN(cell, boardSize / 6) * 0.08;
    strokeSetup(c, cAccent, w);
    CGContextAddPath(c, [UIBezierPath bezierPathWithRoundedRect:CGRectInset(r, w * 0.6, w * 0.6) cornerRadius:w * 1.5].CGPath);
    CGContextStrokePath(c);
}

- (void)moveCursor:(int)dir {
    if (pendingLevel >= 0) return;
    if ([self overlay]) {
        if (statsOpen) return;
        [self layoutMenu];
        menuCursor = MAX(0, MIN([self menuFlatCount] - 1, menuCursor + (dir == 0 || dir == 2 ? -1 : 1)));
    } else {
        cursor = [self neighborOf:cursor dir:dir];
    }
    [self setNeedsDisplay];
}

- (void)swipe:(UISwipeGestureRecognizer *)g {
    UISwipeGestureRecognizerDirection d = g.direction;
    [self moveCursor:d == UISwipeGestureRecognizerDirectionUp ? 0 : d == UISwipeGestureRecognizerDirectionDown ? 1 : d == UISwipeGestureRecognizerDirectionLeft ? 2 : 3];
}

- (BOOL)handlePress:(UIPress *)press {
    int dir = -1, digit = 0, tool = 0;
    BOOL select = NO, menu = NO, play = NO, escape = NO;
    UIKey *key = press.key;
    if (key) {
        UIKeyboardHIDUsage u = key.keyCode;
        if (u >= UIKeyboardHIDUsageKeyboard1 && u <= UIKeyboardHIDUsageKeyboard9) digit = (int)(u - UIKeyboardHIDUsageKeyboard1 + 1);
        else if (u >= UIKeyboardHIDUsageKeypad1 && u <= UIKeyboardHIDUsageKeypad9) digit = (int)(u - UIKeyboardHIDUsageKeypad1 + 1);
        else if (u == UIKeyboardHIDUsageKeyboardUpArrow) dir = 0;
        else if (u == UIKeyboardHIDUsageKeyboardDownArrow) dir = 1;
        else if (u == UIKeyboardHIDUsageKeyboardLeftArrow) dir = 2;
        else if (u == UIKeyboardHIDUsageKeyboardRightArrow) dir = 3;
        else if (u == UIKeyboardHIDUsageKeyboardDeleteOrBackspace || u == UIKeyboardHIDUsageKeyboardDeleteForward) tool = 201;
        else if (u == UIKeyboardHIDUsageKeyboardU) tool = key.modifierFlags & UIKeyModifierShift ? REDO_KEY : 200;
        else if (u == UIKeyboardHIDUsageKeyboardZ && (key.modifierFlags & UIKeyModifierCommand)) tool = key.modifierFlags & UIKeyModifierShift ? REDO_KEY : 200;
        else if (u == UIKeyboardHIDUsageKeyboardN) tool = 202;
        else if (u == UIKeyboardHIDUsageKeyboardF) tool = 203;
        else if (u == UIKeyboardHIDUsageKeyboardH) tool = 204;
        else if (u == UIKeyboardHIDUsageKeyboardC) tool = 205;
        else if (u == UIKeyboardHIDUsageKeyboardEscape) escape = YES;
        else if (u == UIKeyboardHIDUsageKeyboardReturnOrEnter || u == UIKeyboardHIDUsageKeyboardSpacebar) select = YES;
        else return NO;
    } else {
        switch (press.type) {
            case UIPressTypeUpArrow: dir = 0; break;
            case UIPressTypeDownArrow: dir = 1; break;
            case UIPressTypeLeftArrow: dir = 2; break;
            case UIPressTypeRightArrow: dir = 3; break;
            case UIPressTypeSelect: select = YES; break;
            case UIPressTypeMenu: menu = YES; break;
            case UIPressTypePlayPause: play = YES; break;
            default: return NO;
        }
    }
    if (pendingLevel >= 0) return !menu;
    [self input];
    if (![self overlay] && [self whyLive]) {
        if (dir == 2 || dir == 3) {
            [self act:dir == 2 ? WHY_PREV : WHY_NEXT];
            return YES;
        }
        if (select || menu || escape || play) {
            [self act:WHY_CLOSE];
            return YES;
        }
        if (dir >= 0) return YES;
        [self hideWhy];
    }
    if ([self overlay]) {
        if (statsOpen) {
            if (select || menu || escape || play) {
                [self closeStats];
                return YES;
            }
            return dir >= 0;
        }
        if (dir >= 0) {
            [self moveCursor:dir];
            return YES;
        }
        if (select) {
            [self layoutMenu];
            [self menuAction:[self menuFlatTarget:menuCursor]];
            return YES;
        }
        if ((menu || escape) && variantsOpen) {
            [self menuAction:453];
            return YES;
        }
        if ((menu || escape) && menuPage != PAGE_MAIN) {
            [self menuAction:MENU_BACK];
            return YES;
        }
        if ((menu || escape || play) && [self cancellable]) {
            [self closeMenu];
            return YES;
        }
        return !menu;
    }
    if (digit) {
        [self act:99 + digit];
        return YES;
    }
    if (tool) {
        [self act:tool];
        return YES;
    }
    if (escape) {
        if (colorMode) [self act:205];
        else if (game.sticky) [self act:99 + game.sticky];
        else [self openMenu];
        return YES;
    }
    if (play) {
        [self openMenu];
        return YES;
    }
#if TARGET_OS_TV
    if (dir >= 0) {
        [self moveCursor:dir];
        return YES;
    }
    if (select) {
        if (cursor < 100) [self finish:game_tap(&game, cursor)];
        else [self act:cursor];
        return YES;
    }
#else
    if (dir >= 0) {
        [self moveSelection:dir];
        return YES;
    }
#endif
    return NO;
}

@end
