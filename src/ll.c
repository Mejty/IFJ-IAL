#include "../include/ll.h"
#include "../include/psa.h"
#include "../include/token.h"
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
    if (p->cur.type == TOK_COLON) {    // pravidlo 33
        parser_advance(p);
        return parse_type(p);
    }
    return TYPE_UNKNOWN;               // pravidlo 34
}

static void parse_prolog(Parser* p) {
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
        char* name = strdup(p->cur.value.string_value);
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

        if (p->cur.type != TOK_COMMA) {
            break;
        }
        parser_advance(p);
        if (p->cur.type == TOK_RPAREN) {
            break;
        }
    }
    return params;
}

static Func* parse_func_decl(Parser* p) {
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

    Block* body = NULL;
    if (p->cur.type == TOK_EOL) {    // viceradkove telo funkce
        // parse_block
    } else {    // jednoradkove telo funkce
        int   line = p->cur.line_num;
        Expr* expr = psa_parse_expr(p);
        expect(p, TOK_EOL, "Expected EOL after on line function");
        Stmt** stmt = (Stmt**)malloc(sizeof(Stmt*));
        if (stmt == NULL) {
            expr_free(expr);
            parser_free(p);
            free(name);
            exit(99);
        }
        stmt[0] = stmt_new_expr(expr, line);
        if (stmt[0] == NULL) {
            free((void*)stmt);
            expr_free(expr);
            parser_free(p);
            free(name);
            exit(99);
        }

        body = block_new(1, stmt);
        if (body == NULL) {
            stmt_free(stmt[0]);
            free((void*)stmt);
            parser_free(p);
            free(name);
            exit(99);
        }
    }

    Func* func = func_new(is_main, name, params, param_count, ret_type, body, line);
    free(name);
    if (func == NULL) {
        parser_free(p);
        exit(99);
    }

    return func;
}

Prog* parse_program(Parser* p) {
    parse_prolog(p);

    Func** funcs = NULL;
    size_t count = 0;
    size_t cap   = 0;
    while (p->cur.type == TOK_MAIN || p->cur.type == TOK_KW_DEF) {
        if (count == cap) {
            size_t new_cap = (cap == 0) ? 4 : cap * 2;
            Func** tmp     = (Func**)realloc((void*)funcs, sizeof(Func*) * new_cap);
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
    Prog* prog = prog_new(funcs, count);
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
