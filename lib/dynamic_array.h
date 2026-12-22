#ifndef DYNAMIC_ARRAY_H
#define DYNAMIC_ARRAY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// WARN: okay i hate this implementation

#define DYNAMIC_ARRAY_DEFAULT_CAPACITY 16

typedef enum {
    DYNAMIC_ARRAY_OK,
    DYNAMIC_ARRAY_ERROR_INVALID,
    DYNAMIC_ARRAY_ERROR_ALLOC,
    DYNAMIC_ARRAY_ERROR_OOB,
} Dynamic_Array_Status;

typedef struct {
    void *elements;
    size_t length;

    size_t capacity;
    size_t element_size;
} Dynamic_Array;

const char *dynamic_array_status_str(Dynamic_Array_Status status) {
    switch (status) {
    case DYNAMIC_ARRAY_OK:
        return "ok";
    case DYNAMIC_ARRAY_ERROR_INVALID:
        return "invalid array or argument";
    case DYNAMIC_ARRAY_ERROR_ALLOC:
        return "cannot allocate memory";
    case DYNAMIC_ARRAY_ERROR_OOB:
        return "index out of bounds";
    }

    return "unknown";
}

bool dynamic_array_is_valid(Dynamic_Array *da) {
    return da != NULL && da->elements != NULL && da->element_size != 0 && da->capacity != 0;
}

Dynamic_Array *dynamic_array_new_with_capacity(size_t element_size, size_t capacity) {
    if (element_size == 0 || capacity == 0) {
        return NULL;
    }

    Dynamic_Array *da = calloc(1, sizeof(Dynamic_Array));
    if (da == NULL) {
        return NULL;
    }

    da->length = 0;
    da->capacity = capacity;
    da->element_size = element_size;

    da->elements = calloc(capacity, element_size);
    if (da->elements == NULL) {
        free(da);
        return NULL;
    }

    return da;
}

Dynamic_Array *dynamic_array_new(size_t element_size) {
    return dynamic_array_new_with_capacity(element_size, DYNAMIC_ARRAY_DEFAULT_CAPACITY);
}

Dynamic_Array_Status dynamic_array_expand(Dynamic_Array *da) {
    if (!dynamic_array_is_valid(da)) {
        return DYNAMIC_ARRAY_ERROR_INVALID;
    }

    if (da->capacity > SIZE_MAX / 2 / da->element_size) {
        return DYNAMIC_ARRAY_ERROR_ALLOC;
    }

    size_t new_capacity = da->capacity * 2;

    void *new_elements = realloc(da->elements, new_capacity * da->element_size);
    if (new_elements == NULL) {
        return DYNAMIC_ARRAY_ERROR_ALLOC;
    }

    da->elements = new_elements;
    da->capacity = new_capacity;

    return DYNAMIC_ARRAY_OK;
}

void dynamic_array_free(Dynamic_Array *da) {
    if (da == NULL) {
        return;
    }

    free(da->elements);
    free(da);
}

Dynamic_Array_Status dynamic_array_push(Dynamic_Array *da, void *element) {
    if (!dynamic_array_is_valid(da) || element == NULL) {
        return DYNAMIC_ARRAY_ERROR_INVALID;
    }

    if (da->length >= da->capacity) {
        Dynamic_Array_Status status = dynamic_array_expand(da);
        if (status != DYNAMIC_ARRAY_OK) {
            return status;
        }
    }

    void *destination = (char *)da->elements + da->length * da->element_size;
    memcpy(destination, element, da->element_size);

    da->length++;
    return DYNAMIC_ARRAY_OK;
}

void *dynamic_array_get(Dynamic_Array *da, size_t index) {
    if (!dynamic_array_is_valid(da) || index >= da->length) {
        return NULL;
    }

    return (char *)da->elements + index * da->element_size;
}

Dynamic_Array_Status dynamic_array_set(Dynamic_Array *da, size_t index, void *element) {
    if (!dynamic_array_is_valid(da) || element == NULL) {
        return DYNAMIC_ARRAY_ERROR_INVALID;
    }

    if (index >= da->length) {
        return DYNAMIC_ARRAY_ERROR_OOB;
    }

    void *destination = (char *)da->elements + index * da->element_size;
    memcpy(destination, element, da->element_size);

    return DYNAMIC_ARRAY_OK;
}

// start inclusive, end exclusive
Dynamic_Array *dynamic_array_slice(Dynamic_Array *da, size_t start_index, size_t end_index) {
    if (!dynamic_array_is_valid(da) || end_index <= start_index || end_index > da->length) {
        return NULL;
    }

    size_t slice_length = end_index - start_index;

    Dynamic_Array *slice = dynamic_array_new_with_capacity(da->element_size, slice_length);
    if (slice == NULL) {
        return NULL;
    }

    memcpy(slice->elements, (char *)da->elements + start_index * da->element_size, slice_length * da->element_size);
    slice->length = slice_length;

    return slice;
}

#endif /* ifndef DYNAMIC_ARRAY_H */
