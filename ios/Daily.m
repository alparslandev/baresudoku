#include "BoardView.h"

BOOL dailyMenu;
NSString *dailyDay = @"";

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

BOOL daySolved(NSString *day) {
    return [dayLog(@"dl") containsObject:day] || [dayLog(@"dx") containsObject:day];
}

int dailyStreak(void) {
    NSArray *days = dayLog(@"dl");
    NSCalendar *calendar = [NSCalendar currentCalendar];
    NSDate *date = [NSDate date];
    if (![days containsObject:dateKey(date)]) date = [calendar dateByAddingUnit:NSCalendarUnitDay value:-1 toDate:date options:0];
    int n = 0;
    while ([days containsObject:dateKey(date)]) {
        n++;
        date = [calendar dateByAddingUnit:NSCalendarUnitDay value:-1 toDate:date options:0];
    }
    return n;
}

@implementation BoardView (Daily)

- (NSString *)dateText:(NSString *)day {
    return [NSDateFormatter localizedStringFromDate:dateOf(day) dateStyle:NSDateFormatterLongStyle timeStyle:NSDateFormatterNoStyle];
}

@end
