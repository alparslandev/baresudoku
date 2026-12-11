#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "inflate.h"

typedef struct {
    const uint8_t *in;
    size_t inLen, inPos;
    uint32_t bitBuffer;
    int bitCount, failed;
    uint8_t *out;
    size_t outLen, outPos;
} InflateState;

typedef struct {
    uint16_t counts[16];
    uint16_t symbols[288];
} Huffman;

static const uint16_t LENGTH_BASE[29] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
static const uint8_t LENGTH_EXTRA[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
static const uint16_t DIST_BASE[30] = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073,
    4097, 6145, 8193, 12289, 16385, 24577};
static const uint8_t DIST_EXTRA[30] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};
static const uint8_t CODE_LENGTH_ORDER[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};

static int takeBits(InflateState *s, int need) {
    uint32_t value = s->bitBuffer;
    while (s->bitCount < need) {
        if (s->inPos >= s->inLen) {
            s->failed = 1;
            return 0;
        }
        value |= (uint32_t)s->in[s->inPos++] << s->bitCount;
        s->bitCount += 8;
    }
    s->bitBuffer = value >> need;
    s->bitCount -= need;
    return (int)(value & ((1u << need) - 1));
}

static int buildHuffman(Huffman *h, const uint8_t *lengths, int count) {
    uint16_t offsets[16];
    memset(h->counts, 0, sizeof(h->counts));
    for (int i = 0; i < count; i++) h->counts[lengths[i]]++;
    if (h->counts[0] == count) return 0;
    int left = 1;
    for (int len = 1; len < 16; len++) {
        left = (left << 1) - h->counts[len];
        if (left < 0) return -1;
    }
    offsets[1] = 0;
    for (int len = 1; len < 15; len++) offsets[len + 1] = offsets[len] + h->counts[len];
    for (int symbol = 0; symbol < count; symbol++) {
        if (lengths[symbol]) h->symbols[offsets[lengths[symbol]]++] = (uint16_t)symbol;
    }
    return 0;
}

static int decodeSymbol(InflateState *s, const Huffman *h) {
    int code = 0, first = 0, index = 0;
    for (int len = 1; len < 16; len++) {
        code |= takeBits(s, 1);
        if (s->failed) return -1;
        int count = h->counts[len];
        if (code - count < first) return h->symbols[index + (code - first)];
        index += count;
        first = (first + count) << 1;
        code <<= 1;
    }
    return -1;
}

static int storedBlock(InflateState *s) {
    s->bitBuffer = 0;
    s->bitCount = 0;
    if (s->inLen - s->inPos < 4) return -1;
    const uint8_t *p = s->in + s->inPos;
    size_t length = p[0] | (p[1] << 8);
    size_t inverted = p[2] | (p[3] << 8);
    if (length != (~inverted & 0xFFFF)) return -1;
    s->inPos += 4;
    if (s->inLen - s->inPos < length || s->outLen - s->outPos < length) return -1;
    memcpy(s->out + s->outPos, s->in + s->inPos, length);
    s->inPos += length;
    s->outPos += length;
    return 0;
}

static int codedBlock(InflateState *s, const Huffman *literals, const Huffman *distances) {
    for (;;) {
        int symbol = decodeSymbol(s, literals);
        if (symbol < 0) return -1;
        if (symbol < 256) {
            if (s->outPos >= s->outLen) return -1;
            s->out[s->outPos++] = (uint8_t)symbol;
            continue;
        }
        if (symbol == 256) return 0;
        symbol -= 257;
        if (symbol >= 29) return -1;
        size_t length = LENGTH_BASE[symbol] + takeBits(s, LENGTH_EXTRA[symbol]);
        int code = decodeSymbol(s, distances);
        if (code < 0 || code >= 30) return -1;
        size_t distance = DIST_BASE[code] + takeBits(s, DIST_EXTRA[code]);
        if (s->failed || distance > s->outPos || length > s->outLen - s->outPos) return -1;
        for (; length; length--, s->outPos++) s->out[s->outPos] = s->out[s->outPos - distance];
    }
}

static int fixedBlock(InflateState *s) {
    uint8_t lengths[288];
    Huffman literals, distances;
    int symbol = 0;
    for (; symbol < 144; symbol++) lengths[symbol] = 8;
    for (; symbol < 256; symbol++) lengths[symbol] = 9;
    for (; symbol < 280; symbol++) lengths[symbol] = 7;
    for (; symbol < 288; symbol++) lengths[symbol] = 8;
    buildHuffman(&literals, lengths, 288);
    for (symbol = 0; symbol < 30; symbol++) lengths[symbol] = 5;
    buildHuffman(&distances, lengths, 30);
    return codedBlock(s, &literals, &distances);
}

static int dynamicBlock(InflateState *s) {
    uint8_t lengths[320] = {0};
    Huffman lengthCodes, literals, distances;
    int literalCount = takeBits(s, 5) + 257;
    int distanceCount = takeBits(s, 5) + 1;
    int codeCount = takeBits(s, 4) + 4;
    if (s->failed || literalCount > 286 || distanceCount > 30) return -1;
    for (int i = 0; i < codeCount; i++) lengths[CODE_LENGTH_ORDER[i]] = (uint8_t)takeBits(s, 3);
    if (s->failed || buildHuffman(&lengthCodes, lengths, 19) < 0) return -1;
    int total = literalCount + distanceCount;
    for (int index = 0; index < total;) {
        int symbol = decodeSymbol(s, &lengthCodes);
        if (symbol < 0) return -1;
        if (symbol < 16) {
            lengths[index++] = (uint8_t)symbol;
            continue;
        }
        uint8_t repeated = 0;
        int repeat;
        if (symbol == 16) {
            if (index == 0) return -1;
            repeated = lengths[index - 1];
            repeat = 3 + takeBits(s, 2);
        } else if (symbol == 17) {
            repeat = 3 + takeBits(s, 3);
        } else {
            repeat = 11 + takeBits(s, 7);
        }
        if (s->failed || index + repeat > total) return -1;
        while (repeat--) lengths[index++] = repeated;
    }
    if (lengths[256] == 0) return -1;
    if (buildHuffman(&literals, lengths, literalCount) < 0) return -1;
    if (buildHuffman(&distances, lengths + literalCount, distanceCount) < 0) return -1;
    return codedBlock(s, &literals, &distances);
}

size_t inflate_raw(const uint8_t *in, size_t inLen, uint8_t *out, size_t outLen) {
    InflateState s;
    memset(&s, 0, sizeof(s));
    s.in = in;
    s.inLen = inLen;
    s.out = out;
    s.outLen = outLen;
    int last;
    do {
        last = takeBits(&s, 1);
        int type = takeBits(&s, 2);
        if (s.failed) return 0;
        int result = type == 0 ? storedBlock(&s) : type == 1 ? fixedBlock(&s) : type == 2 ? dynamicBlock(&s) : -1;
        if (result != 0 || s.failed) return 0;
    } while (!last);
    return s.outPos;
}
