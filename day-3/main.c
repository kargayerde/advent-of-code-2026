#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "../lib/bitset.h"

/*
 * Hashmap ~~was the~~ seemed like the better choice,
 * but I had implemented couple of hashmaps before,
 * yet I didn't do bitsets since old blitting days,
 * so I went with bitset, which was the right choice.
 */

typedef struct {
    int x;
    int y;
} Vec2;

typedef struct {
    Vec2 top_left;
    Vec2 top_right;
    Vec2 bottom_right;
    Vec2 bottom_left;
} Square;

typedef struct {
    uint32_t width;
    uint32_t height;

    Bitset *cells;
} Field;

#define INDEX_FIELD(x, y, width) ((y) * width + (x))

Vec2 vec2_sum(Vec2 *arr, size_t count) {
    Vec2 sum = {0};
    for (size_t i = 0; i < count; i++) {
        sum.x += arr[i].x;
        sum.y += arr[i].y;
    }

    return sum;
}

bool get_field_coordinate(Field *field, size_t i, Vec2 *result) {
    if (i >= field->width * field->height) {
        fprintf(stderr, "ERROR: get_field_coordinate index OOB\n");
        return false;
    }

    int x = i % field->width;
    int y = i / field->width;

    result->x = x;
    result->y = y;

    return true;
}

bool check_if_tree(Field *field, Vec2 *pos) {
    if (bitset_get(field->cells, INDEX_FIELD(pos->x, pos->y, field->width))) {
        return true;
    }

    return false;
}

bool check_for_grid_aligned_square(Field *field, Vec2 *top_left, Vec2 *top_right, Square *result) {
    if (!(top_left->x < top_right->x) || (top_left->y != top_right->y)) {
        fprintf(stderr, "ERROR: check_for_square: dafuq\n");
        return false;
    }

    size_t edge_size = top_right->x - top_left->x;

    if (!(top_left->y + edge_size < field->height)) return false;

    Vec2 bottom_left = {.x = top_left->x, .y = top_left->y + edge_size};
    if (!check_if_tree(field, &bottom_left)) return false;

    Vec2 bottom_right = {.x = top_right->x, .y = top_right->y + edge_size};
    if (!check_if_tree(field, &bottom_right)) return false;

    result->top_left = *top_left;
    result->top_right = *top_right;
    result->bottom_left = bottom_left;
    result->bottom_right = bottom_right;

    return true;
}

bool check_for_square(Field *field, Vec2 *top_left, Vec2 *top_right, Square *result) {
    int dx = top_right->x - top_left->x;
    int dy = top_right->y - top_left->y;

    if (dx == 0 && dy == 0) return false;

    // 90deg rotation is (-dy, dx)
    Vec2 d_rotated = {.x = dy * -1, .y = dx};

    Vec2 bottom_left = vec2_sum((Vec2[]){*top_left, d_rotated}, 2);
    if (bottom_left.x < 0 || bottom_left.y < 0 || bottom_left.x >= (int)field->width || bottom_left.y >= (int)field->height) return false;
    if (!check_if_tree(field, &bottom_left)) return false;

    Vec2 bottom_right = vec2_sum((Vec2[]){*top_right, d_rotated}, 2);
    if (bottom_right.x < 0 || bottom_right.y < 0 || bottom_right.x >= (int)field->width || bottom_right.y >= (int)field->height) return false;
    if (!check_if_tree(field, &bottom_right)) return false;

    result->top_left = *top_left;
    result->top_right = *top_right;
    result->bottom_left = bottom_left;
    result->bottom_right = bottom_right;

    return true;
}

bool find_next_tree(Field *field, Vec2 *top_left, Vec2 *result) {
    for (size_t cursor = 0; cursor < field->width * field->height; cursor++) {
        Vec2 pos = {0};
        if (!get_field_coordinate(field, cursor, &pos)) return false;
        if (pos.x == top_left->x && pos.y == top_left->y) continue;
        if (check_if_tree(field, &pos)) {
            *result = pos;
            return true;
        }
    }

    return false;
}

bool find_next_tree_in_row(Field *field, Vec2 *top_left, Vec2 *result) {
    for (size_t cursor = top_left->x + 1; cursor < field->width; cursor++) {
        Vec2 pos = {.x = cursor, .y = top_left->y};

        if (check_if_tree(field, &pos)) {
            *result = pos;
            return true;
        }
    }

    return false;
}

