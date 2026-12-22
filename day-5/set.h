#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

// Open-addressing hash set (linear probing, power-of-two capacity).
//
// DEFINE_SET(T, Name, HASH, EQUALS)
//   HASH(v)      -> uint64_t / size_t hash of a value
//   EQUALS(a, b) -> true if a and b are the same element
//
// Generates: Name, Name_init, Name_contains, Name_insert, Name_free.
// Name_insert returns SET_INSERTED, SET_EXISTS or SET_NOMEM.

#define SET_INITIAL_CAPACITY 16

typedef enum {
    SET_NOMEM = -1,
    SET_EXISTS = 0,
    SET_INSERTED = 1,
} SetInsertResult;

// splitmix64 finalizer: good default for integer keys
static inline uint64_t set_hash_u64(uint64_t x) {
    x ^= x >> 30;
    x *= 0xbf58476d1ce4e5b9ULL;
    x ^= x >> 27;
    x *= 0x94d049bb133111ebULL;
    x ^= x >> 31;
    return x;
}

#define DEFINE_SET(T, Name, HASH, EQUALS)                                   \
                                                                            \
    typedef struct {                                                        \
        T *items;                                                           \
        bool *occupied;                                                     \
        size_t count;                                                       \
        size_t capacity; /* always a power of two */                        \
    } Name;                                                                 \
                                                                            \
    static inline bool Name##_alloc(Name *set, size_t capacity) {           \
        T *items = calloc(capacity, sizeof(T));                             \
        bool *occupied = calloc(capacity, sizeof(bool));                    \
        if (!items || !occupied) {                                          \
            free(items);                                                    \
            free(occupied);                                                 \
            return false;                                                   \
        }                                                                   \
        set->items = items;                                                 \
        set->occupied = occupied;                                           \
        set->capacity = capacity;                                           \
        set->count = 0;                                                     \
        return true;                                                        \
    }                                                                       \
                                                                            \
    static inline bool Name##_init(Name *set) {                             \
        return Name##_alloc(set, SET_INITIAL_CAPACITY);                     \
    }                                                                       \
                                                                            \
    /* returns true if value is present; *slot is its index, or (if absent) \
       the empty slot where it would be inserted. */                        \
    static inline bool Name##_find(const Name *set, T value, size_t *slot) { \
        size_t mask = set->capacity - 1;                                    \
        size_t index = (size_t)(HASH(value)) & mask;                        \
                                                                            \
        while (set->occupied[index]) {                                      \
            if (EQUALS(set->items[index], value)) {                         \
                *slot = index;                                              \
                return true;                                                \
            }                                                               \
            index = (index + 1) & mask;                                     \
        }                                                                   \
                                                                            \
        *slot = index;                                                      \
        return false;                                                       \
    }                                                                       \
                                                                            \
    static inline bool Name##_contains(const Name *set, T value) {          \
        size_t slot;                                                        \
        return Name##_find(set, value, &slot);                              \
    }                                                                       \
                                                                            \
    static inline bool Name##_grow(Name *set) {                             \
        Name old = *set;                                                    \
        if (!Name##_alloc(set, old.capacity * 2)) {                         \
            *set = old; /* leave the set untouched on failure */            \
            return false;                                                   \
        }                                                                   \
                                                                            \
        for (size_t i = 0; i < old.capacity; i++) {                         \
            if (!old.occupied[i])                                           \
                continue;                                                   \
            size_t slot;                                                    \
            Name##_find(set, old.items[i], &slot);                          \
            set->items[slot] = old.items[i];                                \
            set->occupied[slot] = true;                                     \
            set->count++;                                                   \
        }                                                                   \
                                                                            \
        free(old.items);                                                    \
        free(old.occupied);                                                 \
        return true;                                                        \
    }                                                                       \
                                                                            \
    static inline SetInsertResult Name##_insert(Name *set, T value) {       \
        if ((set->count + 1) * 10 > set->capacity * 7 && !Name##_grow(set)) \
            return SET_NOMEM;                                               \
                                                                            \
        size_t slot;                                                        \
        if (Name##_find(set, value, &slot))                                 \
            return SET_EXISTS;                                              \
                                                                            \
        set->items[slot] = value;                                           \
        set->occupied[slot] = true;                                         \
        set->count++;                                                       \
        return SET_INSERTED;                                                \
    }                                                                       \
                                                                            \
    static inline void Name##_free(Name *set) {                             \
        free(set->items);                                                   \
        free(set->occupied);                                                \
        *set = (Name){0};                                                   \
    }
