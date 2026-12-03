#ifndef COMMANDS_H
#define COMMANDS_H

#include <unistd.h>

ssize_t cmd_ls(char **tokens);
ssize_t cmd_cd(char **tokens);
ssize_t cmd_cat(char **tokens);
ssize_t cmd_wc(char **tokens);

/* these commands need access to tracked processes in mysh.c */
ssize_t cmd_ps(char **tokens);
ssize_t cmd_kill(char **tokens);

/* process table defined in mysh.c - declared extern here */
typedef struct {
    pid_t pid;
    char cmd[128];
    int active;
} process_entry;

extern process_entry processes[];
extern int processes_count;

#endif
