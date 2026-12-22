#include <stdio.h>
#define NOB_IMPLEMENTATION
#include "lib/3rd-party/nob.h"

/* UCBSA2P: unnecessarily complicated build system for AoC 2026 puzzles */

typedef enum {
    LANG_C,
    LANG_LUA,
    // LANG_COUNT,
} Lang;

char *LANG_NAMES[] = {
    "C",
    "Lua"};

typedef struct {
    char *path;
    Lang lang;
} Subproject;

size_t SUBPROJECT_COUNT = 6;
Subproject SUBPROJECTS[] = {
    {.path = "day-1", .lang = LANG_LUA},
    {.path = "day-2", .lang = LANG_C},
    {.path = "day-3", .lang = LANG_C},
    {.path = "day-4", .lang = LANG_C},
    {.path = "day-5", .lang = LANG_C},
    {.path = "day-6", .lang = LANG_C},
};


int run_subproject_lua(Cmd *cmd, char *subproject_path) {
    cmd_append(cmd, "sh", "-c", "cd \"$0\" && lua ./main.lua", subproject_path);
    if (!nob_cmd_run(cmd)) return 1;

    return 0;
}

int build_and_run_subproject_c(Cmd *cmd, char *subproject_path) {
    char out_dir_path[128];
    sprintf(out_dir_path, "%s/out", subproject_path);

    cmd_append(cmd, "mkdir", "-p", out_dir_path);
    if (!nob_cmd_run(cmd)) return 1;

    nob_cc(cmd);       // abstracts away the compiler choice
    nob_cc_flags(cmd); // abstracts away error flags
    cmd_append(cmd, "-g", "-fsanitize=address,undefined");

    char in_file_path[128];
    char out_file_path[128];
    sprintf(in_file_path, "%s/main.c", subproject_path);
    sprintf(out_file_path, "%s/main", out_dir_path);
    cmd_append(cmd, "-o", out_file_path, in_file_path);

    // equivalent to: cmd_append(&cmd, "cc", "-Wall", "-Wextra", "-o", "main", "main.c");
    if (!nob_cmd_run(cmd)) return 1;

    cmd_append(cmd, "sh", "-c", "cd \"$0\" && ./out/main", subproject_path);
    if (!nob_cmd_run(cmd)) return 1;

    return 0;
}

int run_subproject(Cmd *cmd, Subproject *sp) {
    int r = -1;
    switch (sp->lang) {
        case LANG_C:
            r = build_and_run_subproject_c(cmd, sp->path);
            break;
        case LANG_LUA:
            r = run_subproject_lua(cmd, sp->path);
            break;
    }

    return r;
}

int run_all_subprojects(Cmd *cmd) {
    for (int i = 0; i < SUBPROJECT_COUNT; i++) {
        int r = run_subproject(cmd, &SUBPROJECTS[i]) != 0;
        if (r != 0) {
            fprintf(stderr, "ERROR: Could not run subproject: %s", SUBPROJECTS[i].path);
            return r;
        }
    }

    return 0;
}

void print_subprojects() {
    printf("There are %zu subprojects:\n", SUBPROJECT_COUNT);
    for (int i = 0; i < SUBPROJECT_COUNT; i++) {
        printf("  %d. %s (%s)\n", i + 1, SUBPROJECTS[i].path, LANG_NAMES[SUBPROJECTS[i].lang]);
    }
}

void print_help() {
    printf("--- USAGE ---\n");
    print_subprojects();
    printf("-> Run \"./nob <subproject_name>\" to build/run one, or \"./nob all\" to build/run all.\n");
}

void print_bad_param(char *param) {
    fprintf(stderr, "ERROR: Unkown parameter: %s\n", param);
    print_help();
}

bool find_subproject_from_path(char *path, Subproject *result) {
    for (int i = 0; i < SUBPROJECT_COUNT; i++) {
        if (strcmp(path, SUBPROJECTS[i].path) == 0) {
            *result = SUBPROJECTS[i];
            return true;
        }
    }

    return false;
}

int main(int argc, char **argv) {
    NOB_GO_REBUILD_URSELF(argc, argv);
    Cmd cmd = {0};
    // for (int i = 0; i < argc; i++) {
    //     printf("%d: %s\n", i, argv[i]);
    // }

    if (argc < 2) {
        print_help();
        return 0;
    }

    if (argc > 2) {
        fprintf(stderr, "ERROR: too many parameters\n");
        print_help();
        return 1;
    }

    char *param = argv[1];

    if (strcmp(param, "help") == 0 || strcmp(param, "-h") == 0) {
        print_help();
    } else if (strcmp(param, "all") == 0 || strcmp(param, "-a") == 0) {
        int r = run_all_subprojects(&cmd);
        if (r != 0) return r;

    } else {
        Subproject sp = {0};
        if (find_subproject_from_path(param, &sp)) {
            int r = run_subproject(&cmd, &sp);
            if (r != 0) return r;
        } else {
            print_bad_param(param);
            return 1;
        }
    }

    return 0;
}