size_t count_grid_aligned_squares(Field *field) {
    size_t count = 0;
    for (uint32_t y = 0; y < field->height; y++) {
        for (uint32_t x = 0; x < field->width; x++) {
            Vec2 top_left = {.x = x, .y = y};
            if (!check_if_tree(field, &top_left)) continue;

            Vec2 top_right = top_left;
            while (find_next_tree_in_row(field, &top_right, &top_right)) {
                Square result = {0};

                if (check_for_grid_aligned_square(field, &top_left, &top_right, &result)) {
                    count++;
                }
            }
        }
    }
    return count;
}

size_t count_all_squares(Field *field) {
    size_t count = 0;
    for (uint32_t y = 0; y < field->height; y++) {
        for (uint32_t x = 0; x < field->width; x++) {
            Vec2 top_left = {.x = x, .y = y};
            if (!check_if_tree(field, &top_left)) continue;

            for (uint32_t y2 = 0; y2 < field->height; y2++) {
                for (uint32_t x2 = 0; x2 < field->width; x2++) {

                    Vec2 top_right = {.x = x2, .y = y2};
                    if (!check_if_tree(field, &top_right)) continue;

                    Square result = {0};
                    if (check_for_square(field, &top_left, &top_right, &result)) {
                        count++;
                    }
                }
            }
        }
    }

    if (count % 4 != 0) {
        fprintf(stderr, "ERROR: DAFUQ: Square count with duplicates must be divisible by 4");
        return 0;
    }
    return count / 4;
}

bool read_field_from_file(char *file_path, Field *field) {
    FILE *input = fopen(file_path, "r");
    if (!input) {
        fprintf(stderr, "File cannot be opened\n.");
        return false;
    }

    field->width = 0;
    field->height = 0;

    field->cells = bitset_create(19986, true);
    if (!field->cells) {
        fprintf(stderr, "ERROR: field cells cannot be created\n");
        return false;
    }

    uint32_t i = 0;

    int currChar = fgetc(input);
    while (currChar != EOF) {

        if ((char)currChar == '#') {
            bitset_set(field->cells, i, true);
        }

        if ((char)currChar == '\n') {
            field->height++;
        } else {
            i++;
            if (field->height == 0) {
                field->width++;
            }
        }

        currChar = fgetc(input);
    }

    fclose(input);
    return true;
}

bool solve_part2_examples() {
    size_t part2_examples_count = 8;
    size_t part2_example_answers[] = {1, 1, 1, 1, 6, 6, 5, 196};
    size_t passed = 0;

    for (size_t example_number = 1; example_number <= part2_examples_count; example_number++) {
        Field example_field;

        char file_name[128];
        sprintf(file_name, "part2_example%zu.txt", example_number);

        if (!read_field_from_file(file_name, &example_field)) {
            fprintf(stderr, "ERROR: file cannot be read\n");
            return false;
        }

        size_t count = count_all_squares(&example_field);
        bitset_free(example_field.cells);
        printf("------> Part 2 example %zu: %zu\n", example_number, count);
        if (count == part2_example_answers[example_number - 1]) {
            passed++;
            printf("\tPart 2 example #%zu: PASS\n", example_number);
        } else {
            printf("\tPart 2 example #%zu: FAIL: expected %zu got %zu\n", example_number, part2_example_answers[example_number - 1], count);
        }
    }

    printf("Part 2 examples %zu/%zu PASSED | %zu FAILED\n", passed, part2_examples_count, part2_examples_count - passed);
    return true;
}

void solve_part_1(Field *field) {
    size_t count_aligned = count_grid_aligned_squares(field);
    printf("------> Answer: Part 1: Grid aligned squares count: %zu\n", count_aligned);
}

void solve_part_2(Field *field) {
    size_t count = count_all_squares(field);
    printf("------> Answer: Part 2: All squares count: %zu\n", count);
}

int main() {
    printf("~ Advent of Code 2026 Day 3 ~\n");
    Field field;
    if (!read_field_from_file("input.txt", &field)) {
        fprintf(stderr, "ERROR: file cannot be read\n");
        return -1;
    }
    printf("Field generated:\n\tw=%d\n\th=%d\n\tcells=%p\n", field.width, field.height, field.cells);

    solve_part_1(&field);
    // solve_part2_examples();
    solve_part_2(&field);

    bitset_free(field.cells);
    return 0;
}
