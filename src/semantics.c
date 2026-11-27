#include "semantics.h"
#include "ast.h"
#include "builtins.h"
#include "scope_manager.h"
#include "symbol_data.h"
#include "symtable.h"
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    ScopeManager mgr;
    ASTProgram*  program;
    unsigned     next_scope_id;    // monotonni pocitac bloku ve funkci (1, 2, 3, ...)
    unsigned     cur_scope_id;
    DataType     cur_ret_type;     // navratova hodnota aktualni funkce
} SemContext;

static DataType analyze_expr(Expr* expr, SemContext* sem_context);
static bool     analyze_stmt(ASTStmt* stmt, SemContext* sem_context);
static bool     analyze_func(ASTFunc* func, SemContext* sem_context);
static bool     traverse_block(ASTBlock* block, SemContext* sem_context);

// funkce zkopiruje paramatry funkce z AST do struktury FuncParam, ktera se pouziva v symtable
static FuncParam* copy_func_params(ASTFunc* function) {
    FuncParam* params = malloc(sizeof(FuncParam) * function->param_count);
    if (!params) {
        return NULL;
    }

    // prekopiruji
    for (size_t i = 0; i < function->param_count; i++) {
        params[i].param_name = strdup(function->params[i].param_name);
        if (params[i].param_name == NULL) {
            exit(99);
        }

        params[i].param_type = function->params[i].param_type;
    }

    return params;
}

// postupne naplni symtable uzivatelskymi funkcemi z AST programu, pokud se jedna o redefinici funkce vrati false (to se
// potom resi ve vyssich vrstvach)
static bool fill_symtable_with_user_funcs(ASTFunc* function, Symtable* glob_symtable) {
    FuncAttrib func_attr = {
        .param_cnt   = function->param_count,
        .params      = function->param_count > 0 ? copy_func_params(function) : NULL,
        .return_type = function->ret_type,
        .is_builtin  = false,
    };

    if (!func_attr.params && function->param_count > 0) {
        exit(99);
    }

    // redefinice funkce v tabulce
    if (symtable_insert_func(glob_symtable, function->name, func_attr) == 0) {
        exit(4);                                                      // TODO: return_error
    }

    return true;
}

