#include "BoardView.h"
#include "ExplainTexts.h"

static Explainer whyText;
static BOOL whyLoaded;

static BOOL rightToLeft(NSString *code) {
    return [@[@"ar", @"fa", @"he", @"ur", @"ug", @"azb"] containsObject:code ?: @""];
}

@implementation BoardView (Why)

- (BOOL)loadWhy {
    if (whyLoaded) return whyText.block != NULL;
    whyLoaded = YES;
    NSData *packed = [NSData dataWithBytesNoCopy:(void *)EXPLAIN_PACK length:sizeof(EXPLAIN_PACK) freeWhenDone:NO];
    NSData *raw = [packed decompressedDataUsingAlgorithm:NSDataCompressionAlgorithmZlib error:nil];
    if (raw.length != EXPLAIN_RAW) return NO;
    return explain_language(&whyText, raw.bytes, raw.length, (langCode ?: @"en").UTF8String) != 0;
}

- (BOOL)showWhy {
    if (variant || ![self loadWhy]) return NO;
    int n = explain_hint(&whyText, game.value, game.given);
    if (n == 0) return NO;
    const ExplainSection *last = &whyText.sections[n - 1];
    if (last->cell != game.hintCell || last->digit != game.hintDigit) return NO;
    whyOpen = YES;
    whyPage = 0;
    whyPages = nil;
    return YES;
}

- (void)hideWhy {
    whyOpen = NO;
    whyPages = nil;
}

- (BOOL)whyLive {
    if (whyOpen && !(game.active && game_hint_active(&game) && game.hintKind == HINT_PLACE && !variant)) [self hideWhy];
    return whyOpen;
}

- (const ExplainSection *)whySection {
    if (![self whyLive] || whyText.sectionCount == 0) return NULL;
    [self arrangeWhy];
    return &whyText.sections[whyPages.count ? [whyPages[whyPage][@"section"] intValue] : 0];
}

- (void)turnWhy:(int)step {
    [self arrangeWhy];
    int to = whyPage + step;
    if (to >= 0 && to < (int)whyPages.count) whyPage = to;
}

- (NSString *)whyTitle:(const ExplainSection *)s {
    if (s->tech == 0) return [self hintMessage];
    int t = s->tech;
    return text[t < 7 ? S_TECH + t - 1 : S_TECH_EXTRA + t - 7];
}

- (NSString *)whyCounter {
    return [NSString stringWithFormat:@"%d/%d", whyPage + 1, (int)whyPages.count];
}

- (void)measureWhy {
    CGFloat top = MIN(toolY, msgY);
    CGFloat bottom = keyY[layoutN - 1] + keyH;
    CGFloat left = MIN(toolX[0], keyX[0]);
    CGFloat right = MAX(toolX[TOOLS - 1] + toolW, keyX[layoutN - 1] + keyW);
    if (landscape) {
        left = msgX;
        right = msgX + msgW;
    }
    whyPanel = CGRectMake(left + toolInset, top + toolInset, right - left - 2 * toolInset, bottom - top - 2 * toolInset);
    CGFloat unit = MIN(msgH, whyPanel.size.height / 6);
    whyHeaderH = unit;
    CGFloat button = unit * 1.05, pad = unit * 0.3;
    whyBodySize = MAX(unit * 0.32, 11 * cell / 40);
    whyRowH = whyBodySize * 1.32;
    CGFloat by = CGRectGetMaxY(whyPanel) - pad * 0.6 - button;
    CGFloat bw = MIN(whyPanel.size.width / 3.4, button * 2.2);
    whyPrev = CGRectMake(whyPanel.origin.x + pad, by, bw, button);
    whyNext = CGRectMake(CGRectGetMaxX(whyPanel) - pad - bw, by, bw, button);
    whyClose = CGRectMake(CGRectGetMidX(whyPanel) - bw / 2, by, bw, button);
    if (rightToLeft(langCode)) {
        CGRect swap = whyPrev;
        whyPrev = whyNext;
        whyNext = swap;
    }
    whyBody = CGRectMake(whyPanel.origin.x + pad, whyPanel.origin.y + whyHeaderH, whyPanel.size.width - 2 * pad, by - pad * 0.6 - whyPanel.origin.y - whyHeaderH);
}

