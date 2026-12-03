#ifndef IO_HELPERS_H
#define IO_HELPERS_H

#include <unistd.h>
#include <stddef.h>

#define MAX_STR_LEN 128
#define DELIMITERS " \t\r\n"

void display_message(const char *str);
void display_error(const char *pre_str, const char *str);

ssize_t get_input(char *in_ptr);
size_t tokenize_input(char *in_ptr, char **tokens);

#endif
