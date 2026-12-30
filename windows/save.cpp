#include "app.h"

enum { DAILY_HALVES = 40 };
static const char DAILY_PREFIX[] = "d2";

static void cageText(const VariantShape *shape, char *out, size_t cap) {
    size_t n = 0;
    for (int c = 0; c < shape->size && n < cap; c++) n += (size_t)snprintf(out + n, cap - n, c ? ",%d" : "%d", shape->cageOf[c]);
    if (n < cap) n += (size_t)snprintf(out + n, cap - n, ";");
    for (int k = 0; k < shape->cageCount && n < cap; k++) n += (size_t)snprintf(out + n, cap - n, k ? ",%d" : "%d", shape->cageSum[k]);
}

static int readNumbers(const char *s, int *out, int max) {
    int count = 0;
    while (true) {
        const char *start = s;
        if (*s == '-') s++;
        if (*s < '0' || *s > '9') return -1;
        while (*s >= '0' && *s <= '9') s++;
        if (count == max) return -1;
        out[count++] = atoi(start);
        if (*s == 0) return count;
        if (*s != ',') return -1;
        s++;
    }
}

static int readCages(VariantShape *shape, const char *text) {
    const char *semi = strchr(text, ';');
    if (!semi || strchr(semi + 1, ';')) return 0;
    char cellsText[1024];
    size_t len = (size_t)(semi - text);
    if (len >= sizeof cellsText) return 0;
    memcpy(cellsText, text, len);
    cellsText[len] = 0;
    int cageOf[VARIANT_MAX_CELLS + 1], cageSum[VARIANT_MAX_CAGES + 1], members[VARIANT_MAX_CAGES] = {0};
    int cells = readNumbers(cellsText, cageOf, VARIANT_MAX_CELLS + 1);
    int count = readNumbers(semi + 1, cageSum, VARIANT_MAX_CAGES + 1);
    if (cells != shape->size || count < 1 || count > VARIANT_MAX_CAGES) return 0;
    for (int k = 0; k < count; k++) if (cageSum[k] < 1 || cageSum[k] > 45) return 0;
    for (int c = 0; c < shape->size; c++) {
        if (cageOf[c] < -1 || cageOf[c] >= count) return 0;
        if (cageOf[c] >= 0 && ++members[cageOf[c]] > 9) return 0;
    }
    for (int k = 0; k < count; k++) if (members[k] == 0) return 0;
    variant_set_cages(shape, cageOf, cageSum, count);
    return 1;
}

static bool restoreVariant() {
    useVariant(NULL);
    const char *kindText = prefStr("vk");
    if (!kindText[0]) return true;
    int kind = atoi(kindText);
    char check[16];
    snprintf(check, sizeof check, "%d", kind);
    if (strcmp(check, kindText) != 0 || kind < 0 || kind >= VARIANT_KINDS) return false;
    Variant *v = (Variant *)malloc(sizeof(Variant));
    variant_init(v, kind, random32());
    if (kind == VARIANT_KIND_KILLER && !readCages(&v->shape, prefStr("vc"))) {
        free(v);
        return false;
    }
    useVariant(v);
    return true;
}

void saveGame() {
    char *encoded = game_encode(&game, nowMs());
    prefSet("g", encoded);
    free(encoded);
    prefSet("dd", dailyDate);
    char kind[16] = "";
    if (variant) snprintf(kind, sizeof kind, "%d", variant->shape.kind);
    prefSet("vk", kind);
    static char cages[2048];
    cages[0] = 0;
    if (variant && variant->shape.kind == VARIANT_KIND_KILLER) cageText(&variant->shape, cages, sizeof cages);
    prefSet("vc", cages);
    prefSet("da", dailyArchive ? "1" : "0");
}

HalfKey halfKey(int kind, const char *day, int level) {
    HalfKey key;
    if (kind >= 0) snprintf(key.s, sizeof key.s, "v%d%d", kind, level);
    else if (day[0]) snprintf(key.s, sizeof key.s, "d%.10s.%d", day, level);
    else snprintf(key.s, sizeof key.s, "g%d", level);
    return key;
}

