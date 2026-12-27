#include "app.h"

_Static_assert(sizeof(TEXT_SLOTS) == TEXT_KEYS, "TEXT_SLOTS");

static const char *localized[TEXT_TOTAL];
const char *const *text = EN;
static char langCode[16];
static char *packed;

const char *langPath(void) {
    static char path[20];
    if (!langCode[0]) return "";
    snprintf(path, sizeof path, "%s/", langCode);
    return path;
}

static void languageCodeOf(const char *tag, char *code, size_t size) {
    char language[12] = "", script[12] = "", region[12] = "", piece[12];
    size_t length = 0;
    int part = 0;
    for (const char *p = tag;; p++) {
        bool end = *p == 0 || *p == '.' || *p == '@';
        if (*p == '-' || *p == '_' || end) {
            piece[length] = 0;
            if (part == 0) memcpy(language, piece, length + 1);
            else if (length == 4 && !script[0]) memcpy(script, piece, length + 1);
            else if ((length == 2 || length == 3) && !region[0]) memcpy(region, piece, length + 1);
            part++;
            length = 0;
            if (end) break;
            continue;
        }
        char c = *p >= 'A' && *p <= 'Z' ? *p + 32 : *p;
        if (length < sizeof(piece) - 1) piece[length++] = c;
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
    } else if (!strcmp(language, "c") || !strcmp(language, "posix")) {
        result = "en";
    }
    snprintf(code, size, "%s", result);
}

static char **preferredLanguageTags(void) {
    const char *forced = getenv("BARESUDOKU_LANG");
    if (forced && forced[0]) return g_strsplit(forced, ":", -1);
    return g_strdupv((char **)g_get_language_names());
}

static bool unpack(char *raw) {
    GConverter *z = G_CONVERTER(g_zlib_decompressor_new(G_ZLIB_COMPRESSOR_FORMAT_RAW));
    gsize read = 0, written = 0;
    GConverterResult result = g_converter_convert(z, TEXT_PACK, sizeof(TEXT_PACK), raw, TEXT_RAW, G_CONVERTER_INPUT_AT_END, &read, &written, NULL);
    g_object_unref(z);
    return result == G_CONVERTER_FINISHED && written == TEXT_RAW;
}

static void useLanguagePack(char *raw, size_t at, const char *code) {
    for (int key = 0; key < TEXT_KEYS && at < TEXT_RAW; key++) {
        size_t end = at;
        while (end < TEXT_RAW && raw[end] != '\n') end++;
        raw[end] = 0;
        if (end > at) localized[TEXT_SLOTS[key]] = raw + at;
        at = end + 1;
    }
    snprintf(langCode, sizeof langCode, "%s", code);
}

const char *languageCode(void) {
    return langCode[0] ? langCode : "en";
}

bool rightToLeft(void) {
    static const char *const RTL[] = {"ar", "fa", "he", "ur", "ug", "azb"};
    for (size_t i = 0; i < sizeof RTL / sizeof RTL[0]; i++) if (!strcmp(languageCode(), RTL[i])) return true;
    return false;
}

void loadTexts(void) {
    for (int i = 0; i < TEXT_TOTAL; i++) localized[i] = EN[i];
    text = localized;
    langCode[0] = 0;
    char *raw = g_malloc(TEXT_RAW + 1);
    char **tags = preferredLanguageTags();
    bool used = false;
    if (unpack(raw)) {
        for (char **tag = tags; *tag; tag++) {
            char code[16], head[24];
            languageCodeOf(*tag, code, sizeof code);
            if (!strcmp(code, "en")) break;
            int headLength = snprintf(head, sizeof head, "\x1e%s\n", code);
            const char *found = g_strstr_len(raw, TEXT_RAW, head);
            if (!found) continue;
            useLanguagePack(raw, (size_t)(found - raw) + (size_t)headLength, code);
            used = true;
            break;
        }
    }
    g_strfreev(tags);
    if (used) packed = raw;
    else g_free(raw);
}