- (NSArray *)wrapWhy:(NSString *)line width:(CGFloat)width {
    NSMutableArray *out = [NSMutableArray array];
    NSMutableString *row = [NSMutableString string];
    for (NSString *word in [line componentsSeparatedByString:@" "]) {
        NSString *joined = row.length ? [NSString stringWithFormat:@"%@ %@", row, word] : word;
        if (textWidth(joined, whyBodySize, 0) <= width) {
            [row setString:joined];
            continue;
        }
        if (row.length) {
            [out addObject:[row copy]];
            [row setString:@""];
        }
        __block NSMutableString *piece = [NSMutableString string];
        [word enumerateSubstringsInRange:NSMakeRange(0, word.length) options:NSStringEnumerationByComposedCharacterSequences usingBlock:^(NSString *ch, NSRange r, NSRange e, BOOL *stop) {
            NSString *next = [piece stringByAppendingString:ch];
            if (piece.length && textWidth(next, whyBodySize, 0) > width) {
                [out addObject:[piece copy]];
                piece = [NSMutableString stringWithString:ch];
            } else {
                [piece setString:next];
            }
        }];
        [row setString:piece];
    }
    [out addObject:row];
    return out;
}

- (void)arrangeWhy {
    [self measureWhy];
    if (whyPages.count && whyBuiltW == whyBody.size.width && whyBuiltH == whyBody.size.height) return;
    int at = MIN(whyPage, (int)whyPages.count - 1);
    int keep = whyPages.count ? [whyPages[at][@"section"] intValue] : -1, within = 0;
    for (int i = at - 1; keep >= 0 && i >= 0 && [whyPages[i][@"section"] intValue] == keep; i--) within++;
    whyBuiltW = whyBody.size.width;
    whyBuiltH = whyBody.size.height;
    whyPages = [NSMutableArray array];
    int rows = MAX(1, (int)(whyBody.size.height / whyRowH));
    for (int i = 0; i < whyText.sectionCount; i++) {
        const ExplainSection *s = &whyText.sections[i];
        NSMutableArray *page = [NSMutableArray array];
        [whyPages addObject:@{@"section": @(i), @"rows": page}];
        BOOL gap = NO;
        for (int k = 0; k < s->count; k++) {
            NSString *line = [NSString stringWithUTF8String:whyText.lines[s->first + k]] ?: @"";
            if (!line.length) {
                gap = page.count > 0;
                continue;
            }
            NSArray *wrapped = [self wrapWhy:line width:whyBody.size.width];
            if (page.count && (int)(page.count + wrapped.count + (gap ? 1 : 0)) > rows) {
                page = [NSMutableArray array];
                [whyPages addObject:@{@"section": @(i), @"rows": page}];
                gap = NO;
            }
            for (NSUInteger w = 0; w < wrapped.count; w++) {
                if (gap && w == 0) [page addObject:[NSNull null]];
                if ((int)page.count >= rows && w > 0) {
                    page = [NSMutableArray array];
                    [whyPages addObject:@{@"section": @(i), @"rows": page}];
                }
                [page addObject:wrapped[w]];
            }
            gap = NO;
        }
    }
    whyPage = 0;
    for (int i = 0; keep >= 0 && i < (int)whyPages.count; i++) {
        if ([whyPages[i][@"section"] intValue] == keep) {
            whyPage = i;
            while (within-- > 0 && whyPage + 1 < (int)whyPages.count && [whyPages[whyPage + 1][@"section"] intValue] == keep) whyPage++;
            break;
        }
    }
}

- (void)whyButton:(CGRect)r mark:(NSString *)mark enabled:(BOOL)enabled {
    fillRect(r.origin.x, r.origin.y, CGRectGetMaxX(r), CGRectGetMaxY(r), cBg, r.size.height * 0.3);
    drawText(mark, CGRectGetMidX(r), CGRectGetMidY(r), r.size.height * 0.62, enabled ? cAccent : cMuted, 1);
}

