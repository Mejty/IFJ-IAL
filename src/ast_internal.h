#ifndef AST_INTERNAL_H
#define AST_INTERNAL_H

#include "../include/ast.h"
#include "symbol_data.h"
#include <stdbool.h>
#include <stdlib.h>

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

struct Block {
    size_t count;
    Stmt** statements;
};

struct Stmt {
    StmtType type;
    int      line;
    union {
        struct {
            bool     modifiable;    // true = var, false = val
            char*    name;
            DataType type;          // TYPE_UNKNOWN pokud neuveden
            Expr*    value;
        } decl;
        Expr* expr;
        struct {
            char* name;
            Expr* value;
        } assign;
        Expr* return_value;    // NULL pokud neuveden
        struct {
            Expr*  cond;
            Block* then_block;
            Block* else_block;
        } if_stmt;
        struct {
            Expr*  cond;
            Block* do_block;
        } while_stmt;
    } data;
};

struct Func {
    int        line;
    bool       is_main;
    char*      name;
    FuncParam* params;
    unsigned   param_count;
    DataType   ret_type;    // TYPE_UNKNOWN pokud neuveden
    Block*     func_body;
};

struct Prog {
    Func** funcs;
    size_t count;
};

#endif
