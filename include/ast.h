#ifndef AST_H
#define AST_H

#include "symbol_data.h"
#include <stdbool.h>
#include <stddef.h>

typedef enum {
    OP_NEG,    // unarni -

    OP_MUL,
    OP_DIV,

    OP_PLUS,
    OP_MINUS,

    OP_LT,
    OP_LE,
    OP_GT,
    OP_GE,

    OP_EQ,
    OP_NEQ
} Op;

typedef enum {
    EXPR_INT,
    EXPR_DOUBLE,
    EXPR_STRING,
    EXPR_UNIT,    // ()
    EXPR_ID,
    EXPR_UNARY,
    EXPR_BINARY,
    EXPR_FUNC
} ExprType;

typedef struct Expr Expr;

struct Expr {
    ExprType exprType;
    int      line;
    DataType dataType;

    union {
        long long int_value;    // long long kvuli 64 bit hondote v IFJcode26
        double    double_value;
        char*     string_value;
        char*     name;
        struct {
            Op    operator;
            Expr* operand;
        } unary;
        struct {
            Expr* left;
            Op    operator;
            Expr* right;
        } binary;
        struct {
            char*  name;
            Expr** args;
            size_t argc;
        } func;
    } data;
};

Expr* expr_new_int(long long value, int line);
Expr* expr_new_double(double value, int line);
Expr* expr_new_string(const char* value, int line);
Expr* expr_new_unit(int line);
Expr* expr_new_id(const char* value, int line);
Expr* expr_new_unary(Op operator, Expr * operand, int line);
Expr* expr_new_binary(Expr* left, Op operator, Expr * right, int line);
Expr* expr_new_func(const char* name, Expr** args, size_t argc, int line);
void  expr_free(Expr* expr);

#endif
