#include "BoardView.h"
#include "Texts.h"

static NSString *const EN[] = {@"Easy", @"Medium", @"Hard", @"Expert", @"Undo", @"Erase", @"Notes", @"Fill notes", @"Hint",
    @"New game", @"Show mistakes", @"On", @"Off", @"Cancel", @"Solved!", @"Preparing…", @"This digit is wrong",
    @"Only one candidate here: #", @"Only place for # in this row", @"Only place for # in this column",
    @"Only place for # in this box", @"Tap hint again to place it", @"Locked candidates", @"Pair or triple",
    @"X-Wing", @"Y-Wing", @"Swordfish", @"XYZ-Wing", @"Bare Sudoku", @"Restart", @"Row", @"Column", @"# left",
    @"Skyscraper", @"2-String Kite", @"W-Wing", @"Unique Rectangle",
    @"Naked Quad", @"Hidden Quad", @"Jellyfish", @"Finned X-Wing", @"Finned Swordfish", @"Finned Jellyfish",
    @"Empty Rectangle", @"Remote Pair", @"WXYZ-Wing", @"Unique Rectangle Type 2", @"Unique Rectangle Type 3",
    @"Unique Rectangle Type 4", @"Unique Rectangle Type 5", @"Unique Rectangle Type 6", @"Hidden Rectangle", @"BUG+1",
    @"X-Chain", @"XY-Chain", @"Continuous Nice Loop", @"AIC", @"Grouped AIC", @"Sue de Coq", @"ALS-XZ",
    @"ALS-XY-Wing", @"Death Blossom", @"ALS Chain",
    @"Nishio Forcing Chain", @"Cell Forcing Chain", @"Unit Forcing Chain", @"Dynamic Forcing Net",
    @"Nested Forcing Net", @"Sashimi X-Wing", @"Sashimi Swordfish", @"Sashimi Jellyfish", @"Master",
    @"Daily Sudoku", @"Share", @"Play Sudoku", @"Statistics", @"Solved", @"Best time", @"Average time", @"Daily streak",
    @"Explain", @"Show timer", @"Color", @"Corner", @"★ Rate Bare Sudoku",
    @"For supporters: Killer, Diagonal, themes, archive", @"Become a supporter",
    @"Tip", @"Restore purchases", @"Thank you for your support!", @"Waiting for the App Store\u2026", @"Purchase failed",
    @"App Store is not available", @"No purchases to restore", @"Theme", @"Blue", @"Green", @"Purple", @"Teal", @"Beige", @"Navy", @"Olive", @"Pink",
    @"\u2039 Previous day", @"Next day \u203a", @"Variants", @"Only place for # in this diagonal", @"This cell is #",
    @"Cage sum: #", @"Waiting for the store\u2026", @"The store is not available", @"Diagonal Sudoku", @"Killer Sudoku", @"Mini Sudoku 6\u00d76", @"Mistake limit", @"Mistakes", @"Continue", @"Settings", @"Finish", @"Redo", @"Mini Sudoku 3\u00d73", @"Want to try our other games?", @"Leaderboard"};
enum { TEXT_TOTAL = sizeof(EN) / sizeof(EN[0]) };
static const unsigned char TEXT_SLOTS[] = {0, 1, 2, 3, S_UNDO, S_ERASE, S_NOTE, S_FILL, S_HINT, S_NEW, S_ERRORS, S_ON, S_OFF, S_CANCEL, S_SOLVED,
    S_PREPARING, S_WRONG, S_NAKED, S_ROW, S_COL, S_BOX, S_AGAIN, S_TECH, S_TECH + 1, S_RESTART, S_ROWLABEL, S_COLLABEL, S_LEFT,
    S_MASTER, S_DAILY, S_SHARE, S_PLAY, S_STATS, S_PLAYED, S_BEST, S_AVERAGE, S_STREAK, S_EXPLAIN, S_TIMER, S_COLOR, S_CORNER,
    S_RATE, S_THEME, S_THEME_NAME, S_THEME_NAME + 1, S_THEME_NAME + 2, S_THEME_NAME + 3, S_THEME_NAME + 4, S_LIMIT, S_MISTAKES, S_RESUME,
    S_SUPPORT_PERKS, S_BECOME, S_TIP, S_RESTORE, S_THANKS, S_STORE_WAIT, S_STORE_FAIL,
    S_STORE_OFF, S_NOTHING, S_PREV_DAY, S_NEXT_DAY, S_VARIANTS, S_DIAG, S_REVEAL, S_CAGE, S_STORE_WAIT_ANY, S_STORE_OFF_ANY,
    S_SETTINGS, S_THEME_NAME + 5, S_THEME_NAME + 6, S_THEME_NAME + 7, S_FINISH, S_REDO, S_LEADERBOARD, S_MORE};
_Static_assert(sizeof(TEXT_SLOTS) == TEXT_KEYS, "TEXT_SLOTS");
NSString *localized[TEXT_TOTAL];
NSString *const DIGITS[] = {@"", @"1", @"2", @"3", @"4", @"5", @"6", @"7", @"8", @"9"};

static NSString *languageCode(NSString *tag) {
    NSLocale *locale = [NSLocale localeWithLocaleIdentifier:tag];
    NSString *language = locale.languageCode ?: @"";
    NSString *script = locale.scriptCode;
    if ([language isEqualToString:@"zh"]) {
        BOOL traditional = script ? [script isEqualToString:@"Hant"] : [@[@"TW", @"HK", @"MO"] containsObject:locale.countryCode ?: @""];
        return traditional ? @"zh-Hant" : @"zh-Hans";
    }
    if ([language isEqualToString:@"az"] && [script isEqualToString:@"Arab"]) return @"azb";
    if ([language isEqualToString:@"fil"]) return @"tl";
    if ([language isEqualToString:@"no"] || [language isEqualToString:@"nn"]) return @"nb";
    if ([language isEqualToString:@"iw"]) return @"he";
    if ([language isEqualToString:@"in"]) return @"id";
    return language;
}

NSString *loadTexts(void) {
    for (int i = 0; i < TEXT_TOTAL; i++) localized[i] = EN[i];
    NSData *packed = [NSData dataWithBytesNoCopy:(void *)TEXT_PACK length:sizeof(TEXT_PACK) freeWhenDone:NO];
    NSData *raw = [packed decompressedDataUsingAlgorithm:NSDataCompressionAlgorithmZlib error:nil];
    if (raw.length != TEXT_RAW) return nil;
    const char *bytes = raw.bytes;
    for (NSString *tag in [NSLocale preferredLanguages]) {
        NSString *code = languageCode(tag);
        if ([code isEqualToString:@"en"]) return nil;
        NSData *head = [[NSString stringWithFormat:@"\x1e%@\n", code] dataUsingEncoding:NSUTF8StringEncoding];
        NSRange found = [raw rangeOfData:head options:0 range:NSMakeRange(0, raw.length)];
        if (found.location == NSNotFound) continue;
        NSUInteger at = NSMaxRange(found);
        for (int key = 0; key < TEXT_KEYS; key++) {
            NSUInteger end = at;
            while (end < raw.length && bytes[end] != '\n') end++;
            NSString *value = [[NSString alloc] initWithBytes:bytes + at length:end - at encoding:NSUTF8StringEncoding];
            if (value.length) localized[TEXT_SLOTS[key]] = value;
            at = end + 1;
        }
        return code;
    }
    return nil;
}
