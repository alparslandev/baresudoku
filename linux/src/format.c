#include "app.h"
#include <langinfo.h>
#include <locale.h>

const char *const DIGITS[] = {"", "1", "2", "3", "4", "5", "6", "7", "8", "9"};

Str format(const char *f, ...) {
    Str out;
    va_list args;
    va_start(args, f);
    vsnprintf(out.s, sizeof out.s, f, args);
    va_end(args);
    return out;
}

static Str replaceHash(const char *s, const char *with) {
    Str out;
    size_t n = 0, w = strlen(with), cap = sizeof out.s - 1;
    for (; *s && n < cap; s++) {
        if (*s == '#') {
            for (size_t k = 0; k < w && n < cap; k++) out.s[n++] = with[k];
        } else {
            out.s[n++] = *s;
        }
    }
    out.s[n] = 0;
    return out;
}

void digitString(const int *values, char *out) {
    for (int i = 0; i < 81; i++) out[i] = (char)('0' + values[i]);
    out[81] = 0;
}

Str clockString(int64_t ms) {
    int sec = (int)(ms / 1000), min = sec / 60;
    sec %= 60;
    int hour = min / 60;
    min %= 60;
    return hour > 0 ? format("%d:%02d:%02d", hour, min, sec) : format("%d:%02d", min, sec);
}

const char *levelName(int level) {
    return text[level < 4 ? level : S_MASTER];
}

Str levelText(void) {
    const char *name = levelName(game.level);
    if (game.rating <= 0) return format("%s", name);
    const char *sep = localeconv()->decimal_point;
    if (!sep || !sep[0]) sep = ".";
    return format("%s %d%s%d", name, game.rating / 10, sep, game.rating % 10);
}

static const char *longDatePattern(void) {
    const char *f = nl_langinfo(D_FMT);
    for (const char *p = f; *p; p++) if ((unsigned char)*p >= 128) return f;
    const char *day = strpbrk(f, "de"), *month = strpbrk(f, "mbB"), *year = strpbrk(f, "yYC");
    if (!day || !month || !year) return "%B %-d, %Y";
    if (year < month && year < day) return "%Y %B %-d";
    if (month < day) return "%B %-d, %Y";
    return "%-d %B %Y";
}

static Str dateAs(const char *day, const char *pattern) {
    int y, m, d;
    dayParts(day, &y, &m, &d);
    GDateTime *t = g_date_time_new_local(y, m, d, 12, 0, 0);
    char *s = t ? g_date_time_format(t, pattern) : NULL;
    Str out = format("%s", s ? s : day);
    g_free(s);
    if (t) g_date_time_unref(t);
    return out;
}

Str dateText(const char *day) {
    return dateAs(day, longDatePattern());
}

Str monthText(const char *day) {
    const char *order = longDatePattern();
    return dateAs(day, strpbrk(order, "yYC") < strpbrk(order, "mbB") ? "%Y %OB" : "%OB %Y");
}

Str hintMessage(void) {
    if (game.hintKind == HINT_WRONG) return format("%s", text[S_WRONG]);
    int u = game.hintUnit;
    Str s = replaceHash(text[u == 0 ? S_ROW : u == 1 ? S_COL : u == 2 ? S_BOX : u == 4 ? S_DIAG : u == 5 ? S_REVEAL : S_NAKED], DIGITS[game.hintDigit]);
    int t = game.hintTech;
    if (t > 0) s = format("%s (%s)", s.s, text[t < 7 ? S_TECH + t - 1 : S_TECH_EXTRA + t - 7]);
    return s;
}
