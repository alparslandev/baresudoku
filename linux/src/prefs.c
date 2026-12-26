#include "app.h"

enum { PREF_MAX = 64 };

static char *prefKey[PREF_MAX], *prefValue[PREF_MAX];
static int prefCount;
static bool prefDirty;
static char *prefPath;

static const char *prefGet(const char *key) {
    for (int i = 0; i < prefCount; i++) if (strcmp(prefKey[i], key) == 0) return prefValue[i];
    return NULL;
}

const char *prefStr(const char *key) {
    const char *v = prefGet(key);
    return v ? v : "";
}

int prefInt(const char *key) {
    return atoi(prefStr(key));
}

void prefSet(const char *key, const char *value) {
    for (int i = 0; i < prefCount; i++) {
        if (strcmp(prefKey[i], key) != 0) continue;
        if (strcmp(prefValue[i], value) == 0) return;
        g_free(prefValue[i]);
        prefValue[i] = g_strdup(value);
        prefDirty = true;
        return;
    }
    if (prefCount == PREF_MAX) return;
    prefKey[prefCount] = g_strdup(key);
    prefValue[prefCount++] = g_strdup(value);
    prefDirty = true;
}

void prefSetInt(const char *key, int value) {
    char buf[16];
    snprintf(buf, sizeof buf, "%d", value);
    prefSet(key, buf);
}

void prefsOpen(void) {
    const char *custom = getenv("BARESUDOKU_PREFS");
    if (custom) {
        prefPath = g_strdup(custom);
    } else {
        const char *snapCommon = getenv("SNAP_USER_COMMON");
        char *dir = g_build_filename(snapCommon && snapCommon[0] ? snapCommon : g_get_user_data_dir(), "baresudoku", NULL);
        g_mkdir_with_parents(dir, 0700);
        prefPath = g_build_filename(dir, "prefs.txt", NULL);
        g_free(dir);
    }
    char *data = NULL;
    if (!g_file_get_contents(prefPath, &data, NULL, NULL)) return;
    for (char *line = data; line && *line;) {
        char *next = strchr(line, '\n');
        if (next) *next++ = 0;
        char *eq = strchr(line, '=');
        if (eq) {
            *eq = 0;
            prefSet(line, eq + 1);
        }
        line = next;
    }
    g_free(data);
    prefDirty = false;
}

void prefsFlush(void) {
    if (!prefDirty || !prefPath) return;
    GString *out = g_string_new(NULL);
    for (int i = 0; i < prefCount; i++) g_string_append_printf(out, "%s=%s\n", prefKey[i], prefValue[i]);
    if (g_file_set_contents(prefPath, out->str, (gssize)out->len, NULL)) prefDirty = false;
    g_string_free(out, TRUE);
}
