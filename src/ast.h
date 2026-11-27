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
    ExprType expr_type;
    int      line;
    DataType data_type;

    union {
        long long int_value;    // long long kvuli 64 bit hondote v IFJcode26
        double    double_value;
        char*     string_value;

        struct {
            char*    name;
            unsigned scope_id;
        } id;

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

typedef enum {
    STMT_DECL,      // deklarace (val nebo var)
    STMT_EXPR,      // vyraz parsovany pomoci psa
    STMT_ASSIGN,    // id = expr
    STMT_RETURN,
    STMT_IF,
    STMT_WHILE
} StmtType;

typedef struct Stmt ASTStmt;

typedef struct {
    size_t    count;
    ASTStmt** statements;
} ASTBlock;

struct Stmt {
    StmtType type;
    int      line;
    union {
        struct {
            bool     modifiable;    // true = var, false = val
            char*    name;
            DataType type;          // TYPE_UNKNOWN pokud neuveden
            Expr*    value;
            unsigned scope_id;      // hodnota scopu pro ucely shadowingu
        } decl;

        struct {
            char*    name;
            Expr*    value;
            unsigned scope_id;      // hodnota scopu pro ucely shadowingu
        } assign;

        struct {
            Expr*     cond;
            ASTBlock* then_block;
            ASTBlock* else_block;
        } if_stmt;

        struct {
            Expr*     cond;
            ASTBlock* do_block;
        } while_stmt;

        Expr* expr;
        Expr* return_value;    // NULL pokud neuveden
    } data;
};

typedef struct {
    int        line;
    bool       is_main;
    bool       is_analyzing;    // je tato funkce uz analyzovana (rekurze)
    char*      name;
    FuncParam* params;
    unsigned   param_count;
    DataType   ret_type;        // TYPE_UNKNOWN pokud neuveden
    ASTBlock*  func_body;
} ASTFunc;

typedef struct {
    ASTFunc** funcs;
    size_t    count;
} ASTProgram;

Expr* expr_new_int(long long value, int line);
Expr* expr_new_double(double value, int line);
Expr* expr_new_string(const char* value, int line);
Expr* expr_new_unit(int line);
Expr* expr_new_id(const char* value, int line);
Expr* expr_new_unary(Op operator, Expr * operand, int line);
Expr* expr_new_binary(Expr* left, Op operator, Expr * right, int line);
Expr* expr_new_func(const char* name, Expr** args, size_t argc, int line);
void  expr_free(Expr* expr);

ASTStmt*    stmt_new_decl(bool modifiable, const char* name, DataType type, Expr* value, int line);
ASTStmt*    stmt_new_expr(Expr* value, int line);
ASTStmt*    stmt_new_assign(const char* name, Expr* value, int line);
ASTStmt*    stmt_new_return_value(Expr* value, int line);
ASTStmt*    stmt_new_if(Expr* cond, ASTBlock* then_block, ASTBlock* else_block, int line);
ASTStmt*    stmt_new_while(Expr* cond, ASTBlock* do_block, int line);
void        stmt_free(ASTStmt* stmt);
ASTBlock*   block_new(size_t count, ASTStmt** statements);
void        block_free(ASTBlock* block);
ASTFunc*    func_new(bool is_main, char* name, FuncParam* params, unsigned param_count, DataType ret_type,
                     ASTBlock* func_body, int line);
void        func_free(ASTFunc* func);
ASTProgram* prog_new(ASTFunc** funcs, size_t count);
void        prog_free(ASTProgram* prog);

#endif
