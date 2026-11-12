#include "../include/ast.h"
#include <stdlib.h>
#include <string.h>

static Expr *expr_alloc(ExprType type, int line) {
    Expr *e = (Expr *) calloc(1, sizeof(Expr));
    if (e == NULL) {
        return NULL;
    }
    e->line = line;
    e->exprType = type;
    e->dataType = TYPE_UNKNOWN;
    return e;
}

Expr *expr_new_int(long long value, int line) {
    Expr *e = expr_alloc(EXPR_INT, line);
    if (e == NULL) {
        return NULL;
    }
    e->dataType = TYPE_INT;
    e->data.int_value = value;
    return e;
}

Expr *expr_new_double(double value, int line) {
    Expr *e = expr_alloc(EXPR_DOUBLE, line);
    if (e == NULL) {
        return NULL;
    }
    e->dataType = TYPE_DOUBLE;
    e->data.double_value = value;
    return e;
}

static char *string_copy(const char *s) {
    size_t len = strlen(s) + 1;
    char *tmp = (char *) malloc(sizeof(char) * len);
    if (tmp == NULL) {
        return NULL;
    }
    strcpy(tmp, s);
    return tmp;
}

Expr *expr_new_string(const char *value, int line) {
    Expr *e = expr_alloc(EXPR_STRING, line);
    if (e == NULL) {
        return NULL;
    }
    e->data.string_value = string_copy(value);
    if (e->data.string_value == NULL) {
        free(e);
        return NULL;
    }
    e->dataType = TYPE_STR;
    return e;
}

Expr *expr_new_unit(int line) {
    Expr *e = expr_alloc(EXPR_UNIT, line);
    if (e == NULL) {
        return NULL;
    }
    e->dataType = TYPE_UNIT;
    return e;
}

Expr *expr_new_id(const char *value, int line) {
    Expr *e = expr_alloc(EXPR_ID, line);
    if (e == NULL) {
        return NULL;
    }
    e->data.name = string_copy(value);
    if (e->data.name == NULL) {
        free(e);
        return NULL;
    }
    return e;
}

