#include "../include/ll.h"
#include "../include/psa.h"
#include "../include/token.h"
#include "ll_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static _Noreturn void err_out(int line, const char* mess) {
    (void)fprintf(stderr, "line: %d %s\n", line, mess);
    exit(2);
}

static _Noreturn void syntax_err(Parser* p, const char* mess) {
    int line = p->cur.line_num;
    parser_free(p);
    err_out(line, mess);
}

static void expect(Parser* p, TokenType type, const char* mess) {
    if (p->cur.type != type) {
        syntax_err(p, mess);
    }
    parser_advance(p);
}

static DataType parse_type(Parser* p) {    // pravidla 39 az 42
    switch (p->cur.type) {
    case TOK_KW_INT:
        parser_advance(p);
        return TYPE_INT;
    case TOK_KW_DOUBLE:
        parser_advance(p);
        return TYPE_DOUBLE;
    case TOK_KW_STRING:
        parser_advance(p);
        return TYPE_STR;
    case TOK_KW_UNIT:
        parser_advance(p);
        return TYPE_UNIT;
    default:
        syntax_err(p, "Not valid type");
    }
}

static DataType parse_opt_type(Parser* p) {
    if (p->cur.type == TOK_COLON) {      // pravidlo 33
        parser_advance(p);
        return parse_type(p);
    }
    return TYPE_UNKNOWN;                 // pravidlo 34
}

static void parse_prolog(Parser* p) {    // pravidlo 2
    expect(p, TOK_KW_IMPORT, "Expected import");
    if (p->cur.type == TOK_ID) {
        if (strcmp(p->cur.value.string_value, "ifj26") != 0) {
            syntax_err(p, "Expected import ifj26");
        }
        parser_advance(p);
    } else {
        syntax_err(p, "Expected import ifj26");
    }
    expect(p, TOK_DOT, "Expected import ifj26.");
    expect(p, TOK_MUL, "Expected import ifj26.*");
    expect(p, TOK_EOL, "Expected import ifj26.*\\n");
}

static FuncParam* parse_params(Parser* p, unsigned* count) {
    FuncParam* params = NULL;
    unsigned   cap    = 0;
    if (p->cur.type == TOK_RPAREN) {    // bez parametru
        return NULL;
    }

    while (true) {
        if (p->cur.type != TOK_ID) {
            for (size_t i = 0; i < *count; i++) {
                free(params[i].param_name);
            }
            free(params);
            syntax_err(p, "Expected parameter name");
        }
        char* name = strdup(p->cur.value.string_value);    // pravidlo 10
        if (name == NULL) {
            parser_free(p);
            exit(99);
        }
        parser_advance(p);
        expect(p, TOK_COLON, "Expected : after parameter name");
        DataType type = parse_type(p);

        if (*count == cap) {
            unsigned   new_cap = (cap == 0) ? 4 : cap * 2;
            FuncParam* tmp     = (FuncParam*)realloc(params, sizeof(FuncParam) * new_cap);
            if (tmp == NULL) {
                free(name);
                for (size_t i = 0; i < *count; i++) {
                    free(params[i].param_name);
                }
                free(params);
                parser_free(p);
                exit(99);
            }
            params = tmp;
            cap    = new_cap;
        }
        params[*count].param_name = name;
        params[*count].param_type = type;
        *count                    = *count + 1;

        if (p->cur.type != TOK_COMMA) {     // pravidlo 12
            break;
        }
        parser_advance(p);
        if (p->cur.type == TOK_RPAREN) {    // konec parametru
            break;
        }
    }
    return params;
}

static void stmt_list_add(Parser* p, StmtList* list, ASTStmt* stmt) {
    if (list->cap == list->count) {
        size_t    new_cap = (list->cap == 0) ? 4 : list->cap * 2;
        ASTStmt** tmp     = (ASTStmt**)realloc((void*)list->items, sizeof(ASTStmt*) * new_cap);
        if (tmp == NULL) {
            stmt_free(stmt);
            parser_free(p);
            exit(99);
        }
        list->items = tmp;
        list->cap   = new_cap;
    }
    list->items[list->count++] = stmt;
}

static ASTStmt* parse_expr_stmt(Parser* p, int line) {
    Expr*    e = psa_parse_expr(p);
    ASTStmt* s = stmt_new_expr(e, line);
    if (s == NULL) {
        expr_free(e);
        parser_free(p);
        exit(99);
    }
    return s;
}

