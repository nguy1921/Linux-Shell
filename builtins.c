#define _POSIX_C_SOURCE 200809L
#include "builtins.h"
#include "io_helpers.h"
#include "variables.h"
#include <string.h>
#include <stdio.h>
#include <unistd.h>

/* Forward declarations of command-style builtins implemented in commands.c */
ssize_t cmd_ls(char **tokens);
ssize_t cmd_cd(char **tokens);
ssize_t cmd_cat(char **tokens);
ssize_t cmd_wc(char **tokens);
ssize_t cmd_ps(char **tokens);
ssize_t cmd_kill(char **tokens);

/* Local builtins */
ssize_t bn_echo(char **tokens) {
    /* If piped input is present, read from stdin and write to stdout.
       If no piped input, print provided tokens (with variable expansion). */
    /* Detect piped stdin by attempting to read from stdin after checking tokens.
       We will prefer reading stdin if tokens beyond command are not present.
    */
    if (!tokens) return 0;

    int has_arg = tokens[1] != NULL;

    if (!has_arg) {
        /* Might be piped input — try reading stdin */
        char buf[BUFSIZ];
        int saw = 0;
        while (fgets(buf, sizeof(buf), stdin)) {
            saw = 1;
            display_message(buf);
        }
        if (saw) return 0;
        display_message("\n");
        return 0;
    }

    /* Not piped or has explicit args: print args with variable expansion */
    for (int i = 1; tokens[i]; ++i) {
        if (tokens[i][0] == '$') {
            const char *val = get_variable(tokens[i] + 1);
            display_message(val ? val : "");
        } else {
            display_message(tokens[i]);
        }
        if (tokens[i + 1]) display_message(" ");
    }
    display_message("\n");
    return 0;
}

ssize_t bn_exit(char **tokens) {
    (void)tokens;
    free_variables();
    display_message("exit\n");
    _exit(0);
}

/* List of builtin names and functions. Keep order matched. */
static const char * const BUILTINS[] = {
    "echo", "exit", "ls", "cd", "cat", "wc", "ps", "kill"
};

static const bn_ptr BUILTINS_FN[] = {
    bn_echo, bn_exit, cmd_ls, cmd_cd, cmd_cat, cmd_wc, cmd_ps, cmd_kill
};

#define BUILTINS_COUNT (sizeof(BUILTINS)/sizeof(BUILTINS[0]))

bn_ptr check_builtin(const char *cmd) {
    if (!cmd) return NULL;
    for (size_t i = 0; i < BUILTINS_COUNT; ++i) {
        if (strncmp(BUILTINS[i], cmd, MAX_STR_LEN) == 0) return BUILTINS_FN[i];
    }
    return NULL;
}
