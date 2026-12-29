#include "BoardView.h"

void loadStats(int *a) {
    NSArray *parts = [([[NSUserDefaults standardUserDefaults] stringForKey:@"st"] ?: @"") componentsSeparatedByString:@","];
    for (int i = 0; i < SUDOKU_LEVELS * 4; i++) a[i] = i < (int)parts.count ? MAX(0, [parts[i] intValue]) : 0;
}

static void storeStats(const int *a) {
    NSMutableArray *parts = [NSMutableArray array];
    for (int i = 0; i < SUDOKU_LEVELS * 4; i++) [parts addObject:@(a[i]).stringValue];
    [[NSUserDefaults standardUserDefaults] setObject:[parts componentsJoinedByString:@","] forKey:@"st"];
}

void recordStart(int level) {
    int a[SUDOKU_LEVELS * 4];
    loadStats(a);
    a[level * 4]++;
    storeStats(a);
}

static int priorLevel = -1, priorBest;

int bestBefore(int level, int stored) {
    return level == priorLevel ? priorBest : stored;
}

void recordSolved(int level, int seconds, NSString *day, BOOL archive, BOOL clean) {
    int a[SUDOKU_LEVELS * 4];
    loadStats(a);
    a[level * 4 + 1]++;
    a[level * 4 + 2] += seconds;
    priorLevel = level;
    priorBest = a[level * 4 + 3];
    if (a[level * 4 + 3] == 0 || seconds < a[level * 4 + 3]) a[level * 4 + 3] = seconds;
    storeStats(a);
    if (day.length) logDay(archive ? @"dx" : @"dl", day);
    if (day.length && clean) logDay(@"ds", day);
}

@implementation BoardView (Stats)

- (void)layoutStats {
    CGFloat w = self.bounds.size.width, h = self.bounds.size.height;
    CGFloat base = MIN(w - insetL - insetR, h - insetT - insetB);
    statsW = base * 0.9;
    int a[SUDOKU_LEVELS * 4];
    loadStats(a);
    statsLines = 0;
    for (int level = 0; level < SUDOKU_LEVELS; level++) if (a[level * 4] > 0 || a[level * 4 + 1] > 0) statsLines++;
    CGFloat rows = 1.4 + 1 + statsLines + 1.2 + 1.2;
    statsRowH = MIN(base * 0.085, (h - insetT - insetB) * 0.94 / rows);
    statsX = insetL + (w - insetL - insetR - statsW) / 2;
    statsTop = insetT + (h - insetT - insetB - statsRowH * rows) / 2;
}

- (CGRect)statsCloseRect {
    CGFloat y = statsTop + statsRowH * (1.4 + 1 + statsLines + 1.2);
    CGFloat side = statsRowH * 0.4;
    return CGRectMake(statsX + side, y, statsW - 2 * side, statsRowH);
}

- (NSArray *)statsRow:(int)level stats:(const int *)a {
    int p = a[level * 4], s = a[level * 4 + 1], t = a[level * 4 + 2], b = a[level * 4 + 3];
    return @[[self levelName:level], [NSString stringWithFormat:@"%d / %d", s, p], b > 0 ? [self clockString:(int64_t)b * 1000] : @"-", s > 0 ? [self clockString:(int64_t)llround((double)t / s) * 1000] : @"-"];
}

- (void)drawStats {
    [cDim setFill];
    UIRectFillUsingBlendMode(self.bounds, kCGBlendModeNormal);
    [self layoutStats];
    CGRect close = [self statsCloseRect];
    fillRect(statsX, statsTop, statsX + statsW, CGRectGetMaxY(close) + statsRowH * 0.4, cPanel, statsRowH * 0.3);
    CGFloat cx = statsX + statsW / 2;
    drawText(text[S_STATS], cx, statsTop + statsRowH * 0.75, fit(text[S_STATS], statsRowH * 0.55, statsW * 0.9), cKeyText, 1);
    CGFloat colX[4] = {statsX + statsW * 0.2, statsX + statsW * 0.45, statsX + statsW * 0.66, statsX + statsW * 0.86};
    CGFloat colW = statsW * 0.2;
    CGFloat y = statsTop + statsRowH * 1.4 + statsRowH / 2;
    NSString *head[4] = {@"", text[S_PLAYED], text[S_BEST], text[S_AVERAGE]};
    for (int k = 1; k < 4; k++) drawText(head[k], colX[k], y, fit(head[k], statsRowH * 0.3, colW), cMuted, 0);
    int a[SUDOKU_LEVELS * 4];
    loadStats(a);
    for (int level = 0; level < SUDOKU_LEVELS; level++) {
        if (a[level * 4] == 0 && a[level * 4 + 1] == 0) continue;
        y += statsRowH;
        NSArray *cells = [self statsRow:level stats:a];
        for (int k = 0; k < 4; k++) drawText(cells[k], colX[k], y, fit(cells[k], statsRowH * 0.38, k == 0 ? statsW * 0.28 : colW), cKeyText, k == 0 ? 1 : 0);
    }
    NSString *streak = [NSString stringWithFormat:@"%@: %d", text[S_STREAK], dailyStreak()];
    drawText(streak, cx, y + statsRowH * 1.1, fit(streak, statsRowH * 0.38, statsW * 0.9), cMuted, 0);
    fillRect(close.origin.x, close.origin.y + statsRowH * 0.08, CGRectGetMaxX(close), CGRectGetMaxY(close) - statsRowH * 0.08, cKey, statsRowH * 0.25);
    drawLabel(text[S_CANCEL], G_BACK, close, statsRowH * 0.4, cKeyText, 0);
#if TARGET_OS_TV
    [self drawRing:close];
#endif
}

- (int)statsTargetAt:(CGPoint)p {
    [self layoutStats];
    CGRect close = [self statsCloseRect];
    if (CGRectContainsPoint(close, p)) return 431;
    if (p.x < statsX || p.x > statsX + statsW || p.y < statsTop || p.y > CGRectGetMaxY(close) + statsRowH * 0.4) return 431;
    return 430;
}

- (NSString *)statsSummary {
    NSMutableString *sb = [NSMutableString stringWithString:text[S_STATS]];
    int a[SUDOKU_LEVELS * 4];
    loadStats(a);
    for (int level = 0; level < SUDOKU_LEVELS; level++) {
        if (a[level * 4] == 0 && a[level * 4 + 1] == 0) continue;
        NSArray *cells = [self statsRow:level stats:a];
        [sb appendFormat:@". %@: %@ %@, %@ %@, %@ %@", cells[0], text[S_PLAYED], cells[1], text[S_BEST], cells[2], text[S_AVERAGE], cells[3]];
    }
    [sb appendFormat:@". %@: %d", text[S_STREAK], dailyStreak()];
    return sb;
}

- (void)closeStats {
    statsOpen = NO;
    [self setNeedsDisplay];
    UIAccessibilityPostNotification(UIAccessibilityScreenChangedNotification, nil);
}

@end