static HalfKey playingKey() {
    if (game.active && !game_over(&game)) return halfKey(variant ? variant->shape.kind : -1, dailyDate, game.level);
    HalfKey none;
    none.s[0] = 0;
    return none;
}

HalfKey menuKey(int level) {
    return halfKey(menuKind, dailyMenu ? dailyDay : "", level);
}

bool playingHalf(int level) {
    return strcmp(menuKey(level).s, playingKey().s) == 0;
}

bool hasHalf(int level) {
    return prefStr(menuKey(level).s)[0] != 0 || playingHalf(level);
}

void stashHalf() {
    HalfKey key = playingKey();
    if (!key.s[0]) return;
    static char cages[2048];
    cages[0] = 0;
    if (variant && variant->shape.kind == VARIANT_KIND_KILLER) {
        cageText(&variant->shape, cages, sizeof cages - 1);
        strcat(cages, "#");
    }
    char *encoded = game_encode(&game, nowMs());
    size_t size = strlen(cages) + strlen(encoded) + 1;
    char *half = (char *)malloc(size);
    snprintf(half, size, "%s%s", cages, encoded);
    prefSet(key.s, half);
    free(half);
    free(encoded);
    if (strncmp(key.s, DAILY_PREFIX, strlen(DAILY_PREFIX)) == 0) prefDropOldest(DAILY_PREFIX, key.s, DAILY_HALVES);
}

bool loadHalf(int kind, const char *half, int level) {
    Variant *shaped = NULL;
    bool caged = true;
    const char *end = strchr(half, '#');
    if (kind >= 0) {
        shaped = (Variant *)malloc(sizeof(Variant));
        variant_init(shaped, kind, random32());
        if (kind == VARIANT_KIND_KILLER) {
            char cages[2048];
            size_t length = end ? (size_t)(end - half) : 0;
            caged = length > 0 && length < sizeof cages;
            if (caged) {
                memcpy(cages, half, length);
                cages[length] = 0;
                caged = readCages(&shaped->shape, cages);
            }
        }
    }
    const char *moves = end ? end + 1 : half;
    const VariantShape *shape = shaped ? &shaped->shape : NULL;
    if (!caged || !game_half(moves, level, shape)) {
        free(shaped);
        return false;
    }
    stashHalf();
    useVariant(shaped);
    return game_load_half(&game, moves, level, shape);
}

static void loadHalves() {
    for (int level = 0; level < SUDOKU_LEVELS; level++) {
        HalfKey key = halfKey(-1, "", level);
        if (!game_half(prefStr(key.s), level, NULL) || strcmp(key.s, playingKey().s) == 0) prefSet(key.s, "");
    }
}

void restoreState() {
    sudoku_init(&engine, ((uint64_t)random32() << 32) ^ random32());
    game_init(&game);
    if (restoreVariant()) game_decode(&game, prefStr("g"));
    if (!game.active) useVariant(NULL);
    if (game.active) {
        const char *dd = prefStr("dd");
        if (strlen(dd) == 10) memcpy(dailyDate, dd, 11);
    }
    dailyMenu = dailyDate[0] != 0 && !game.solved;
    showTimer = strcmp(prefStr("t"), "0") != 0;
    supporter = strcmp(prefStr("sp"), "1") == 0;
    menuKind = variant && variantOpen(variant->shape.kind) ? variant->shape.kind : -1;
    tipped = strcmp(prefStr("tp"), "1") == 0;
    theme = prefInt("th");
    if (theme < 0) theme = 0;
    if (theme > THEMES - 1) theme = THEMES - 1;
    dailyArchive = game.active && strcmp(prefStr("da"), "1") == 0;
    loadHalves();
    selectDay(supporter && dailyMenu ? dailyDate : todayKey().s);
    recorded = game.solved;
    if (game.active && !variant) game.rating = sudoku_rate(&engine, game.given);
    menuOpen = !game.active && pendingLevel < 0;
    awake_input(nowMs());
}
