#include "app.h"

enum { LOG_MAX = 800 };

static Day dayOf(int y, int m, int d) {
    Day out;
    char buf[40];
    snprintf(buf, sizeof buf, "%04d-%02d-%02d", y, m, d);
    memcpy(out.s, buf, 10);
    out.s[10] = 0;
    return out;
}

Day todayKey(void) {
    const char *forced = getenv("BARESUDOKU_TODAY");
    if (forced && strlen(forced) == 10) {
        Day out;
        memcpy(out.s, forced, 11);
        return out;
    }
    time_t now = time(NULL);
    struct tm t;
    localtime_r(&now, &t);
    return dayOf(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday);
}

void dayParts(const char *day, int *y, int *m, int *d) {
    *y = atoi(day);
    *m = atoi(day + 5);
    *d = atoi(day + 8);
}

Day shiftDay(const char *day, int days) {
    struct tm t;
    memset(&t, 0, sizeof t);
    int y, m, d;
    dayParts(day, &y, &m, &d);
    t.tm_year = y - 1900;
    t.tm_mon = m - 1;
    t.tm_mday = d + days;
    t.tm_hour = 12;
    t.tm_isdst = -1;
    mktime(&t);
    return dayOf(t.tm_year + 1900, t.tm_mon + 1, t.tm_mday);
}

int dailySeed(const char *day, int level) {
    int y, m, d;
    dayParts(day, &y, &m, &d);
    return (y * 10000 + m * 100 + d) * 8 + level + 1;
}

static bool dayLogged(const char *key, const char *day) {
    return day[0] && strstr(prefStr(key), day) != NULL;
}

static int compareDays(const void *a, const void *b) {
    return strcmp((const char *)a, (const char *)b);
}

void logDay(const char *key, const char *day) {
    if (dayLogged(key, day)) return;
    char (*days)[11] = malloc(sizeof(char[11]) * (LOG_MAX + 2));
    int n = 0;
    for (const char *p = prefStr(key); *p;) {
        const char *e = strchr(p, ';');
        size_t len = e ? (size_t)(e - p) : strlen(p);
        if (len == 10 && n <= LOG_MAX) {
            memcpy(days[n], p, 10);
            days[n++][10] = 0;
        }
        if (!e) break;
        p = e + 1;
    }
    memcpy(days[n++], day, 11);
    qsort(days, (size_t)n, sizeof days[0], compareDays);
    int first = n > LOG_MAX ? n - LOG_MAX : 0;
    char *joined = malloc((size_t)(n - first) * 11 + 1);
    size_t len = 0;
    for (int i = first; i < n; i++) {
        if (i > first) joined[len++] = ';';
        memcpy(joined + len, days[i], 10);
        len += 10;
    }
    joined[len] = 0;
    prefSet(key, joined);
    free(joined);
    free(days);
}

bool daySolved(const char *day) {
    return dayLogged("dl", day) || dayLogged("dx", day);
}

bool dayClean(const char *day) {
    return dayLogged("ds", day);
}

void selectDay(const char *day) {
    memcpy(dailyDay, day, 11);
    memcpy(dailyMonth, day, 11);
    memcpy(dailyMonth + 8, "01", 2);
}

Day dayAt(int number) {
    return shiftDay(dailyMonth, number - 1);
}

int monthLength(void) {
    int n = 28;
    while (strncmp(dayAt(n + 1).s, dailyMonth, 7) == 0) n++;
    return n;
}

int monthSolved(void) {
    int n = 0;
    for (int d = 1, last = monthLength(); d <= last; d++) if (daySolved(dayAt(d).s)) n++;
    return n;
}

int dailyStreak(void) {
    Day d = todayKey();
    if (!daySolved(d.s)) d = shiftDay(d.s, -1);
    int n = 0;
    while (daySolved(d.s)) {
        n++;
        d = shiftDay(d.s, -1);
    }
    return n;
}
