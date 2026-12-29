#include "app.h"

const wchar_t *const DIGITS[] = {L"", L"1", L"2", L"3", L"4", L"5", L"6", L"7", L"8", L"9"};

Str format(const wchar_t *f, ...) {
    Str out;
    va_list args;
    va_start(args, f);
    _vsnwprintf(out.s, 511, f, args);
    va_end(args);
    out.s[511] = 0;
    return out;
}

static Str replaceHash(const wchar_t *s, const wchar_t *with) {
    Str out;
    size_t n = 0, w = wcslen(with);
    for (; *s && n < 500; s++) {
        if (*s == L'#') {
            for (size_t k = 0; k < w && n < 500; k++) out.s[n++] = with[k];
        } else {
            out.s[n++] = *s;
        }
    }
    out.s[n] = 0;
    return out;
}

Str widen(const char *s) {
    Str out;
    MultiByteToWideChar(CP_UTF8, 0, s, -1, out.s, 512);
    out.s[511] = 0;
    return out;
}

void digitString(const int *values, wchar_t *out) {
    for (int i = 0; i < 81; i++) out[i] = (wchar_t)(L'0' + values[i]);
    out[81] = 0;
}

Str clockString(int64_t ms) {
    int sec = (int)(ms / 1000), min = sec / 60;
    sec %= 60;
    int hour = min / 60;
    min %= 60;
    return hour > 0 ? format(L"%d:%02d:%02d", hour, min, sec) : format(L"%d:%02d", min, sec);
}

const wchar_t *levelName(int level) {
    return text[level < 4 ? level : S_MASTER];
}

Str levelText() {
    const wchar_t *name = levelName(game.level);
    if (game.rating <= 0) return format(L"%ls", name);
    wchar_t sep[8] = L".";
    GetLocaleInfoEx(LOCALE_NAME_USER_DEFAULT, LOCALE_SDECIMAL, sep, 8);
    return format(L"%ls %d%ls%d", name, game.rating / 10, sep, game.rating % 10);
}

Str dateText(const char *day) {
    Str out;
    SYSTEMTIME st;
    memset(&st, 0, sizeof st);
    int y, m, d;
    dayParts(day, &y, &m, &d);
    st.wYear = (WORD)y;
    st.wMonth = (WORD)m;
    st.wDay = (WORD)d;
    if (!GetDateFormatEx(LOCALE_NAME_USER_DEFAULT, DATE_LONGDATE, &st, NULL, out.s, 512, NULL)) out = widen(day);
    return out;
}

Str monthText(const char *day) {
    Str out;
    SYSTEMTIME st;
    memset(&st, 0, sizeof st);
    int y, m, d;
    dayParts(day, &y, &m, &d);
    st.wYear = (WORD)y;
    st.wMonth = (WORD)m;
    st.wDay = 1;
    if (!GetDateFormatEx(LOCALE_NAME_USER_DEFAULT, DATE_YEARMONTH, &st, NULL, out.s, 512, NULL)) out = format(L"%d/%d", m, y);
    return out;
}

Str hintMessage() {
    if (game.hintKind == HINT_WRONG) return format(L"%ls", text[S_WRONG]);
    int u = game.hintUnit;
    Str s = replaceHash(text[u == 0 ? S_ROW : u == 1 ? S_COL : u == 2 ? S_BOX : u == 4 ? S_DIAG : u == 5 ? S_REVEAL : S_NAKED], DIGITS[game.hintDigit]);
    int t = game.hintTech;
    if (t > 0) s = format(L"%ls (%ls)", s.s, text[t < 7 ? S_TECH + t - 1 : S_TECH_EXTRA + t - 7]);
    return s;
}
