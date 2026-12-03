#ifndef BUILTINS_H
#define BUILTINS_H

#include <unistd.h>

typedef ssize_t (*bn_ptr)(char **);

/* builtin declarations (some implemented in commands.c and some here) */
ssize_t bn_echo(char **tokens);
ssize_t bn_exit(char **tokens);

bn_ptr check_builtin(const char *cmd);

#endif
