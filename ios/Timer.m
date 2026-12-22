#include "BoardView.h"
#include "Awake.h"

@implementation BoardView (Timer)

- (void)shown {
    awake_input(nowMs());
    [self resumeIfAllowed];
}

- (void)hidden {
    game_pause(&game, nowMs());
    [self stopTimer];
    [self setNeedsDisplay];
}

- (void)focusChanged:(BOOL)focused {
    if (focused) {
        [self resumeIfAllowed];
        return;
    }
    game_pause(&game, nowMs());
    [self stopTimer];
    saveGame();
    [self setNeedsDisplay];
}

- (BOOL)focused {
    UIWindow *window = self.window;
    return window && window.isKeyWindow && window.windowScene.activationState == UISceneActivationStateForegroundActive;
}

- (void)input {
    awake_input(nowMs());
    if (idle) {
        idle = NO;
        [self resumeIfAllowed];
    }
}

- (void)resumeIfAllowed {
    if (![self overlay] && !idle && pendingLevel < 0 && [self focused]) game_resume(&game, nowMs());
    [self run];
    [self setNeedsDisplay];
}

- (void)stopTimer {
    [timer invalidate];
    timer = nil;
    awake_release();
}

- (void)run {
    [timer invalidate];
    timer = nil;
    if (!game.running) {
        awake_release();
        return;
    }
    int64_t now = nowMs();
    if (awake_expired(now)) {
        idle = YES;
        game_pause(&game, now);
        awake_release();
        saveGame();
        [self setNeedsDisplay];
        return;
    }
    awake_hold();
    [self setNeedsDisplay];
    timer = [NSTimer scheduledTimerWithTimeInterval:1 target:self selector:@selector(run) userInfo:nil repeats:NO];
}

- (NSString *)clockString:(int64_t)ms {
    int64_t sec = ms / 1000, min = sec / 60;
    sec %= 60;
    int64_t hour = min / 60;
    min %= 60;
    return hour > 0 ? [NSString stringWithFormat:@"%lld:%02lld:%02lld", hour, min, sec] : [NSString stringWithFormat:@"%lld:%02lld", min, sec];
}

@end
