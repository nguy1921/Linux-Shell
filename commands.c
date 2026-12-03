#define _POSIX_C_SOURCE 200809L
#include "commands.h"
#include "io_helpers.h"
#include "variables.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>

/* processes[] and processes_count are defined in mysh.c; declared extern in header */
extern process_entry processes[];
extern int processes_count;

/* ------ cd ------ */
ssize_t cmd_cd(char **tokens) {
    char *path = tokens[1];
    if (!path) {
        /* change to HOME */
        path = getenv("HOME");
        if (!path) {
            display_error("ERROR: ", "HOME not set");
            return -1;
        }
    }

    /* handle dots like ..., .... by converting them */
    if (strcmp(path, ".") == 0) return 0;
    if (strcmp(path, "..") == 0) return chdir("..") == 0 ? 0 : (display_error("ERROR: Invalid path: ", path), -1);
    if (strcmp(path, "...") == 0) return chdir("../..") == 0 ? 0 : (display_error("ERROR: Invalid path: ", path), -1);
    if (strcmp(path, "....") == 0) return chdir("../../..") == 0 ? 0 : (display_error("ERROR: Invalid path: ", path), -1);

    if (chdir(path) != 0) {
        display_error("ERROR: Invalid path: ", path);
        return -1;
    }
    return 0;
}

/* ------ ls (simple with recursion/filter/depth) ------ */
static ssize_t ls_helper(const char *path, const char *filter, int depth, int max_depth) {
    if (max_depth != -1 && depth > max_depth) return 0;

    DIR *d = opendir(path);
    if (!d) {
        display_error("ERROR: Invalid path: ", path);
        return -1;
    }
    struct dirent *ent;
    while ((ent = readdir(d))) {
        if (ent->d_name[0] == '.') continue; /* skip hidden */
        if (!filter || strstr(ent->d_name, filter)) {
            display_message(ent->d_name);
            display_message("\n");
        }
        if (ent->d_type == DT_DIR) {
            /* build new path safely */
            char child[MAX_STR_LEN];
            if (snprintf(child, sizeof(child), "%s/%s", path, ent->d_name) >= (int)sizeof(child)) {
                display_error("ERROR: Path too long", child);
                continue;
            }
            ls_helper(child, filter, depth + 1, max_depth);
        }
    }
    closedir(d);
    return 0;
}

ssize_t cmd_ls(char **tokens) {
    const char *path = ".";
    const char *filter = NULL;
    int rec = 0, max_depth = -1;

    for (int i = 1; tokens[i]; ++i) {
        if (strcmp(tokens[i], "--rec") == 0) rec = 1;
        else if (strcmp(tokens[i], "--d") == 0) {
            if (!tokens[++i]) { display_error("ERROR: Missing depth value", ""); return -1; }
            max_depth = atoi(tokens[i]);
            if (max_depth < 0) { display_error("ERROR: Invalid depth value", tokens[i]); return -1; }
        } else if (strcmp(tokens[i], "--f") == 0) {
            if (!tokens[++i]) { display_error("ERROR: Missing filter value", ""); return -1; }
            filter = tokens[i];
        } else path = tokens[i];
    }

    if (max_depth != -1 && !rec) { display_error("ERROR: --d requires --rec", ""); return -1; }
    return ls_helper(path, filter, 0, rec ? max_depth : -1);
}

/* ------ cat ------ */
ssize_t cmd_cat(char **tokens) {
    FILE *fp = NULL;
    char buf[BUFSIZ];

    if (tokens[1]) {
        fp = fopen(tokens[1], "r");
        if (!fp) { display_error("ERROR: Cannot open file", tokens[1]); return -1; }
    } else {
        fp = stdin;
    }

    int seen = 0;
    while (fgets(buf, sizeof(buf), fp)) {
        seen = 1;
        fputs(buf, stdout);
    }

    if (!seen) {
        display_error("ERROR: No input source provided", "");
        if (fp != stdin) fclose(fp);
        return -1;
    }

    if (fp != stdin) fclose(fp);
    return 0;
}

/* ------ wc ------
   prints: word count, char count, newline count in required format (word/char/newline)
*/
ssize_t cmd_wc(char **tokens) {
    FILE *fp = NULL;
    char buf[BUFSIZ];
    long words = 0, chars = 0, lines = 0;
    int in_word = 0;

    if (tokens[1]) {
        fp = fopen(tokens[1], "r");
        if (!fp) { display_error("ERROR: Cannot open file", tokens[1]); return -1; }
    } else {
        fp = stdin;
    }

    int seen = 0;
    while (fgets(buf, sizeof(buf), fp)) {
        seen = 1;
        for (char *p = buf; *p; ++p) {
            ++chars;
            if (*p == '\n') ++lines;
            if (*p == ' ' || *p == '\n' || *p == '\t' || *p == '\r') {
                in_word = 0;
            } else if (!in_word) {
                in_word = 1;
                ++words;
            }
        }
    }

    if (!seen) {
        display_error("ERROR: No input source provided", "");
        if (fp != stdin) fclose(fp);
        return -1;
    }

    printf("word count %ld\ncharacter count %ld\nnewline count %ld\n", words, chars, lines);

    if (fp != stdin) fclose(fp);
    return 0;
}

/* ------ ps and kill (operate on the shell's process table) ------ */
ssize_t cmd_ps(char **tokens) {
    (void)tokens;
    for (int i = 0; i < processes_count; ++i) {
        if (processes[i].active) {
            printf("%s %d\n", processes[i].cmd, (int)processes[i].pid);
        }
    }
    return 0;
}

ssize_t cmd_kill(char **tokens) {
    if (!tokens[1]) { display_error("ERROR: Missing PID", ""); return -1; }
    pid_t pid = (pid_t)atoi(tokens[1]);
    int signum = SIGTERM;
    if (tokens[2]) signum = atoi(tokens[2]);
    if (signum <= 0 || signum >= 64) { display_error("ERROR: Invalid signal specified", ""); return -1; }
    if (kill(pid, signum) == -1) {
        display_error("ERROR: The process does not exist", "");
        return -1;
    }
    return 0;
}
