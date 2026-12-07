#define NOB_IMPLEMENTATION
#include "../lib/nob.h"


int main(int argc, char **argv) {
    NOB_GO_REBUILD_URSELF(argc, argv);
    Cmd cmd = {0};
    
    cmd_append(&cmd, "mkdir", "-p", "./out");
    if (!nob_cmd_run(&cmd)) return 1;
    
    nob_cc(&cmd);       // abstracts away the compiler choice
    nob_cc_flags(&cmd); // abstracts away error flags
    cmd_append(&cmd, "-o", "./out/main", "main.c");
    // equivalent to:
    // cmd_append(&cmd, "cc", "-Wall", "-Wextra", "-o", "main", "main.c");
    if (!nob_cmd_run(&cmd)) return 1;
    
    cmd_append(&cmd, "./out/main");
    if (!nob_cmd_run(&cmd)) return 1;
    return 0;
}