static ASTStmt* parse_simple_st(Parser* p) {
    int line = p->cur.line_num;

    if (p->cur.type == TOK_KW_VAR || p->cur.type == TOK_KW_VAL) {    // pravidla 22, 23
        bool modifiable = false;
        if (p->cur.type == TOK_KW_VAR) {
            modifiable = true;
        }
        parser_advance(p);

        if (p->cur.type != TOK_ID) {
            syntax_err(p, "Expected variable name");
        }
        char* name = strdup(p->cur.value.string_value);
        if (name == NULL) {
            parser_free(p);
            exit(99);
        }
        parser_advance(p);

        DataType type = parse_opt_type(p);
        expect(p, TOK_ASSIGN, "Expected = before expression");
        Expr*    e = psa_parse_expr(p);
        ASTStmt* s = stmt_new_decl(modifiable, name, type, e, line);
        free(name);
        if (s == NULL) {
            expr_free(e);
            parser_free(p);
            exit(99);
        }
        return s;
    }

    if (p->cur.type == TOK_KW_RETURN) {    // pravidlo 26
        parser_advance(p);
        ASTStmt* s;
        if (p->cur.type == TOK_SEMICOLON || p->cur.type == TOK_EOL) {
            s = stmt_new_return_value(NULL, line);
            if (s == NULL) {
                parser_free(p);
                exit(99);
            }
        } else {
            Expr* e = psa_parse_expr(p);
            s       = stmt_new_return_value(e, line);
            if (s == NULL) {
                expr_free(e);
                parser_free(p);
                exit(99);
            }
        }
        return s;
    }

    if (p->cur.type == TOK_ID) {                     // pravidla 24 nebo 25
        if (parser_peek(p)->type == TOK_ASSIGN) {    // pravidlo 25
            char* name = strdup(p->cur.value.string_value);
            if (name == NULL) {
                parser_free(p);
                exit(99);
            }

            parser_advance(p);    // za id
            parser_advance(p);    // za =

            Expr*    e = psa_parse_expr(p);
            ASTStmt* s = stmt_new_assign(name, e, line);
            free(name);
            if (s == NULL) {
                expr_free(e);
                parser_free(p);
                exit(99);
            }
            return s;
        }

        // pravidlo 24
        return parse_expr_stmt(p, line);
    }

    if (p->cur.type == TOK_LPAREN || p->cur.type == TOK_INT || p->cur.type == TOK_DOUBLE || p->cur.type == TOK_STRING ||
        p->cur.type == TOK_MINUS) {
        return parse_expr_stmt(p, line);
    }
    syntax_err(p, "Not valid simple statement");
}

static ASTBlock* parse_block(Parser* p);

static ASTBlock* parse_comp_body(Parser* p) {
    expect(p, TOK_EOL, "Expected EOL before complex body");
    return parse_block(p);
}

static ASTStmt* parse_complex_st(Parser* p) {
    int line = p->cur.line_num;
    if (p->cur.type == TOK_KW_WHILE) {    // pravidlo 27
        parser_advance(p);
        Expr* cond = psa_parse_expr(p);
        expect(p, TOK_KW_DO, "Expected do after condition");
        ASTBlock* do_block = parse_comp_body(p);
        ASTStmt*  s        = stmt_new_while(cond, do_block, line);
        if (s == NULL) {
            block_free(do_block);
            expr_free(cond);
            parser_free(p);
            exit(99);
        }
        return s;
    }

    if (p->cur.type == TOK_KW_IF) {                   // pravidlo 28
        parser_advance(p);
        Expr* cond = psa_parse_expr(p);
        expect(p, TOK_KW_THEN, "Expected then after condition");
        ASTBlock* then_block = parse_comp_body(p);    // ma osetreni dedentu
        expect(p, TOK_KW_ELSE, "Expected else after dedent of then block");
        ASTBlock* else_block = parse_comp_body(p);
        ASTStmt*  s          = stmt_new_if(cond, then_block, else_block, line);
        if (s == NULL) {
            block_free(then_block);
            block_free(else_block);
            expr_free(cond);
            parser_free(p);
            exit(99);
        }
        return s;
    }

    syntax_err(p, "Expected while or if");                            // nemelo by nastat
}

