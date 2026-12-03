#ifndef VARIABLES_H
#define VARIABLES_H

#include <stddef.h>

void set_variable(const char *name, const char *value);
char *get_variable(const char *name);
void free_variables(void);

#endif