static bool analyze_stmt(ASTStmt* stmt, SemContext* sem_context) {    // NOLINT
    if (!stmt || !sem_context) {
        return false;
    }

    switch (stmt->type) {
    case STMT_ASSIGN: {
        SymbolData* sym_data = scope_get_symbol(&sem_context->mgr, stmt->data.assign.name);

        if (!sym_data || sym_data->symbol_type == TYPE_FUNC) {
            // pokus o prirazeni neexistuji promenne nebo zapis do funkce
            // TODO: error (3)
            exit(3);
        }

        if (sym_data->SymbolAttrib.var_attrib.modifiable == false) {
            // pokus o zapsani do val (nemodifiable) [parametry funkce nebo ciste vals]
            // TODO: error (7)
            exit(7);
        }

        DataType expr_type = analyze_expr(stmt->data.assign.value, sem_context);
        DataType stmt_type = sym_data->SymbolAttrib.var_attrib.data_type;
        if ((expr_type != stmt_type) && !(stmt_type == TYPE_DOUBLE && expr_type == TYPE_INT)) {
            exit(6);
            // error prirazeni jine hodnoty (6)
        }

        stmt->data.assign.scope_id = sym_data->SymbolAttrib.var_attrib.scope_id;

        return true;
    }

    case STMT_DECL: {
        // zjistime, zda pri deklaraci neni treba vyraz: x = x + 1
        DataType expr_type = analyze_expr(stmt->data.decl.value, sem_context);

        // neexistujijci dat. typ
        if (expr_type == TYPE_BOOL || expr_type == TYPE_UNKNOWN) {
            // TODO: error (6)
            exit(6);
        }

        // Data inffering (pretypovani / zjisteni vysledneho dat. typu)
        if (stmt->data.decl.type == TYPE_UNKNOWN) {
            stmt->data.decl.type = expr_type;
        } else {
            DataType decl_type = stmt->data.decl.type;
            if ((expr_type != decl_type) && !(decl_type == TYPE_DOUBLE && expr_type == TYPE_INT)) {
                // TODO: error (6)
                exit(6);
            }
        }

        // zapsani aktualniho id bloku AST uzlu
        stmt->data.decl.scope_id = sem_context->cur_scope_id;

        // sestaveni VarAttrib
        VarAttrib var_attribs = {.data_type  = stmt->data.decl.type,
                                 .defined    = true,
                                 .modifiable = stmt->data.decl.modifiable,
                                 .scope_id   = sem_context->cur_scope_id};

        bool res = scope_insert_var(&sem_context->mgr, stmt->data.decl.name, var_attribs);

        if (!res) {
            // TODO error(4) redefinice promenne
            exit(4);
        }

        return true;
    }

    case STMT_EXPR: {
        analyze_expr(stmt->data.expr, sem_context);

        return true;
    }

    case STMT_IF: {
        DataType cond_type = analyze_expr(stmt->data.if_stmt.cond, sem_context);

        if (cond_type != TYPE_BOOL) {
            // TODO: error(6)
            // nekompatibilni podminka if
            exit(6);
        }

        traverse_block(stmt->data.if_stmt.then_block, sem_context);

        if (stmt->data.if_stmt.else_block != NULL) {
            traverse_block(stmt->data.if_stmt.else_block, sem_context);
        }

        return true;
    }

    case STMT_WHILE: {
        DataType cond_type = analyze_expr(stmt->data.while_stmt.cond, sem_context);

        if (cond_type != TYPE_BOOL) {
            // TODO: error(6)
            // nekompatibilni podminka if
            exit(6);
        }

        traverse_block(stmt->data.while_stmt.do_block, sem_context);

        return true;
    }

    case STMT_RETURN: {
        if (sem_context->cur_ret_type == TYPE_UNKNOWN) {
            // TODO error(6)
            // volani return bez navratoveho dat. typu
            exit(6);
        }

        if (stmt->data.return_value == NULL) {
            if (sem_context->cur_ret_type != TYPE_UNIT) {
                // TODO error(6)
                // samostatny return neracejici Unit
                exit(6);
            }

            return true;
        }

        DataType expr_type = analyze_expr(stmt->data.return_value, sem_context);

        if (expr_type == TYPE_BOOL) {
            exit(6);
            // TODO: error(6)
        }

        if (sem_context->cur_ret_type == TYPE_UNIT) {
            return true;
        }

        DataType expected = sem_context->cur_ret_type;
        if ((expr_type != expected) && !(expected == TYPE_DOUBLE && expr_type == TYPE_INT)) {
            exit(6);
            // TODO: error(6)
        }

        return true;
    }
    }

    return false;
}

