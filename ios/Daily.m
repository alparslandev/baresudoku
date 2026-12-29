#include "BoardView.h"

BOOL dailyMenu;
NSString *dailyDay = @"", *dailyMonth = @"";
static NSString *const ARCHIVE_FIRST = @"2025-01-01";

static NSString *dateKey(NSDate *date) {
    NSDateComponents *c = [[NSCalendar currentCalendar] components:NSCalendarUnitYear | NSCalendarUnitMonth | NSCalendarUnitDay fromDate:date];
    return [NSString stringWithFormat:@"%04ld-%02ld-%02ld", (long)c.year, (long)c.month, (long)c.day];
}

NSString *todayKey(void) {
    return dateKey([NSDate date]);
}

static NSDate *dateOf(NSString *day) {
    NSDateComponents *c = [NSDateComponents new];
    c.year = [day substringWithRange:NSMakeRange(0, 4)].integerValue;
    c.month = [day substringWithRange:NSMakeRange(5, 2)].integerValue;
    c.day = [day substringWithRange:NSMakeRange(8, 2)].integerValue;
    return [[NSCalendar currentCalendar] dateFromComponents:c];
}

NSString *shiftDay(NSString *day, int days) {
    return dateKey([[NSCalendar currentCalendar] dateByAddingUnit:NSCalendarUnitDay value:days toDate:dateOf(day) options:0]);
}

int dailySeed(NSString *day, int level) {
    int ymd = (int)[day substringWithRange:NSMakeRange(0, 4)].integerValue * 10000 + (int)[day substringWithRange:NSMakeRange(5, 2)].integerValue * 100 + (int)[day substringWithRange:NSMakeRange(8, 2)].integerValue;
    return ymd * 8 + level + 1;
}

static NSMutableArray *dayLog(NSString *key) {
    NSMutableArray *days = [NSMutableArray array];
    for (NSString *day in [([[NSUserDefaults standardUserDefaults] stringForKey:key] ?: @"") componentsSeparatedByString:@";"]) if (day.length == 10) [days addObject:day];
    return days;
}

void logDay(NSString *key, NSString *day) {
    NSMutableArray *days = dayLog(key);
    if ([days containsObject:day]) return;
    [days addObject:day];
    [days sortUsingSelector:@selector(compare:)];
    while (days.count > 800) [days removeObjectAtIndex:0];
    [[NSUserDefaults standardUserDefaults] setObject:[days componentsJoinedByString:@";"] forKey:key];
}

static BOOL logged(NSString *key, NSString *day) {
    return day.length && [[[NSUserDefaults standardUserDefaults] stringForKey:key] ?: @"" containsString:day];
}

BOOL daySolved(NSString *day) {
    return logged(@"dl", day) || logged(@"dx", day);
}

NSString *dayMark(NSString *day) {
    return logged(@"ds", day) ? @"\u2605" : daySolved(day) ? @"\u2713" : @"";
}

void selectDay(NSString *day) {
    dailyDay = day;
    dailyMonth = [[day substringToIndex:8] stringByAppendingString:@"01"];
}

NSString *dayAt(int number) {
    return shiftDay(dailyMonth, number - 1);
}

void turnMonth(int way) {
    dailyMonth = [[shiftDay(dailyMonth, way < 0 ? -1 : 31) substringToIndex:8] stringByAppendingString:@"01"];
}

BOOL monthTurns(int way) {
    if (way < 0) return [dailyMonth compare:ARCHIVE_FIRST] == NSOrderedDescending;
    return [[shiftDay(dailyMonth, 31) substringToIndex:7] compare:[todayKey() substringToIndex:7]] != NSOrderedDescending;
}

int monthLength(void) {
    return (int)[[NSCalendar currentCalendar] rangeOfUnit:NSCalendarUnitDay inUnit:NSCalendarUnitMonth forDate:dateOf(dailyMonth)].length;
}

int monthSolved(void) {
    int n = 0;
    for (int d = 1, last = monthLength(); d <= last; d++) if (daySolved(dayAt(d))) n++;
    return n;
}

BOOL dailyLocked(void) {
    return dailyMenu && !supporter && ![dailyDay isEqualToString:todayKey()];
}

int dailyStreak(void) {
    NSCalendar *calendar = [NSCalendar currentCalendar];
    NSDate *date = [NSDate date];
    if (!daySolved(dateKey(date))) date = [calendar dateByAddingUnit:NSCalendarUnitDay value:-1 toDate:date options:0];
    int n = 0;
    while (daySolved(dateKey(date))) {
        n++;
        date = [calendar dateByAddingUnit:NSCalendarUnitDay value:-1 toDate:date options:0];
    }
    return n;
}

@implementation BoardView (Daily)

- (NSString *)dateText:(NSString *)day {
    return [NSDateFormatter localizedStringFromDate:dateOf(day) dateStyle:NSDateFormatterLongStyle timeStyle:NSDateFormatterNoStyle];
}

- (NSString *)monthText:(NSString *)day {
    NSDateFormatter *formatter = [NSDateFormatter new];
    [formatter setLocalizedDateFormatFromTemplate:@"yMMMM"];
    return [formatter stringFromDate:dateOf(day)];
}

- (NSString *)dailySpoken:(int)target {
    if (target < MENU_DAY) return [self monthText:shiftDay(dailyMonth, target == 415 ? -1 : 31)];
    NSString *day = dayAt(target - MENU_DAY), *mark = dayMark(day);
    return mark.length ? [NSString stringWithFormat:@"%@ %@", [self dateText:day], mark] : [self dateText:day];
}

@end
