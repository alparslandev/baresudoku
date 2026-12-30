#include "app.h"

static char **prefKey, **prefValue;
static int prefCount, prefRoom;
static bool prefDirty;
static wchar_t prefPath[MAX_PATH + 32], prefTemp[MAX_PATH + 32];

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

static void prefDrop(int i) {
    free(prefKey[i]);
    free(prefValue[i]);
    prefCount--;
    prefKey[i] = prefKey[prefCount];
    prefValue[i] = prefValue[prefCount];
    prefDirty = true;
}

void prefDropOldest(const char *prefix, const char *kept, int most) {
    int count = 0, oldest = -1;
    for (int i = 0; i < prefCount; i++) {
        if (strncmp(prefKey[i], prefix, strlen(prefix)) != 0) continue;
        count++;
        if (strcmp(prefKey[i], kept) != 0 && (oldest < 0 || strcmp(prefKey[i], prefKey[oldest]) < 0)) oldest = i;
    }
    if (count > most && oldest >= 0) prefDrop(oldest);
}

void prefSet(const char *key, const char *value) {
    for (int i = 0; i < prefCount; i++) {
        if (strcmp(prefKey[i], key) != 0) continue;
        if (strcmp(prefValue[i], value) == 0) return;
        if (!value[0]) {
            prefDrop(i);
            return;
        }
        free(prefValue[i]);
        prefValue[i] = _strdup(value);
        prefDirty = true;
        return;
    }
    if (!value[0]) return;
    if (prefCount == prefRoom) {
        prefRoom += 32;
        prefKey = (char **)realloc(prefKey, sizeof(char *) * (size_t)prefRoom);
        prefValue = (char **)realloc(prefValue, sizeof(char *) * (size_t)prefRoom);
    }
    prefKey[prefCount] = _strdup(key);
    prefValue[prefCount++] = _strdup(value);
    prefDirty = true;
}

void prefSetInt(const char *key, int value) {
    char buf[16];
    snprintf(buf, sizeof buf, "%d", value);
    prefSet(key, buf);
}

void prefsOpen() {
    const char *custom = getenv("BARESUDOKU_PREFS");
    if (custom) {
        MultiByteToWideChar(CP_UTF8, 0, custom, -1, prefPath, MAX_PATH);
    } else {
        PWSTR base = NULL;
        if (SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, NULL, &base) != S_OK) return;
        _snwprintf(prefPath, MAX_PATH, L"%ls\\BareSudoku", base);
        CoTaskMemFree(base);
        CreateDirectoryW(prefPath, NULL);
        wcscat(prefPath, L"\\prefs.txt");
    }
    _snwprintf(prefTemp, MAX_PATH + 31, L"%ls.tmp", prefPath);
    FILE *f = _wfopen(prefPath, L"rb");
    if (!f) return;
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *data = (char *)malloc((size_t)size + 1);
    size_t got = fread(data, 1, (size_t)size, f);
    fclose(f);
    data[got] = 0;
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
    free(data);
    prefDirty = false;
}

void prefsFlush() {
    if (!prefDirty || !prefPath[0]) return;
    FILE *f = _wfopen(prefTemp, L"wb");
    if (!f) return;
    for (int i = 0; i < prefCount; i++) fprintf(f, "%s=%s\n", prefKey[i], prefValue[i]);
    bool ok = fflush(f) == 0;
    fclose(f);
    if (ok && MoveFileExW(prefTemp, prefPath, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) prefDirty = false;
}
