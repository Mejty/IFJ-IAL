#include "../include/ast.h"
#include "../include/symbol_data.h"
#include <stdlib.h>
#include <string.h>

static Expr* expr_alloc(ExprType type, int line) {
    Expr* e = (Expr*)calloc(1, sizeof(Expr));
    if (e == NULL) {
        return NULL;
    }
    e->line     = line;
    e->exprType = type;
    e->dataType = TYPE_UNKNOWN;
    return e;
}

Expr* expr_new_int(long long value, int line) {
    Expr* e = expr_alloc(EXPR_INT, line);
    if (e == NULL) {
        return NULL;
    }
    e->dataType       = TYPE_INT;
    e->data.int_value = value;
    return e;
}

Expr* expr_new_double(double value, int line) {
    Expr* e = expr_alloc(EXPR_DOUBLE, line);
    if (e == NULL) {
        return NULL;
    }
    e->dataType          = TYPE_DOUBLE;
    e->data.double_value = value;
    return e;
}

Expr* expr_new_string(const char* value, int line) {
    Expr* e = expr_alloc(EXPR_STRING, line);
    if (e == NULL) {
        return NULL;
    }
    e->data.string_value = strdup(value);
    if (e->data.string_value == NULL) {
        free(e);
        return NULL;
    }
    e->dataType = TYPE_STR;
    return e;
}

Expr* expr_new_unit(int line) {
    Expr* e = expr_alloc(EXPR_UNIT, line);
    if (e == NULL) {
        return NULL;
    }
    e->dataType = TYPE_UNIT;
    return e;
}

Expr* expr_new_id(const char* value, int line) {
    Expr* e = expr_alloc(EXPR_ID, line);
    if (e == NULL) {
        return NULL;
    }
    e->data.name = strdup(value);
    if (e->data.name == NULL) {
        free(e);
        return NULL;
    }
    return e;
}

Expr* expr_new_unary(Op op, Expr* operand, int line) {
    Expr* e = expr_alloc(EXPR_UNARY, line);
    if (e == NULL) {
        return NULL;
    }
    e->data.unary.operator= op;
    e->data.unary.operand = operand;
    return e;
}

Expr* expr_new_binary(Expr* left, Op operator, Expr * right, int line) {
    Expr* e = expr_alloc(EXPR_BINARY, line);
    if (e == NULL) {
        return NULL;
    }
    e->data.binary.operator= operator;
    e->data.binary.left  = left;
    e->data.binary.right = right;
    return e;
}

Expr* expr_new_func(const char* name, Expr** args, size_t argc, int line) {
    Expr* e = expr_alloc(EXPR_FUNC, line);
    if (e == NULL) {
        return NULL;
    }
    e->data.func.name = strdup(name);
    if (e->data.func.name == NULL) {
        free(e);
        return NULL;
    }
    e->data.func.argc = argc;
    e->data.func.args = args;

    return e;
}

void expr_free(Expr* expr) {
    if (expr == NULL) {
        return;
    }
    switch (expr->exprType) {
    case EXPR_STRING:
        free(expr->data.string_value);
        break;
    case EXPR_ID:
        free(expr->data.name);
        break;
    case EXPR_UNARY:
        expr_free(expr->data.unary.operand);
        break;
    case EXPR_BINARY:
        expr_free(expr->data.binary.left);
        expr_free(expr->data.binary.right);
        break;
    case EXPR_FUNC:
        for (size_t i = 0; i < expr->data.func.argc; i++) {
            expr_free(expr->data.func.args[i]);
        }
        free((void*)expr->data.func.args);
        free(expr->data.func.name);
        break;
    default:
        break;
    }
    free(expr);
}