- (void)drawWhy {
    const ExplainSection *s = [self whySection];
    if (!s) return;
    fillRect(whyPanel.origin.x, whyPanel.origin.y, CGRectGetMaxX(whyPanel), CGRectGetMaxY(whyPanel), cKey, toolW * 0.15);
    BOOL flip = rightToLeft(langCode);
    NSString *head = [self whyTitle:s], *count = [self whyCounter];
    CGFloat countSize = whyHeaderH * 0.34, countW = textWidth(count, countSize, 0);
    CGFloat headSize = fit(head, whyHeaderH * 0.4, whyBody.size.width - countW - whyHeaderH * 0.4);
    CGFloat headW = textWidth(head, headSize, 1);
    CGFloat hy = whyPanel.origin.y + whyHeaderH * 0.55;
    CGFloat bl = whyBody.origin.x, br = CGRectGetMaxX(whyBody);
    drawText(head, flip ? br - headW / 2 : bl + headW / 2, hy, headSize, cAccent, 1);
    drawText(count, flip ? bl + countW / 2 : br - countW / 2, hy, countSize, cMuted, 0);
    NSArray *rows = whyPages[whyPage][@"rows"];
    CGFloat y = whyBody.origin.y;
    for (id row in rows) {
        if (row == [NSNull null]) {
            y += whyRowH * 0.5;
            continue;
        }
        CGFloat w = textWidth(row, whyBodySize, 0);
        drawText(row, flip ? br - w / 2 : bl + w / 2, y + whyRowH * 0.5, whyBodySize, cKeyText, 0);
        y += whyRowH;
    }
    [self whyButton:whyPrev mark:flip ? @"\u203a" : @"\u2039" enabled:whyPage > 0];
    [self whyButton:whyNext mark:flip ? @"\u2039" : @"\u203a" enabled:whyPage < (int)whyPages.count - 1];
    fillRect(whyClose.origin.x, whyClose.origin.y, CGRectGetMaxX(whyClose), CGRectGetMaxY(whyClose), cBg, whyClose.size.height * 0.3);
    drawGlyph(G_CLOSE, CGRectGetMidX(whyClose), CGRectGetMidY(whyClose), whyClose.size.height * 0.32, cKeyText);
}

- (int)whyTargetAt:(CGPoint)p {
    if (![self whyLive]) return -1;
    [self arrangeWhy];
    if (CGRectContainsPoint(whyPrev, p)) return WHY_PREV;
    if (CGRectContainsPoint(whyNext, p)) return WHY_NEXT;
    if (CGRectContainsPoint(whyClose, p)) return WHY_CLOSE;
    if (CGRectContainsPoint(whyPanel, p)) return WHY_BODY;
    return -1;
}

- (CGRect)whyRect:(int)t {
    [self arrangeWhy];
    return t == WHY_PREV ? whyPrev : t == WHY_NEXT ? whyNext : t == WHY_CLOSE ? whyClose : whyPanel;
}

- (NSString *)whySpoken {
    const ExplainSection *s = [self whySection];
    if (!s) return @"";
    NSMutableString *b = [NSMutableString stringWithFormat:@"%@. %@", [self whyTitle:s], [self whyCounter]];
    for (id row in whyPages[whyPage][@"rows"]) if (row != [NSNull null]) [b appendFormat:@" %@", row];
    return b;
}

- (NSString *)whyLabel:(int)t {
    int total = (int)whyPages.count;
    if (t == WHY_PREV) return [NSString stringWithFormat:@"\u2039 %d/%d", whyPage, total];
    if (t == WHY_NEXT) return [NSString stringWithFormat:@"%d/%d \u203a", whyPage + 2, total];
    if (t == WHY_CLOSE) return text[S_CANCEL];
    return [self whySpoken];
}

- (BOOL)whyAct:(int)t {
    if (t == WHY_PREV || t == WHY_NEXT) [self turnWhy:t == WHY_PREV ? -1 : 1];
    else if (t == WHY_CLOSE) [self hideWhy];
    else if (t != WHY_BODY) return NO;
    [self setNeedsDisplay];
    UIAccessibilityPostNotification(UIAccessibilityLayoutChangedNotification, nil);
    if (t != WHY_CLOSE && whyOpen) UIAccessibilityPostNotification(UIAccessibilityAnnouncementNotification, [self whySpoken]);
    return YES;
}

@end
