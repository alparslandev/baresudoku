#ifndef EXPLAIN_H
#define EXPLAIN_H

#include <stddef.h>
#include "Sudoku.h"

typedef struct ExplainSection {
    int tech;
    int unit;
    int cell;
    int digit;
    int first;
    int count;
    unsigned char key[81];
    unsigned char area[81];
    int cands[81];
    int elim[81];
} ExplainSection;

typedef struct Explainer {
    char *block;
    const char *x[256];
    int capCount;
    unsigned capFrom[64];
    const char *capTo[64];
    Sudoku *engine;
    Sudoku *scratch;
    char **lines;
    int lineCount;
    int lineRoom;
    ExplainSection *sections;
    int sectionCount;
    int sectionRoom;
    unsigned char *key;
    unsigned char *area;
    const int *cands;
    int removedAt[729];
} Explainer;

int explain_language(Explainer *e, const char *raw, size_t length, const char *code);
int explain_hint(Explainer *e, const int *values, const int *givens);
void explain_free(Explainer *e);

#endif