static void parse_line(Parser* p, StmtList* list) {
    if (p->cur.type == TOK_KW_WHILE || p->cur.type == TOK_KW_IF) {    // pravidlo 19
        stmt_list_add(p, list, parse_complex_st(p));
        return;
    }

    stmt_list_add(p, list, parse_simple_st(p));                       // pravidlo 18
    while (p->cur.type == TOK_SEMICOLON) {                            // pravidlo 20
        parser_advance(p);
        stmt_list_add(p, list, parse_simple_st(p));
    }

    expect(p, TOK_EOL, "Expected EOL after statement/statements");
}

static ASTBlock* parse_block(Parser* p) {
    expect(p, TOK_INDENT, "Expected indented block");
    StmtList list = {NULL, 0, 0};

    parse_line(p, &list);                  // pravidlo 15

    while (p->cur.type != TOK_DEDENT) {    // pravidlo 17
        if (p->cur.type == TOK_EOF) {
            syntax_err(p, "Unexpected EOF inside block");
        }
        parse_line(p, &list);              // pravidlo 16
    }
    expect(p, TOK_DEDENT, "Expected dedent after block");

    ASTBlock* block = block_new(list.count, list.items);
    if (block == NULL) {
        for (size_t i = 0; i < list.count; i++) {
            stmt_free(list.items[i]);
        }
        free((void*)list.items);
        parser_free(p);
        exit(99);
    }
    return block;
}

static ASTFunc* parse_func_decl(Parser* p) {
    bool is_main = false;
    int  line    = p->cur.line_num;
    if (p->cur.type == TOK_MAIN) {                    // nepovinny @main
        is_main = true;
        parser_advance(p);
        if (p->cur.type == TOK_EOL) {                 // muze za nim byt EOL
            parser_advance(p);
        }
    }

    expect(p, TOK_KW_DEF, "Expected def keyword");    // def

    if (p->cur.type != TOK_ID) {
        syntax_err(p, "Expected function name after def");
    }
    char* name = strdup(p->cur.value.string_value);
    if (name == NULL) {
        parser_free(p);
        exit(99);
    }
    parser_advance(p);    // skip za nazev

    expect(p, TOK_LPAREN, "Expected ( after function name");
    unsigned   param_count = 0;
    FuncParam* params      = parse_params(p, &param_count);
    expect(p, TOK_RPAREN, "Expected ) after params");

    DataType ret_type = parse_opt_type(p);

    expect(p, TOK_ASSIGN, "Expected = before function body");

    ASTBlock* body = NULL;
    if (p->cur.type == TOK_EOL) {    // viceradkove telo funkce
        parser_advance(p);
        body = parse_block(p);
    } else {                         // jednoradkove telo funkce
        int   body_line = p->cur.line_num;
        Expr* expr      = psa_parse_expr(p);
        expect(p, TOK_EOL, "Expected EOL after on line function");

        ASTStmt* stmt = stmt_new_expr(expr, body_line);
        if (stmt == NULL) {
            free(name);
            expr_free(expr);
            parser_free(p);
            exit(99);
        }

        StmtList list = {NULL, 0, 0};
        stmt_list_add(p, &list, stmt);

        body = block_new(list.count, list.items);
        if (body == NULL) {
            stmt_free(stmt);
            free((void*)list.items);
            parser_free(p);
            free(name);
            exit(99);
        }
    }

    ASTFunc* func = func_new(is_main, name, params, param_count, ret_type, body, line);
    free(name);
    if (func == NULL) {
        parser_free(p);
        exit(99);
    }

    return func;
}

ASTProgram* parse_program(Parser* p) {
    parse_prolog(p);

    ASTFunc** funcs = NULL;
    size_t    count = 0;
    size_t    cap   = 0;
    while (p->cur.type == TOK_MAIN || p->cur.type == TOK_KW_DEF) {
        if (count == cap) {
            size_t    new_cap = (cap == 0) ? 4 : cap * 2;
            ASTFunc** tmp     = (ASTFunc**)realloc((void*)funcs, sizeof(ASTFunc*) * new_cap);
            if (tmp == NULL) {
                for (size_t i = 0; i < count; i++) {
                    func_free(funcs[i]);
                }
                free((void*)funcs);
                parser_free(p);
                exit(99);
            }
            funcs = tmp;
            cap   = new_cap;
        }
        funcs[count++] = parse_func_decl(p);
    }
    expect(p, TOK_EOF, "Expected EOF");
    ASTProgram* prog = prog_new(funcs, count);
    if (prog == NULL) {
        for (size_t i = 0; i < count; i++) {
            func_free(funcs[i]);
        }
        free((void*)funcs);
        parser_free(p);
        exit(99);
    }
    return prog;
}
