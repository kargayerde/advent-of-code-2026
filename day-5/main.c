#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../lib/set.h"

#define UI64_HASH(v) set_hash_u64((uint64_t)(v))
#define UI64_EQUALS(a, b) ((a) == (b))

DEFINE_SET(uint64_t, Set_UI64, UI64_HASH, UI64_EQUALS)
// Generates: Set_UI64, Set_UI64_init, Set_UI64_contains, Set_UI64_insert, Set_UI64_free.

#define MAX_LINE_LENGTH 2048
// keeps every intermediate result (e.g. a full display times a 6-digit operand) within uint64_t
#define MAX_SUPPORTED_DIGITS 12

enum OPERATIONS {
    OP_BACKSPACE,
    OP_MAP,
    OP_OCTAL,
    OP_INSERT_DIGIT,
    OP_DIVISION,
    OP_MULTIPLICATION,
    OPERATIONS_COUNT
};

char *OP_NAMES[] = {"Backspace", "Map", "Octal", "Insert Digit", "Division", "Multiplication"};

typedef struct {
    size_t opcode;
    int32_t operand1;
    int32_t operand2;
} Operation;

bool read_buttons_from_file(char *file_path, char **button_strings, size_t *button_string_lengths, size_t *button_count) {
    FILE *file = fopen(file_path, "r");
    if (!file) {
        fprintf(stderr, "ERROR: file cannot be opened.\n");
        return false;
    }

    char line[MAX_LINE_LENGTH];
    size_t button_strings_index = 0;
    while (fgets(line, sizeof(line), file) != NULL) {
        printf("%s", line);

        char *curr = NULL;
        size_t curr_len = 0;
        for (size_t i = 0;
             line[i] != '\0' && line[i] != '\n' && line[i] != '\r';
             i++) {

            if (line[i] == '[') {
                curr = calloc(8, sizeof(char));
                if (!curr) {
                    fclose(file);
                    return false;
                }
                continue;
            } else if (line[i] == ' ') {
                continue;
            } else if (line[i] == ']') {
                if (!curr) {
                    fclose(file);
                    return false;
                }

                button_string_lengths[button_strings_index] = curr_len;
                button_strings[button_strings_index++] = curr;
                curr_len = 0;
                curr = NULL;
            } else {
                if (!curr) {
                    fclose(file);
                    return false;
                }
                if (curr_len >= 7) { // button buffer is 8 bytes, including '\0'
                    fprintf(stderr, "ERROR: button label too long.\n");
                    free(curr);
                    fclose(file);
                    return false;
                }
                curr[curr_len++] = line[i];
            }
        }
        *button_count = button_strings_index;
    }

    bool success = true;
    if (feof(file)) {
        printf("Success: read all of the file.\n");
    } else if (ferror(file)) {
        success = false;
        printf("ERROR: An error occurred while reading the file.\n");
    }

    fclose(file);
    return success;
}

bool decipher_operations(char **button_strings, size_t *button_string_lengths, size_t button_count, Operation *operations) {
    for (size_t i = 0; i < button_count; i++) {
        size_t len = button_string_lengths[i];
        char *curr_string = button_strings[i];
        char init_char = curr_string[0];

        Operation curr_op = {0};
        if (init_char == '/') {
            // division
            // format: "/3", "/11"
            curr_op.opcode = OP_DIVISION;
            curr_op.operand1 = strtol(curr_string + 1, NULL, 10);
        } else if (init_char == '*') {
            // multiplication
            // format: "*3", "*11"
            curr_op.opcode = OP_MULTIPLICATION;
            curr_op.operand1 = strtol(curr_string + 1, NULL, 10);
        } else if (strcmp(curr_string, "bksp") == 0) {
            curr_op.opcode = OP_BACKSPACE;
        } else if (strcmp(curr_string, "oct") == 0) {
            curr_op.opcode = OP_OCTAL;
        } else if (len == 4 && curr_string[1] == '-' && curr_string[2] == '>') {
            // map
            // format: "1->9"
            curr_op.opcode = OP_MAP;
            curr_op.operand1 = init_char - '0';
            curr_op.operand2 = curr_string[3] - '0';
        } else if (len == 1 && init_char >= '0' && init_char <= '9') {
            // insert single digit
            curr_op.opcode = OP_INSERT_DIGIT;
            curr_op.operand1 = init_char - '0';
        } else {
            fprintf(stderr, "wtf: unknown button: [%s]\n", curr_string);
            return false;
        }

        operations[i] = curr_op;
    }

    return true;
}

static uint64_t map_digits(uint64_t val, uint64_t from, uint64_t to) {
    uint64_t result = 0, place = 1;
    do {
        uint64_t digit = val % 10;
        result += (digit == from ? to : digit) * place;
        place *= 10;
        val /= 10;
    } while (val > 0);
    return result;
}

static uint64_t to_octal(uint64_t val) {
    uint64_t result = 0, place = 1;
    while (val > 0) {
        result += (val % 8) * place;
        place *= 10;
        val /= 8;
    }
    return result;
}

