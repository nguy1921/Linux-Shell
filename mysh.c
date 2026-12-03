#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <errno.h>

#include "io_helpers.h"
#include "builtins.h"
#include "commands.h"
#include "variables.h"

/* Process table (owned by shell). Commands.c will reference this via extern. */
process_entry processes[128];
int processes_count = 0;

/* simple helper to store background job */
static void add_background(pid_t pid, const char *cmd) {
    if (processes_count >= 128) return;
    processes[processes_count].pid = pid;
    strncpy(processes[processes_count].cmd, cmd, sizeof(processes[processes_count].cmd)-1);
    processes[processes_count].cmd[sizeof(processes[processes_count].cmd)-1] = '\0';
    processes[processes_count].active = 1;
    processes_count++;
}

/* reap children and announce Done messages */
static void sigchld_handler(int sig) {
    (void)sig;
    int status;
    pid_t pid;
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
        for (int i = 0; i < processes_count; ++i) {
            if (processes[i].pid == pid && processes[i].active) {
                printf("[%d]+ Done %s\n", i + 1, processes[i].cmd);
                processes[i].active = 0;
                break;
            }
        }
    }
}

static void setup_signals(void) {
    struct sigaction sa;
    sa.sa_handler = sigchld_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART | SA_NOCLDSTOP;
    sigaction(SIGCHLD, &sa, NULL);

    /* ignore SIGINT in shell so Ctrl+C doesn't kill shell */
    struct sigaction sa2;
    sa2.sa_handler = SIG_IGN;
    sigemptyset(&sa2.sa_mask);
    sa2.sa_flags = 0;
    sigaction(SIGINT, &sa2, NULL);
}

/* Split tokens into commands separated by '|' and execute pipeline.
   Supports multiple pipeline segments. Builtins are invoked in children. */
static void execute_pipeline(char **tokens, int background) {
    /* build array of command start pointers */
    char *cmds[64];
    int cmd_idx = 0;
    cmds[cmd_idx++] = tokens;
    for (int i = 0; tokens[i]; ++i) {
        if (strcmp(tokens[i], "|") == 0) {
            tokens[i] = NULL;
            cmds[cmd_idx++] = &tokens[i+1];
        }
    }
    cmds[cmd_idx] = NULL;

    int in_fd = -1;
    int fds[2];
    pid_t last_pid = -1;

    for (int ci = 0; ci < cmd_idx; ++ci) {
        if (ci < cmd_idx - 1) {
            if (pipe(fds) == -1) { display_error("ERROR: pipe failed", ""); return; }
        }

        pid_t pid = fork();
        if (pid == 0) {
            /* child */
            if (in_fd != -1) {
                dup2(in_fd, STDIN_FILENO);
                close(in_fd);
            }
            if (ci < cmd_idx - 1) {
                dup2(fds[1], STDOUT_FILENO);
                close(fds[0]);
                close(fds[1]);
            }
            /* run builtin if present */
            bn_ptr b = check_builtin(cmds[ci][0]);
            if (b) {
                b(cmds[ci]);
                _exit(0);
            } else {
                execvp(cmds[ci][0], cmds[ci]);
                display_error("ERROR: Command not found: ", cmds[ci][0]);
                _exit(127);
            }
        } else if (pid > 0) {
            /* parent */
            if (in_fd != -1) close(in_fd);
            if (ci < cmd_idx - 1) {
                close(fds[1]);
                in_fd = fds[0];
            }
            last_pid = pid;
        } else {
            display_error("ERROR: fork failed", "");
            return;
        }
    }

    /* parent: if background, add last child to background table and do NOT wait
       otherwise wait for all children in pipeline */
    if (background && last_pid > 0) {
        add_background(last_pid, tokens[0] ? tokens[0] : "");
        printf("[%d] %d\n", processes_count, (int)last_pid); /* note: add_background increments count already */
    } else {
        /* wait for all children */
        int status;
        while (wait(&status) > 0) { if (errno != ECHILD) ; }
    }
}

static int is_assignment(const char *s) {
    /* simple check: contains '=' and no spaces (tokenized already) */
    if (!s) return 0;
    const char *eq = strchr(s, '=');
    if (!eq) return 0;
    /* ensure there is at least one char before '=' */
    if (eq == s) return 0;
    return 1;
}

int main(void) {
    setup_signals();
    char input_buf[MAX_STR_LEN + 1];
    input_buf[MAX_STR_LEN] = '\0';
    char *tokens[MAX_STR_LEN] = {NULL};

    while (1) {
        display_message("mysh$ ");
        ssize_t r = get_input(input_buf);
        if (r == 0) { display_message("\n"); break; } /* EOF */

        if (r == -1) continue;
        size_t tc = tokenize_input(input_buf, tokens);
        if (tc == 0) continue;

        /* check exit */
        if (strcmp(tokens[0], "exit") == 0) {
            free_variables();
            break;
        }

        /* check assignment like myvar=hello (first token only) */
        if (is_assignment(tokens[0])) {
            char *eq = strchr(tokens[0], '=');
            *eq = '\0';
            set_variable(tokens[0], eq + 1);
            continue;
        }

        /* background detection (if last token is & ) */
        int background = 0;
        if (tc >= 1 && strcmp(tokens[tc - 1], "&") == 0) {
            background = 1;
            tokens[tc - 1] = NULL;
        }

        /* expand variables for tokens (all tokens) - each token starting with $ */
        for (size_t i = 0; tokens[i]; ++i) {
            if (tokens[i][0] == '$' && tokens[i][1] != '\0') {
                char *val = get_variable(tokens[i] + 1);
                /* replace token pointer with a malloc'd copy so execvp/builtins can use it */
                char *copy = strdup(val ? val : "");
                tokens[i] = copy;
            }
        }

        execute_pipeline(tokens, background);

        /* free allocated expanded tokens (those that started with $) */
        for (size_t i = 0; tokens[i]; ++i) {
            /* we only strdup'ed for $-tokens; heuristic: these won't point into input_buf.
               For simplicity attempt to free if token not within input_buf range */
        }
    }

    return 0;
}
