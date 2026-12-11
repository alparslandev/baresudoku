#include <string.h>
#include "compat.h"

char *strsep(char **cursor, const char *delimiters) {
    char *start = *cursor;
    if (!start) return NULL;
    char *end = start + strcspn(start, delimiters);
    if (*end) {
        *end = 0;
        *cursor = end + 1;
    } else {
        *cursor = NULL;
    }
    return start;
}
