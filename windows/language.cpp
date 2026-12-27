#include "app.h"

static_assert(sizeof(TEXT_SLOTS) == TEXT_KEYS, "TEXT_SLOTS");

static const wchar_t *localized[TEXT_TOTAL];
const wchar_t *const *text = EN;
static wchar_t langCode[16];

const wchar_t *langPath() {
    static wchar_t path[20];
    if (!langCode[0]) return L"";
    _snwprintf(path, 20, L"%ls/", langCode);
    return path;
}

static void languageCodeOf(const wchar_t *tag, char *code, size_t size) {
    char language[12] = "", script[12] = "", region[12] = "", piece[12];
    size_t length = 0;
    int part = 0;
    for (const wchar_t *p = tag;; p++) {
        if (*p == L'-' || *p == L'_' || *p == 0) {
            piece[length] = 0;
            if (part == 0) memcpy(language, piece, length + 1);
            else if (length == 4 && !script[0]) memcpy(script, piece, length + 1);
            else if ((length == 2 || length == 3) && !region[0]) memcpy(region, piece, length + 1);
            part++;
            length = 0;
            if (!*p) break;
            continue;
        }
        wchar_t c = *p >= L'A' && *p <= L'Z' ? *p + 32 : *p;
        if (length < sizeof(piece) - 1) piece[length++] = c < 128 ? (char)c : '?';
    }
    const char *result = language;
    if (!strcmp(language, "zh")) {
        bool traditional = script[0] ? !strcmp(script, "hant") : !strcmp(region, "tw") || !strcmp(region, "hk") || !strcmp(region, "mo");
        result = traditional ? "zh-Hant" : "zh-Hans";
    } else if (!strcmp(language, "az") && !strcmp(script, "arab")) {
        result = "azb";
    } else if (!strcmp(language, "fil")) {
        result = "tl";
    } else if (!strcmp(language, "no") || !strcmp(language, "nn")) {
        result = "nb";
    } else if (!strcmp(language, "iw")) {
        result = "he";
    } else if (!strcmp(language, "in")) {
        result = "id";
    }
    snprintf(code, size, "%s", result);
}

static wchar_t *preferredLanguageTags() {
    const char *forced = getenv("BARESUDOKU_LANG");
    if (forced) {
        size_t size = strlen(forced) + 2;
        wchar_t *tags = (wchar_t *)calloc(size, sizeof(wchar_t));
        if (tags) MultiByteToWideChar(CP_UTF8, 0, forced, -1, tags, (int)size - 1);
        return tags;
    }
    ULONG count = 0, size = 0;
    if (!GetUserPreferredUILanguages(MUI_LANGUAGE_NAME, &count, NULL, &size) || size == 0) return NULL;
    wchar_t *tags = (wchar_t *)calloc(size + 1, sizeof(wchar_t));
    if (tags && !GetUserPreferredUILanguages(MUI_LANGUAGE_NAME, &count, tags, &size)) tags[0] = 0;
    return tags;
}

static const uint8_t *findBytes(const uint8_t *data, size_t length, const char *needle, size_t needleLength) {
    for (size_t at = 0; at + needleLength <= length; at++) {
        if (memcmp(data + at, needle, needleLength) == 0) return data + at;
    }
    return NULL;
}

static void useLanguagePack(const uint8_t *raw, size_t at, const char *code) {
    size_t capacity = TEXT_RAW + TEXT_KEYS;
    wchar_t *wide = (wchar_t *)malloc(capacity * sizeof(wchar_t));
    if (!wide) return;
    size_t used = 0;
    for (int key = 0; key < TEXT_KEYS && at < TEXT_RAW; key++) {
        size_t end = at;
        while (end < TEXT_RAW && raw[end] != '\n') end++;
        int written = MultiByteToWideChar(CP_UTF8, 0, (const char *)raw + at, (int)(end - at), wide + used, (int)(capacity - used - 1));
        if (written > 0) {
            wide[used + written] = 0;
            localized[TEXT_SLOTS[key]] = wide + used;
            used += written + 1;
        }
        at = end + 1;
    }
    MultiByteToWideChar(CP_UTF8, 0, code, -1, langCode, 16);
}

const char *languageCode() {
    static char code[16];
    if (!langCode[0]) return "en";
    WideCharToMultiByte(CP_UTF8, 0, langCode, -1, code, sizeof(code), NULL, NULL);
    return code;
}

bool rightToLeft() {
    static const char *const RTL[] = {"ar", "fa", "he", "ur", "ug", "azb"};
    const char *code = languageCode();
    for (const char *c : RTL) if (!strcmp(code, c)) return true;
    return false;
}

void loadTexts() {
    for (int i = 0; i < TEXT_TOTAL; i++) localized[i] = EN[i];
    text = localized;
    langCode[0] = 0;
    uint8_t *raw = (uint8_t *)malloc(TEXT_RAW);
    wchar_t *tags = preferredLanguageTags();
    if (raw && tags && inflate_raw(TEXT_PACK, sizeof(TEXT_PACK), raw, TEXT_RAW) == TEXT_RAW) {
        for (const wchar_t *tag = tags; *tag; tag += wcslen(tag) + 1) {
            char code[16], head[24];
            languageCodeOf(tag, code, sizeof(code));
            if (!strcmp(code, "en")) break;
            int headLength = snprintf(head, sizeof(head), "\x1e%s\n", code);
            const uint8_t *found = findBytes(raw, TEXT_RAW, head, headLength);
            if (!found) continue;
            useLanguagePack(raw, found - raw + headLength, code);
            break;
        }
    }
    free(tags);
    free(raw);
}
