#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>
#include "../Explain.h"
#include "../ExplainTexts.h"

static char *unpack(void) {
    char *raw = malloc(EXPLAIN_RAW + 1);
    z_stream z;
    memset(&z, 0, sizeof(z));
    inflateInit2(&z, -15);
    z.next_in = (unsigned char *)EXPLAIN_PACK;
    z.avail_in = sizeof(EXPLAIN_PACK);
    z.next_out = (unsigned char *)raw;
    z.avail_out = EXPLAIN_RAW;
    inflate(&z, Z_FINISH);
    inflateEnd(&z);
    raw[EXPLAIN_RAW] = 0;
    return raw;
}

static void parse(const char *text, int *out) {
    for (int i = 0; i < 81; i++) out[i] = text[i] - '0';
}

int main(int argc, char **argv) {
    if (argc < 2) return 2;
    char *raw = unpack();
    const char *off = argc > 2 ? argv[2] : "";
    char langs[2048];
    snprintf(langs, sizeof(langs), "%s", argc > 3 ? argv[3] : "en,tr");
    for (char *lang = strtok(langs, ","); lang; lang = strtok(NULL, ",")) {
        Explainer e;
        memset(&e, 0, sizeof(e));
        explain_language(&e, raw, EXPLAIN_RAW, lang);
        e.engine = malloc(sizeof(Sudoku));
        sudoku_init(e.engine, 0);
        for (const char *p = off; *p; ) {
            int id = atoi(p);
            e.engine->techOff[id] = 1;
            while (*p && *p != ',') p++;
            if (*p) p++;
        }
        FILE *f = fopen(argv[1], "r");
        char line[512];
        int index = 0;
        while (fgets(line, sizeof(line), f)) {
            if (strlen(line) < 163) continue;
            int values[81], givens[81];
            parse(line, values);
            parse(line + 82, givens);
            int n = explain_hint(&e, values, givens);
            printf("P %s %d %d\n", lang, index++, n);
            for (int i = 0; i < n; i++) {
                const ExplainSection *s = &e.sections[i];
                printf("S %d %d %d %d\n", s->tech, s->unit, s->cell, s->digit);
                for (int k = 0; k < s->count; k++) printf("L %s\n", e.lines[s->first + k]);
                printf("K ");
                int first = 1;
                for (int c = 0; c < 81; c++) if (s->key[c]) { printf(first ? "%d" : ",%d", c); first = 0; }
                printf("\nU ");
                first = 1;
                for (int c = 0; c < 81; c++) if (s->area[c]) { printf(first ? "%d" : ",%d", c); first = 0; }
                printf("\nE ");
                first = 1;
                for (int c = 0; c < 81; c++) if (s->elim[c]) { printf(first ? "%d:%d" : ",%d:%d", c, s->elim[c]); first = 0; }
                printf("\nC ");
                for (int c = 0; c < 81; c++) printf(c ? ",%d" : "%d", s->cands[c]);
                printf("\n");
            }
        }
        fclose(f);
        explain_free(&e);
    }
    free(raw);
    return 0;
}
