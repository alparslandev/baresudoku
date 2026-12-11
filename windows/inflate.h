#ifndef BARESUDOKU_INFLATE_H
#define BARESUDOKU_INFLATE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

size_t inflate_raw(const uint8_t *in, size_t inLen, uint8_t *out, size_t outLen);

#ifdef __cplusplus
}
#endif

#endif