// projde strom rekurzivne a vyhodnoti semantiku
static DataType analyze_expr(Expr* expr, SemContext* sem_context) {    // NOLINT
    if (expr == NULL || sem_context == NULL) {
        exit(99);
    }

    // TODO: Implement expression evaluation logic
    switch (expr->expr_type) {
        // Pripady ruznych promennych

    // hodnota int stmt = _int
    case EXPR_INT:
        expr->data_type = TYPE_INT;
        return TYPE_INT;

    // hodnota double stmt = _double
    case EXPR_DOUBLE:
        expr->data_type = TYPE_DOUBLE;
        return TYPE_DOUBLE;

    // hodnota string stmt = _str
    case EXPR_STRING:
        expr->data_type = TYPE_STR;
        return TYPE_STR;

    // hodnota Unit (void)
    case EXPR_UNIT:
        expr->data_type = TYPE_UNIT;
        return TYPE_UNIT;

    // stmt = expr (prirazeni hodnoty)
    case EXPR_ID: {
        SymbolData* sym_data = scope_get_symbol(&sem_context->mgr, expr->data.id.name);

        // pokud nebyl nalezen symbol, jedna se o chybu 3 (pouziti nedefinovane promenne)
        if (!sym_data) {
            exit(3);
            // TODO: dodelat error handling
        }

        if (sym_data->symbol_type != TYPE_VAR) {
            exit(3);
            // TODO: dodelat error handling (id aint var)
        }

        if (!sym_data->SymbolAttrib.var_attrib.defined) {
            exit(3);
            // TODO: dodelat error handling (undefined var)
        }

        // vse ok => nastavime hodnoty pro codegen
        expr->data.id.scope_id = sym_data->SymbolAttrib.var_attrib.scope_id;
        expr->data_type        = sym_data->SymbolAttrib.var_attrib.data_type;

        return expr->data_type;
    }

    case EXPR_UNARY: {
        DataType operand_type = analyze_expr(expr->data.unary.operand, sem_context);

        if (expr->data.unary.operator== OP_NEG) {
            if (operand_type != TYPE_INT && operand_type != TYPE_DOUBLE) {
                exit(6);
                // TODO: error (negace lze provest pouze u int a double)
            }

            expr->data_type = operand_type;
            return operand_type;
        }

        exit(99);
    }

    // binarni operatory (+ - * / == ...)
    case EXPR_BINARY: {
        DataType left_type  = analyze_expr(expr->data.binary.left, sem_context);
        DataType right_type = analyze_expr(expr->data.binary.right, sem_context);

        Op operator= expr->data.binary.operator;

        if (operator== OP_PLUS || operator== OP_MINUS || operator== OP_MUL || operator== OP_DIV) {
            // case konkatenace stringu
            if (left_type == TYPE_STR && operator== OP_PLUS && right_type == TYPE_STR) {
                expr->data_type = TYPE_STR;
                return TYPE_STR;
            }

            // case jedna ze stran je double, druha int
            if ((left_type == TYPE_DOUBLE || left_type == TYPE_INT) &&
                (right_type == TYPE_INT || right_type == TYPE_DOUBLE)) {
                DataType result_type = (left_type == TYPE_DOUBLE || right_type == TYPE_DOUBLE) ? TYPE_DOUBLE : TYPE_INT;

                expr->data_type = result_type;
                return result_type;
            }

            exit(6);
            // TODO: error (operace + - * / lze provest pouze u int, double a string (pro +)) (6)
        }

        if (operator== OP_LT || operator== OP_LE || operator== OP_GT || operator== OP_GE) {
            // porovnani dvou ciesel (popripade je provedena implicitnikonverze int -> double)
            if ((left_type == TYPE_INT || left_type == TYPE_DOUBLE) &&
                (right_type == TYPE_INT || right_type == TYPE_DOUBLE)) {
                expr->data_type = TYPE_BOOL;    // porovnani vraci bool (0 nebo 1)
                return TYPE_BOOL;
            }

            // lexikograficke porovnani stringu
            if (left_type == TYPE_STR && right_type == TYPE_STR) {
                expr->data_type = TYPE_BOOL;    // porovnani vraci bool (0 nebo 1)
                return TYPE_BOOL;
            }

            exit(6);
            // TODO: error (operace porovnani lze provest pouze u stejnych typu) (6)
        }

        if (operator== OP_EQ || operator== OP_NEQ) {
            // porovnani dvou ciesel (popripade je provedena implicitnikonverze int -> double)
            if ((left_type == TYPE_INT || left_type == TYPE_DOUBLE) &&
                (right_type == TYPE_INT || right_type == TYPE_DOUBLE)) {
                expr->data_type = TYPE_BOOL;    // porovnani vraci bool (0 nebo 1)
                return TYPE_BOOL;
            }

            // porovnani stejnych typu
            if (left_type == right_type && left_type != TYPE_BOOL && left_type != TYPE_UNKNOWN) {
                expr->data_type = TYPE_BOOL;    // porovnani vraci bool (0 nebo 1)
                return TYPE_BOOL;
            }

            exit(6);
            // TODO: error (operace porovnani lze provest pouze u stejnych typu) (6)
        }

        return TYPE_UNIT;
    }

    case EXPR_FUNC: {
        SymbolData* sym_data = symtable_search(sem_context->mgr.global_table, expr->data.func.name);

        if (!sym_data || sym_data->symbol_type != TYPE_FUNC) {
            exit(3);
            // TODO: error volani nedefinovane funkce (3)
        }

        FuncAttrib* func_attr = &sym_data->SymbolAttrib.func_attrib;

        if (func_attr->return_type == TYPE_UNKNOWN) {
            ASTFunc* target_func = NULL;
            for (size_t i = 0; i < sem_context->program->count; i++) {
                if (strcmp(sem_context->program->funcs[i]->name, expr->data.func.name) == 0) {
                    target_func = sem_context->program->funcs[i];
                    break;
                }
            }

            if (!target_func) {
                exit(99);
            }

            analyze_func(target_func, sem_context);
        }

        if (expr->data.func.argc != func_attr->param_cnt) {
            exit(5);
            // TODO: error spatny pocet parametru (5)
        }

        for (size_t i = 0; i < expr->data.func.argc; i++) {
            DataType arg_type   = analyze_expr(expr->data.func.args[i], sem_context);
            DataType param_type = func_attr->params[i].param_type;

            bool res = (arg_type == param_type) || (param_type == TYPE_DOUBLE && arg_type == TYPE_INT) ||
                       (param_type == TYPE_ANY && arg_type != TYPE_BOOL && arg_type != TYPE_UNKNOWN);

            if (!res) {
                exit(5);
                // TODO: error spatny typ parametru (5)
            }
        }

        expr->data_type = func_attr->return_type;
        return func_attr->return_type;
    }
    }

    exit(99);
}

