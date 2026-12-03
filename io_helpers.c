#define _POSIX_C_SOURCE 200809L
#include "io_helpers.h"
#include <string.h>
#include <stdio.h>
#include <unistd.h>

void display_message(const char *str) {
    if (!str) return;
    write(STDOUT_FILENO, str, strnlen(str, MAX_STR_LEN));
}

void display_error(const char *pre_str, const char *str) {
    if (pre_str && *pre_str)
        write(STDERR_FILENO, pre_str, strnlen(pre_str, MAX_STR_LEN));
    if (str && *str)
        write(STDERR_FILENO, str, strnlen(str, MAX_STR_LEN));
    write(STDERR_FILENO, "\n", 1);
}

/* read a line into in_ptr (size must be MAX_STR_LEN+1)
 * returns: number of bytes read, 0 on EOF, -1 on error or too long
 */
ssize_t get_input(char *in_ptr) {
    ssize_t n = read(STDIN_FILENO, in_ptr, MAX_STR_LEN + 1);
    if (n <= 0) return n; // 0 => EOF, -1 => error
    if (n > MAX_STR_LEN) {
        display_error("ERROR: input line too long", "");
        /* consume rest of line */
        int c;
        while ((c = getchar()) != EOF && c != '\n');
        return -1;
    }
    in_ptr[n] = '\0';
    return n;
}

/* Tokenize by whitespace (DELIMITERS), returns token count.
 * tokens array must be at least length of input string.
 * Modifies in_ptr.
 */
size_t tokenize_input(char *in_ptr, char **tokens) {
    size_t count = 0;
    if (!in_ptr || !tokens) return 0;
    char *tok = strtok(in_ptr, DELIMITERS);
    while (tok != NULL) {
        tokens[count++] = tok;
        tok = strtok(NULL, DELIMITERS);
    }
    tokens[count] = NULL;
    return count;
}
