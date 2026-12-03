#include "variables.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* Simple linked-list of name/value strings.
 * We allocate name and value on heap.
 */

typedef struct Var {
    char *name;
    char *value;
    struct Var *next;
} Var;

static Var *vars = NULL;

void set_variable(const char *name, const char *value) {
    if (!name) return;
    Var *cur = vars;
    while (cur) {
        if (strcmp(cur->name, name) == 0) {
            free(cur->value);
            cur->value = strdup(value ? value : "");
            return;
        }
        cur = cur->next;
    }
    Var *v = malloc(sizeof(Var));
    if (!v) return;
    v->name = strdup(name);
    v->value = strdup(value ? value : "");
    v->next = vars;
    vars = v;
}

char *get_variable(const char *name) {
    if (!name) return NULL;
    Var *cur = vars;
    while (cur) {
        if (strcmp(cur->name, name) == 0) return cur->value;
        cur = cur->next;
    }
    return ""; /* undefined variable -> empty string as required */
}

void free_variables(void) {
    Var *cur = vars;
    while (cur) {
        Var *n = cur->next;
        free(cur->name);
        free(cur->value);
        free(cur);
        cur = n;
    }
    vars = NULL;
}