static bool traverse_block(ASTBlock* block, SemContext* sem_context) {
    if (!block || !sem_context) {
        return false;
    }

    unsigned parent_scope_id  = sem_context->cur_scope_id;
    sem_context->cur_scope_id = sem_context->next_scope_id++;
    scope_enter(&sem_context->mgr);

    // vyhodnoceni jednotlivych statementu v bloku
    for (size_t i = 0; i < block->count; i++) {
        if (!analyze_stmt(block->statements[i], sem_context)) {
            scope_exit(&sem_context->mgr);
            sem_context->cur_scope_id = parent_scope_id;
            return false;
        }
    }

    scope_exit(&sem_context->mgr);
    sem_context->cur_scope_id = parent_scope_id;
    return true;
}

static bool block_end_with_return(ASTBlock* block) {
    if (!block || block->count == 0) {
        return false;
    }

    ASTStmt* last_stmt = block->statements[block->count - 1];

    if (last_stmt->type == STMT_RETURN) {
        return true;
    }

    if (last_stmt->type == STMT_IF) {
        if (!last_stmt->data.if_stmt.else_block) {
            return false;
        }

        return block_end_with_return(last_stmt->data.if_stmt.then_block) &&
               block_end_with_return(last_stmt->data.if_stmt.else_block);
    }

    return false;
}

static DataType get_block_result_datatype(ASTBlock* block, DataType expected_ret_type) {
    if (!block || block->count == 0) {
        return TYPE_UNIT;
    }

    ASTStmt* last_stmt = block->statements[block->count - 1];

    switch (last_stmt->type) {
    case STMT_RETURN:
        return expected_ret_type;

    case STMT_EXPR:
        return last_stmt->data.expr->data_type;

    case STMT_DECL:
    case STMT_ASSIGN:
    case STMT_WHILE:
        return TYPE_UNIT;

    case STMT_IF: {
        if (expected_ret_type == TYPE_UNIT) {
            return expected_ret_type;
        }

        if (last_stmt->data.if_stmt.else_block != NULL && block_end_with_return(last_stmt->data.if_stmt.then_block) &&
            block_end_with_return(last_stmt->data.if_stmt.else_block)) {
            return expected_ret_type;
        }

        if (expected_ret_type == TYPE_UNKNOWN) {
            DataType then_t = get_block_result_datatype(last_stmt->data.if_stmt.then_block, TYPE_UNKNOWN);
            DataType else_t = last_stmt->data.if_stmt.else_block
                                  ? get_block_result_datatype(last_stmt->data.if_stmt.else_block, TYPE_UNKNOWN)
                                  : TYPE_UNIT;

            if (then_t == TYPE_UNIT && else_t == TYPE_UNIT) {
                return TYPE_UNIT;
            }
        }

        exit(6);
    }
    }

    return TYPE_UNIT;
}

