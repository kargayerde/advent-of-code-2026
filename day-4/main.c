#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "../lib/dynamic_array.h"

#define MAX_LINE_LENGTH 2048

char COLOR_CHARS[] = {'r', 'o', 'g', 'y', 'b', 'v', '?'};

enum {
    COLOR_RED,
    COLOR_ORANGE,
    COLOR_YELLOW,
    COLOR_GREEN,
    COLOR_BLUE,
    COLOR_VIOLET,
    COLOR_ANY,
    COLOR_COUNT,
};

typedef Dynamic_Array Barcode;
typedef uint8_t Color_Code;

bool char_to_color_code(char color, Color_Code *cc) {
    if (color == 'r') {
        *cc = COLOR_RED;
    } else if (color == 'o') {
        *cc = COLOR_ORANGE;
    } else if (color == 'y') {
        *cc = COLOR_YELLOW;
    } else if (color == 'g') {
        *cc = COLOR_GREEN;
    } else if (color == 'b') {
        *cc = COLOR_BLUE;
    } else if (color == 'v') {
        *cc = COLOR_VIOLET;
    } else if (color == '?') {
        *cc = COLOR_ANY;
    } else {
        return false;
    }

    return true;
}

bool read_barcodes_from_file(char *file_path, Dynamic_Array *barcode_list, Barcode *unified_barcode) {
    FILE *file = fopen(file_path, "r");
    if (!file) {
        fprintf(stderr, "ERROR: file cannot be opened.\n");
        return false;
    }

    char line[MAX_LINE_LENGTH];
    while (fgets(line, sizeof(line), file) != NULL) {
        // printf("%s", line);

        // size_t length = 0;
        Barcode *current_barcode = dynamic_array_new(sizeof(Color_Code));
        if (current_barcode == NULL) {
            fprintf(stderr, "ERROR: cannot allocate barcode.\n");
            fclose(file);
            return false;
        }

        for (size_t i = 0;
             line[i] != '\0' && line[i] != '\n' && line[i] != '\r';
             i++) {
            Color_Code cc;
            if (!char_to_color_code(line[i], &cc)) {
                fprintf(stderr, "ERROR: cannot decode char to color code: char=%c.\n", line[i]);
                dynamic_array_free(current_barcode);
                fclose(file);
                return false;
            }

            Dynamic_Array_Status status = dynamic_array_push(current_barcode, &cc);
            if (status != DYNAMIC_ARRAY_OK) {
                fprintf(stderr, "ERROR: cannot push color code to barcode: %s.\n", dynamic_array_status_str(status));
                dynamic_array_free(current_barcode);
                fclose(file);
                return false;
            }

            Dynamic_Array_Status status2 = dynamic_array_push(unified_barcode, &cc);
            if (status2 != DYNAMIC_ARRAY_OK) {
                fprintf(stderr, "ERROR: cannot push color code to barcode: %s.\n", dynamic_array_status_str(status2));
                dynamic_array_free(unified_barcode);
                fclose(file);
                return false;
            }
        }

        Dynamic_Array_Status status = dynamic_array_push(barcode_list, current_barcode);
        free(current_barcode);
        if (status != DYNAMIC_ARRAY_OK) {
            fprintf(stderr, "ERROR: cannot push barcode to barcode list: %s.\n", dynamic_array_status_str(status));
            fclose(file);
            return false;
        }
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

void free_barcode_list(Dynamic_Array *barcode_list) {
    if (barcode_list == NULL) {
        return;
    }

    for (size_t i = 0; i < barcode_list->length; i++) {
        Barcode *barcode = dynamic_array_get(barcode_list, i);
        if (barcode != NULL) {
            free(barcode->elements);
        }
    }

    dynamic_array_free(barcode_list);
}

void print_barcode(Barcode *barcode) {
    printf("\t");
    for (size_t j = 0; j < barcode->length; j++) {
        Color_Code *cc = dynamic_array_get(barcode, j);
        if (cc == NULL) {
            fprintf(stderr, "ERROR: Cannot get color from barcode.\n");
            return;
        }

        printf("[%d:%c]", *cc, COLOR_CHARS[*cc]);
    }

    printf("\n");
}

char *barcode_to_string(Barcode *barcode) {
    char *str = malloc(barcode->length + 1);
    if (str == NULL) {
        return NULL;
    }

    for (size_t i = 0; i < barcode->length; i++) {
        Color_Code *cc = dynamic_array_get(barcode, i);
        if (cc == NULL || *cc >= COLOR_COUNT) {
            free(str);
            return NULL;
        }
        str[i] = COLOR_CHARS[*cc];
    }

    str[barcode->length] = '\0';
    return str;
}

bool try_run(Barcode *barcode, Barcode *candidate, bool *found) {
    if (candidate->length == 0 || candidate->length > barcode->length) {
        fprintf(stderr, "ERROR: Candidate must be non-empty and not longer than the barcode\n");
        return false;
    }

    for (size_t k = 0; k < barcode->length; k++) {
        Color_Code *barcode_color = dynamic_array_get(barcode, k);
        Color_Code *candidate_color = dynamic_array_get(candidate, k % candidate->length);
        if (barcode_color == NULL || candidate_color == NULL) {
            return false;
        }

        if (*barcode_color == COLOR_ANY) {
            continue;
        }

        if (*candidate_color == COLOR_ANY) {
            *candidate_color = *barcode_color;
        } else if (*candidate_color != *barcode_color) {
            *found = false;
            return true;
        }
    }

    *found = true;
    return true;
}

bool find_shortest_run(Barcode *target, Barcode *result) {

    for (size_t i = 1; i <= target->length; i++) {
        Barcode *candidate = dynamic_array_slice(target, 0, i);

        bool found = false;
        if (!try_run(target, candidate, &found)) {
            fprintf(stderr, "ERROR: Try run failed\n");
            dynamic_array_free(candidate);
            return false;
        }

        if (found) {
            *result = *candidate;

            char *targetStr = barcode_to_string(target);
            char *resultStr = barcode_to_string(result);

            // printf("Shortest run found: %s (target: %s)\n", resultStr, targetStr);
            free(targetStr);
            free(resultStr);
            free(candidate);
            return true;
        }

        dynamic_array_free(candidate);
    }

    return false;
}

// solution to part 1
bool process_barcodes(Dynamic_Array *barcode_list, size_t *total_instructions) {
    for (size_t i = 0; i < barcode_list->length; i++) {
        Barcode *barcode = dynamic_array_get(barcode_list, i);
        if (barcode == NULL) {
            fprintf(stderr, "ERROR: Cannot get barcode from list.\n");
            return false;
        }

        // printf("Barcode #%04zu:\n", i);
        // print_barcode(barcode);

        Barcode result = {0};
        if (!find_shortest_run(barcode, &result)) {
            fprintf(stderr, "ERROR: Cannot try shortest run\n");
            return false;
        }

        *total_instructions += result.length;

        // printf("---- RESULT FOUND: ");
        // print_barcode(&result);
        free(result.elements);
    }

    return true;
}

int main() {
    printf("~~ AoC 2026 -- Day 4 ~~\n");

    Dynamic_Array *barcode_list = dynamic_array_new(sizeof(Barcode));
    if (barcode_list == NULL) {
        fprintf(stderr, "ERROR: Cannot generate barcode list array\n");
        return 1;
    }

    Barcode *unified_barcode = dynamic_array_new(sizeof(Color_Code));
    bool ok = read_barcodes_from_file("./input.txt", barcode_list, unified_barcode);

    if (!ok) {
        fprintf(stderr, "ERROR: Cannot read barcodes from file.\n");
    } else {
        // part 1
        size_t answer_part_1 = 0;
        ok = process_barcodes(barcode_list, &answer_part_1);
        printf("\n*** PART 1 Answer: Total instructions: %zu\n", answer_part_1);

        Barcode answer_part_2 = {0};
        if (!find_shortest_run(unified_barcode, &answer_part_2)) {
            fprintf(stderr, "ERROR: Cannot try shortest run for Part 2\n");
            ok = false;
        } else {
            // print_barcode(&answer_part_2);
            printf("\n*** PART 2 Answer: length %zu\n", answer_part_2.length);
            free(answer_part_2.elements);
        }
    }

    dynamic_array_free(unified_barcode);
    free_barcode_list(barcode_list);
    return ok ? 0 : 1;
}
