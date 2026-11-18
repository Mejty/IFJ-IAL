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

static Stmt* stmt_alloc(StmtType type, int line) {
    Stmt* stmt = (Stmt*)calloc(1, sizeof(Stmt));
    if (stmt == NULL) {
        return NULL;
    }
    stmt->line = line;
    stmt->type = type;
    return stmt;
}

Stmt* stmt_new_decl(bool modifiable, const char* name, DataType type, Expr* value, int line) {
    Stmt* stmt = stmt_alloc(STMT_DECL, line);
    if (stmt == NULL) {
        return NULL;
    }
    stmt->data.decl.name = strdup(name);
    if (stmt->data.decl.name == NULL) {
        free(stmt);
        return NULL;
    }
    stmt->data.decl.modifiable = modifiable;
    stmt->data.decl.type       = type;
    stmt->data.decl.value      = value;
    return stmt;
}

Stmt* stmt_new_expr(Expr* value, int line) {
    Stmt* stmt = stmt_alloc(STMT_EXPR, line);
    if (stmt == NULL) {
        return NULL;
    }
    stmt->data.expr = value;
    return stmt;
}

Stmt* stmt_new_assign(const char* name, Expr* value, int line) {
    Stmt* stmt = stmt_alloc(STMT_ASSIGN, line);
    if (stmt == NULL) {
        return NULL;
    }
    stmt->data.assign.name = strdup(name);
    if (stmt->data.assign.name == NULL) {
        free(stmt);
        return NULL;
    }
    stmt->data.assign.value = value;
    return stmt;
}

Stmt* stmt_new_return_value(Expr* value, int line) {
    Stmt* stmt = stmt_alloc(STMT_RETURN, line);
    if (stmt == NULL) {
        return NULL;
    }
    stmt->data.return_value = value;
    return stmt;
}

Stmt* stmt_new_if(Expr* cond, Block* then_block, Block* else_block, int line) {
    Stmt* stmt = stmt_alloc(STMT_IF, line);
    if (stmt == NULL) {
        return NULL;
    }
    stmt->data.if_stmt.cond       = cond;
    stmt->data.if_stmt.then_block = then_block;
    stmt->data.if_stmt.else_block = else_block;
    return stmt;
}

Stmt* stmt_new_while(Expr* cond, Block* do_block, int line) {
    Stmt* stmt = stmt_alloc(STMT_WHILE, line);
    if (stmt == NULL) {
        return NULL;
    }
    stmt->data.while_stmt.cond     = cond;
    stmt->data.while_stmt.do_block = do_block;
    return stmt;
}

void stmt_free(Stmt* stmt) {
    if (stmt == NULL) {
        return;
    }
    switch (stmt->type) {
    case STMT_DECL:
        free(stmt->data.decl.name);
        expr_free(stmt->data.decl.value);
        break;
    case STMT_EXPR:
        expr_free(stmt->data.expr);
        break;
    case STMT_ASSIGN:
        free(stmt->data.assign.name);
        expr_free(stmt->data.assign.value);
        break;
    case STMT_RETURN:
        expr_free(stmt->data.return_value);
        break;
    case STMT_IF:
        expr_free(stmt->data.if_stmt.cond);
        block_free(stmt->data.if_stmt.else_block);
        block_free(stmt->data.if_stmt.then_block);
        break;
    case STMT_WHILE:
        expr_free(stmt->data.while_stmt.cond);
        block_free(stmt->data.while_stmt.do_block);
        break;
    default:
        break;
    }
    free(stmt);
}

Block* block_new(size_t count, Stmt** statements) {
    Block* tmp = (Block*)malloc(sizeof(Block));
    if (tmp == NULL) {
        return NULL;
    }
    Block* b      = tmp;
    b->count      = count;
    b->statements = statements;
    return b;
}

void block_free(Block* block) {
    if (block == NULL) {
        return;
    }
    for (size_t i = 0; i < block->count; i++) {
        stmt_free(block->statements[i]);
    }
    free(block->statements);
    free(block);
}

Func* func_new(bool is_main, char* name, FuncParam* params, unsigned param_count, DataType ret_type, Block* func_body,
               int line) {
    Func* tmp = (Func*)malloc(sizeof(Func));
    if (tmp == NULL) {
        return NULL;
    }
    Func* f    = tmp;
    f->is_main = is_main;
    f->name    = strdup(name);
    if (f->name == NULL) {
        free(f);
        return NULL;
    }
    f->params      = params;
    f->param_count = param_count;
    f->ret_type    = ret_type;
    f->func_body   = func_body;
    f->line        = line;
    return f;
}

void func_free(Func* func) {
    if (func == NULL) {
        return;
    }
    free(func->name);
    for (size_t i = 0; i < func->param_count; i++) {
        free(func->params[i].param_name);
    }
    free(func->params);
    block_free(func->func_body);
    free(func);
}

Prog* prog_new(Func** funcs, size_t count) {
    Prog* tmp = (Prog*)malloc(sizeof(Prog));
    if (tmp == NULL) {
        return NULL;
    }
    Prog* p  = tmp;
    p->count = count;
    p->funcs = funcs;
    return p;
}

void prog_free(Prog* prog) {
    if (prog == NULL) {
        return;
    }
    for (size_t i = 0; i < prog->count; i++) {
        func_free(prog->funcs[i]);
    }
    free(prog->funcs);
    free(prog);
}