static bool analyze_func(ASTFunc* func, SemContext* sem_context) {
    if (!func || !sem_context) {
        // TODO err 99

        exit(99);
    }

    if (func->ret_type == TYPE_UNKNOWN && func->is_analyzing) {
        exit(6);    // rekurze bez navratoveho typu
    }

    DataType prev_ret_type      = sem_context->cur_ret_type;
    unsigned prev_next_scope_id = sem_context->next_scope_id;
    unsigned prev_cur_scope_id  = sem_context->cur_scope_id;
    Scope*   prev_scope_top     = sem_context->mgr.top;

    func->is_analyzing         = true;
    sem_context->mgr.top       = NULL;
    sem_context->cur_ret_type  = func->ret_type;
    sem_context->next_scope_id = 1;
    sem_context->cur_scope_id  = sem_context->next_scope_id++;
    scope_enter(&sem_context->mgr);

    for (size_t i = 0; i < func->param_count; i++) {
        VarAttrib parameter_attribs = {.data_type  = func->params[i].param_type,
                                       .defined    = true,
                                       .modifiable = false,
                                       .scope_id   = sem_context->cur_scope_id};

        if (!scope_insert_var(&sem_context->mgr, func->params[i].param_name, parameter_attribs)) {
            scope_exit(&sem_context->mgr);
            // TODO: error(4)
            exit(4);
        }
    }

    // naplnit lokalni scope funkcemi

    // rekurzivne se projde bloky
    // prvne se zacne normalne bez funkce a v pripade zanoreni se vola rekurzivne traverse_block()
    // je to udelano takhle z duvodu problemu s double scope, takze prvni scope se provede zde, dalsi resp. v dalsich
    // traverse_block() funkcich
    if (func->func_body) {
        for (size_t i = 0; i < func->func_body->count; i++) {
            if (!analyze_stmt(func->func_body->statements[i], sem_context)) {
                scope_exit(&sem_context->mgr);
                return false;
            }
        }
    }

    // kontrola a odvozeni navratoveho typu
    DataType body_type = get_block_result_datatype(func->func_body, func->ret_type);

    if (func->ret_type == TYPE_UNKNOWN) {
        if (body_type == TYPE_BOOL || body_type == TYPE_UNKNOWN) {
            exit(6);
        }

        // pokud je vlaidni hodnota, nastavim funkci navratovou hodnotu, kterou jsme nove odvodili
        func->ret_type = body_type;

        SymbolData* func_sym = symtable_search(sem_context->mgr.global_table, func->name);
        if (func_sym && func_sym->symbol_type == TYPE_FUNC) {
            func_sym->SymbolAttrib.func_attrib.return_type = body_type;
        }
    } else if (func->ret_type != TYPE_UNIT) {
        // funkce s explicitnim navratovym typem
        if (!block_end_with_return(func->func_body)) {
            bool compatible = (body_type == func->ret_type) || (func->ret_type == TYPE_DOUBLE && body_type == TYPE_INT);

            if (!compatible) {
                exit(6);
            }
        }
    }

    scope_exit(&sem_context->mgr);
    func->is_analyzing         = false;
    sem_context->cur_ret_type  = prev_ret_type;
    sem_context->next_scope_id = prev_next_scope_id;
    sem_context->cur_scope_id  = prev_cur_scope_id;
    sem_context->mgr.top       = prev_scope_top;
    return true;
}
bool semantics_analyze(ASTProgram* program) {    // NOLINT
    if (!program) {
        exit(99);
    }

    SemContext sem_context = {0};
    sem_context.program    = program;

    if (!scope_manager_init(&sem_context.mgr)) {
        exit(99);
    }

    size_t main_count = 0;
    // funkce naplni glob_symtable definicemi uzivatelskych funkci

    if (!builtins_fill_symtable(sem_context.mgr.global_table)) {
        return false;
    }

    for (size_t i = 0; i < program->count; i++) {
        ASTFunc* f = program->funcs[i];

        if (f->is_main) {
            main_count++;
            if (main_count > 1) {
                exit(4);
            }    // TODO; error 4 vice @main
            if (f->param_count > 0) {
                exit(5);
            }    // TODO: error 5 vice parametru main
            if (f->ret_type != TYPE_UNIT) {
                exit(6);
            }    // TODO: error 6, chybna navratova funkce main}
        }

        fill_symtable_with_user_funcs(f, sem_context.mgr.global_table);
    }

    if (main_count == 0) {
        exit(3);
    }

    // projdou se jednotlive tela funkci
    for (size_t i = 0; i < program->count; i++) {
        if (!analyze_func(program->funcs[i], &sem_context)) {
            return false;
        }
    }

    scope_manager_destroy(&sem_context.mgr);

    return true;
}
