#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LINE_LENGTH 256
#define MAX_LIGHTS 65536

typedef struct {
    size_t neighbour_count;
    size_t neighbour_ids[4];
} Light;

bool neighbours_contain(Light *light, size_t candidate_id) {
    if (candidate_id == 0) {
        fprintf(stderr, "ERROR: neigbour candidate id cannot be 0\n");
        return false;
    }

    for (size_t i = 0; i < light->neighbour_count; i++) {
        if (light->neighbour_ids[i] == candidate_id) {
            return true;
        }
    }

    return false;
}

bool add_neighbour(Light *light, size_t neighbour_id) {
    if (neighbours_contain(light, neighbour_id)) {
        return true;
    }

    if (light->neighbour_count >= 4) {
        fprintf(stderr, "ERROR: light cannot have more than 4 neighbours\n");
        return false;
    }

    light->neighbour_ids[light->neighbour_count++] = neighbour_id;
    return true;
}

bool parse_id(char **cursor, size_t *id) {
    char *end = NULL;
    *id = strtoul(*cursor, &end, 10);
    if (end == *cursor || *id == 0 || *id >= MAX_LIGHTS) {
        return false;
    }

    *cursor = end;
    return true;
}

bool parse_line(char *line, Light *lights) {
    char *cursor = line;

    size_t light_id = 0;
    if (!parse_id(&cursor, &light_id) || *cursor != '-') {
        return false;
    }

    do {
        cursor++;

        size_t neighbour_id = 0;
        if (!parse_id(&cursor, &neighbour_id)) {
            return false;
        }

        if (!add_neighbour(&lights[light_id], neighbour_id) ||
            !add_neighbour(&lights[neighbour_id], light_id)) {
            return false;
        }
    } while (*cursor == ',');

    return *cursor == '\0' || *cursor == '\n' || *cursor == '\r';
}

bool read_puzzle_input(char *file_path, Light *lights) {
    FILE *file = fopen(file_path, "r");
    if (!file) {
        fprintf(stderr, "ERROR: file cannot be opened.\n");
        return false;
    }

    char line[MAX_LINE_LENGTH];
    while (fgets(line, sizeof(line), file) != NULL) {
        // printf("%s", line);
        if (!parse_line(line, lights)) {
            fprintf(stderr, "ERROR couldn't parse line\n");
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

bool get_corners(Light *lights, size_t *corner_ids) {
    size_t cursor = 0;
    size_t i = 0;

    while (cursor < 4) {
        if (lights[i].neighbour_count == 2) {
            corner_ids[cursor] = i;
            cursor++;
        }
        i++;
    }

    return true;
}

// instead of importing lemath for sqrt
size_t discrete_sqrt(size_t x) {
    size_t sqrt_x = 0;
    while (sqrt_x * sqrt_x < x) {
        sqrt_x++;
    }
    return sqrt_x;
}

// search by diagonals, breadth first
bool run_search_for_corner(Light *lights, size_t grid_edge_length, size_t corner_id, size_t *diagonal) {
    size_t *next_diagonal = calloc(grid_edge_length, sizeof(size_t));
    bool *visited = calloc(MAX_LIGHTS, sizeof(bool));

    bool success = true;
    size_t diagonal_length = 1;

    diagonal[0] = corner_id;
    visited[corner_id] = true;

    // the longest diagonal has as many lights as the grid edge
    while (success && diagonal_length < grid_edge_length) {
        size_t next_length = 0;
        for (size_t i = 0; i < diagonal_length; i++) {
            Light *light = &lights[diagonal[i]];

            for (size_t n = 0; n < light->neighbour_count; n++) {
                size_t neighbour_id = light->neighbour_ids[n];
                if (visited[neighbour_id]) continue;

                // mark when adding, two lights on this diagonal can share a neighbour
                visited[neighbour_id] = true;
                if (next_length < grid_edge_length) {
                    next_diagonal[next_length] = neighbour_id;
                }
                next_length++;
            }
        }

        if (next_length != diagonal_length + 1) {
            fprintf(stderr, "ERROR: expected %zu lights on diagonal, found %zu\n", diagonal_length + 1, next_length);
            success = false;
        } else {
            memcpy(diagonal, next_diagonal, next_length * sizeof(size_t));
            diagonal_length = next_length;
        }
    }

    free(visited);
    free(next_diagonal);
    return success;
}

bool intersection(size_t *arr1, size_t arr1_len, size_t *arr2, size_t arr2_len, size_t *intersection, size_t intersection_capacity, size_t *intersection_len) {
    *intersection_len = 0;

    for (size_t i = 0; i < arr1_len; i++) {
        for (size_t j = 0; j < arr2_len; j++) {
            if (arr1[i] == arr2[j]) {
                if (*intersection_len == intersection_capacity) {
                    fprintf(stderr, "ERROR: intersection does not fit in %zu elements\n", intersection_capacity);
                    return false;
                }

                intersection[*intersection_len] = arr1[i];
                (*intersection_len)++;
                break;
            }
        }
    }

    return true;
}

bool find_center(Light *lights, size_t grid_edge_length, size_t *corner_ids, size_t *center_id) {
    size_t *diagonal = calloc(grid_edge_length, sizeof(size_t));
    size_t *other_diagonal = calloc(grid_edge_length, sizeof(size_t));
    size_t *common = calloc(grid_edge_length, sizeof(size_t));

    bool found = false;
    bool success = run_search_for_corner(lights, grid_edge_length, corner_ids[0], diagonal);

    for (size_t i = 1; success && !found && i < 4; i++) {
        size_t common_len = 0;
        success = run_search_for_corner(lights, grid_edge_length, corner_ids[i], other_diagonal) &&
                  intersection(diagonal, grid_edge_length, other_diagonal, grid_edge_length,
                               common, grid_edge_length, &common_len);

        if (success && common_len == 1) {
            *center_id = common[0];
            found = true;
        }
    }

    free(common);
    free(other_diagonal);
    free(diagonal);
    return found;
}

int main() {
    printf("~~ Advent of Code 2026 Day 6 ~~\n");

    Light lights[MAX_LIGHTS] = {0};
    size_t lights_count = 0;

    if (!read_puzzle_input("input.txt", lights)) {
        fprintf(stderr, "ERROR: Cannot read input file\n");
        return 1;
    }

    for (size_t i = 0; i < MAX_LIGHTS; i++) {
        if (lights[i].neighbour_count > 0) {
            lights_count++;
        }
    }

    size_t grid_edge_length = discrete_sqrt(lights_count);
    printf("Light count=%zu Grid edge lenght=%zu\n", lights_count, grid_edge_length);

    size_t corner_ids[4] = {0};
    if (!get_corners(lights, corner_ids)) {
        fprintf(stderr, "ERROR: Cannot get corner lights\n");
        return 1;
    }

    for (size_t i = 0; i < 4; i++) {
        printf("\tCorner #%zu - light_id=%zu\n", i, corner_ids[i]);
    }

    size_t center_id = 0;
    if (!find_center(lights, grid_edge_length, corner_ids, &center_id)) {
        fprintf(stderr, "ERROR: Cannot find the center light\n");
        return 1;
    }

    printf("Part 1 Answer: Center light: %zu\n", center_id);

    return 0;
}