// returns false if the result doesn't fit on the display (the button does nothing)
bool apply_operation(uint64_t val, Operation *op, uint64_t max_value, uint64_t *result) {
    switch (op->opcode) {
        case OP_DIVISION:
            *result = val / op->operand1;
            break;
        case OP_MULTIPLICATION:
            *result = val * op->operand1;
            break;
        case OP_OCTAL:
            *result = to_octal(val);
            break;
        case OP_MAP:
            *result = map_digits(val, op->operand1, op->operand2);
            break;
        case OP_BACKSPACE:
            *result = val / 10;
            break;
        case OP_INSERT_DIGIT:
            *result = val * 10 + op->operand1;
            break;
    }

    return *result <= max_value;
}

bool search_operation_tree(Operation *operations, size_t button_count, size_t max_depth, size_t max_digits, size_t *result_count, size_t *result_sum) {
    if (max_digits < 1 || max_digits > MAX_SUPPORTED_DIGITS) {
        fprintf(stderr, "ERROR: max_digits must be between 1 and %d\n", MAX_SUPPORTED_DIGITS);
        return false;
    }

    // largest displayable value, e.g. 4 digits -> 9999
    uint64_t max_value = 0;
    for (size_t i = 0; i < max_digits; i++) {
        max_value = max_value * 10 + 9;
    }

    Set_UI64 reachable, current, next;
    if (!Set_UI64_init(&reachable) || !Set_UI64_init(&current) || !Set_UI64_init(&next))
        return false;

    Set_UI64_insert(&reachable, 0);
    Set_UI64_insert(&current, 0);

    for (size_t depth = 0; depth < max_depth && current.count > 0; depth++) {
        for (size_t i = 0; i < current.capacity; i++) {
            if (!current.occupied[i]) continue;
            uint64_t value = current.items[i];

            uint64_t result = 0;
            for (size_t j = 0; j < button_count; j++) {
                if (!apply_operation(value, &operations[j], max_value, &result)) {
                    continue;
                }

                // only expand states we haven't seen before
                SetInsertResult r = Set_UI64_insert(&reachable, result);
                if (r == SET_NOMEM) return false;
                if (r == SET_INSERTED) Set_UI64_insert(&next, result);
            }
        }

        Set_UI64_free(&current);
        current = next;
        if (!Set_UI64_init(&next)) return false;
    }

    size_t sum = 0;
    for (size_t i = 0; i < reachable.capacity; i++) {
        if (reachable.occupied[i]) sum += reachable.items[i];
    }

    *result_count = reachable.count;
    *result_sum = sum;
    Set_UI64_free(&reachable);
    Set_UI64_free(&current);
    Set_UI64_free(&next);
    return true;
}

// if max digits is 0, check only for depth
bool solve(char *file_path, int part, size_t max_depth, size_t max_digits) {
    if (file_path == NULL) {
        fprintf(stderr, "ERROR: Cannot read input file: file_path is NULL\n");
        return false;
    }

    char **button_strings = calloc(MAX_LINE_LENGTH / 4, sizeof(char *));
    size_t *button_string_lengths = calloc(MAX_LINE_LENGTH / 4, sizeof(size_t));
    size_t button_count = 0;
    read_buttons_from_file(file_path, button_strings, button_string_lengths, &button_count);

    Operation *operations = calloc(button_count, sizeof(Operation));

    if (!decipher_operations(button_strings, button_string_lengths, button_count, operations)) {
        fprintf(stderr, "ERROR: Cannot decipher operations\n");
        return false;
    }

    for (size_t i = 0; i < button_count; i++) {
        Operation *curr_op = &operations[i];
        printf("OP #%0zu [%s]:\t%s (operand1=%d operand2=%d opcode=%zu)\n", i, button_strings[i], OP_NAMES[curr_op->opcode], curr_op->operand1, curr_op->operand2, curr_op->opcode);
    }

    size_t reachable_count = 0;
    size_t reachable_sum = 0;
    if (!search_operation_tree(operations, button_count, max_depth, max_digits, &reachable_count, &reachable_sum)) {
        fprintf(stderr, "ERROR: Cannot search operation tree\n");
        return false;
    }

    printf("Answer to Part %d: %zu (%zu distinct numbers)\n", part, reachable_sum, reachable_count);

    for (size_t i = 0; i < button_count; i++) {
        free(button_strings[i]);
    }

    free(button_strings);
    free(button_string_lengths);
    free(operations);

    return true;
}

int main() {
    printf("~~ AoC 2026 -- Day 5 ~~\n");

    char *file_path = "input.txt";
    size_t max_digits = 4;

    if (!solve(file_path, 1, 3, max_digits)) {
        fprintf(stderr, "ERROR: Cannot solve part 1 for %s\n", file_path);
        return 1;
    }
    // no press limit: the search stops once it finds no new numbers
    if (!solve(file_path, 2, SIZE_MAX, max_digits)) {
        fprintf(stderr, "ERROR: Cannot solve part 2 for %s\n", file_path);
        return 1;
    }

    return 0;
}
