#ifndef BITSET_H
#define BITSET_H

#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

//  WARN: currently expanding dynamic bitsets minimally instead of smartly.

#define BITSET_BITS_PER_ELEMENT(bs) (sizeof(*(bs)->bits) * CHAR_BIT) // CHAR_BIT is basically 8, size of char in bits

// number of elements (default: bytes) needed to pack X amount of bits
#define BITSET_ELEMENT_COUNT(bit_count, bs) ((bit_count) / BITSET_BITS_PER_ELEMENT(bs) + ((bit_count) % BITSET_BITS_PER_ELEMENT(bs) != 0))

typedef struct {
    uint8_t *bits;
    size_t bit_count;
    bool dynamic;
} Bitset;

Bitset *bitset_create(size_t initial_bit_count, bool dynamic) {
    Bitset *bs = calloc(1, sizeof(Bitset));
    if (!bs) {
        fprintf(stderr, "ERROR: Could not allocate bitset\n");
        return NULL;
    }

    bs->bit_count = initial_bit_count;
    bs-> dynamic = dynamic;
    bs->bits = calloc(BITSET_ELEMENT_COUNT(initial_bit_count, bs), sizeof(*bs->bits));
    if (!bs->bits) {
        fprintf(stderr, "ERROR: Could not allocate bitset data\n");
        free(bs);
        return NULL;
    }

    return bs;
}

bool bitset_resize(Bitset *bs, size_t new_bit_count) {
    if (new_bit_count == bs->bit_count) return true;

    if (new_bit_count < bs->bit_count) {
        fprintf(stderr, "ERROR: new bitset size cannot be smaller (!TODO)\n");
        return false;
    }

    uint8_t *new_bits = calloc(BITSET_ELEMENT_COUNT(new_bit_count, bs), sizeof(*bs->bits));
    memcpy(new_bits, bs->bits, BITSET_ELEMENT_COUNT(bs->bit_count, bs));

    free(bs->bits);
    bs->bits = new_bits;
    bs->bit_count = new_bit_count;

    return true;
}

bool bitset_expand(Bitset *bs, size_t amount) {
    size_t new_bit_count = bs->bit_count + amount;
    return bitset_resize(bs, new_bit_count);
}

bool bitset_check_index(const Bitset *bs, size_t i) {
    if (!bs) {
        fprintf(stderr, "ERROR: bitset is null\n");
        return false;
    }

    if (i >= bs->bit_count) {
        fprintf(stderr, "ERROR: OOB index on bitset_get: bitCount=%zu requested_index=%zu\n", bs->bit_count, i);
        return false;
    }

    return true;
}

bool bitset_get(Bitset *bs, size_t i) {
    if (!bitset_check_index(bs, i)) {
        fprintf(stderr, "ERROR: OOB on bitset_get\n");
        return false;
    }

    return (bs->bits[i / BITSET_BITS_PER_ELEMENT(bs)] >> (i % BITSET_BITS_PER_ELEMENT(bs))) & 0x01;
}

bool bitset_set(Bitset *bs, size_t i, bool value) {
    if (!bitset_check_index(bs, i)) {
        if (!bs->dynamic) {
            fprintf(stderr, "ERROR: Cannot OOB bitset_set on non dynamic bitset\n");
            return false;
        }

        if (!bitset_resize(bs, i + 1)) {
            fprintf(stderr, "ERROR: Cannot resize dynamic bitset on OOB bitset_set\n");
            return false;
        }
        printf("bitset resized automatically to %zu\n", i + 1);
    }

    if (value == true) {
        bs->bits[i / BITSET_BITS_PER_ELEMENT(bs)] |= (1u << (i % BITSET_BITS_PER_ELEMENT(bs)));
    } else {
        bs->bits[i / BITSET_BITS_PER_ELEMENT(bs)] &= ~(1u << (i % BITSET_BITS_PER_ELEMENT(bs)));
    }

    return true;
}

// bool bitset_clear(Bitset *bs, size_t i) {
//     if (!bitset_check_index(bs, i)) return false;
//
//     bs->bits[i / BITSET_BITS_PER_ELEMENT(bs)] &= ~(1u << (i % BITSET_BITS_PER_ELEMENT(bs)));
//     return true;
// }

void bitset_free(Bitset *bs) {
    if (!bs) return;
    free(bs->bits);
    free(bs);
}

#endif // !BITSET_H
