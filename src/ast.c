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

Expr *expr_new_unary(Op op, Expr *operand, int line) {
    Expr *e = expr_alloc(EXPR_UNARY, line);
    if (e == NULL) {
        return NULL;
    }
    e->data.unary.op = op;
    e->data.unary.operand = operand;
    return e;
}

Expr *expr_new_binary(Expr *left, Op op, Expr *right, int line) {
    Expr *e = expr_alloc(EXPR_BINARY, line);
    if (e == NULL) {
        return NULL;
    }
    e->data.binary.op = op;
    e->data.binary.left = left;
    e->data.binary.right = right;
    return e;
}

Expr *expr_new_func(const char *name, Expr **args, size_t argc, int line) {
    Expr *e = expr_alloc(EXPR_FUNC, line);
    if (e == NULL) {
        return NULL;
    }
    e->data.func.name = string_copy(name);
    if (e->data.func.name == NULL) {
        free(e);
        return NULL;
    }
    e->data.func.argc = argc;
    e->data.func.args = args;
    
    return e;
}

void expr_free(Expr *e) {
    if (e == NULL) {
        return;
    }
    switch (e->exprType) {
        case EXPR_STRING:
            free(e->data.string_value);
            break;
        case EXPR_ID:
            free(e->data.name);
            break;
        case EXPR_UNARY:
            expr_free(e->data.unary.operand);
            break;
        case EXPR_BINARY:
            expr_free(e->data.binary.left);
            expr_free(e->data.binary.right);
            break;
        case EXPR_FUNC:
            for (size_t i = 0; i < e->data.func.argc; i++) {
                expr_free(e->data.func.args[i]);
            }
            free(e->data.func.args);
            free(e->data.func.name);
            break;
        default:
            break;
    }
    free(e);
}
