/*
-- kod vygenerovany AI
Prompt: napis testy pro parser (rekurzivni sestup) vcetne vyrazu ktere jsou reseny pomoci PSA. vyuzij knihovnu
criterion. vetsinu testu pis jako blackbox.
*/

#define _GNU_SOURCE
#include "test_helpers.h"
#include "ast.h"
#include "ll.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char* tn[]  = {"Int", "Double", "String", "Unit", "Bool", "?"};
static const char* opn[] = {"neg", "*", "/", "+", "-", "<", "<=", ">", ">=", "==", "!="};

static void d_expr(FILE* f, const Expr* e) {
    switch (e->expr_type) {
    case EXPR_INT:
        fprintf(f, "%lld", e->data.int_value);
        break;
    case EXPR_DOUBLE:
        fprintf(f, "%g", e->data.double_value);
        break;
    case EXPR_STRING:
        fprintf(f, "\"%s\"", e->data.string_value);
        break;
    case EXPR_UNIT:
        fputs("()", f);
        break;
    case EXPR_ID:
        fputs(e->data.string_value, f);
        break;
    case EXPR_UNARY: fprintf(f, "(%s ", opn[e->data.unary.operator]);
        d_expr(f, e->data.unary.operand);
        fputc(')', f);
        break;
    case EXPR_BINARY:
        fputc('(', f);
        d_expr(f, e->data.binary.left);
        fprintf(f, " %s ", opn[e->data.binary.operator]);
        d_expr(f, e->data.binary.right);
        fputc(')', f);
        break;
    case EXPR_FUNC:
        fprintf(f, "%s(", e->data.func.name);
        for (size_t i = 0; i < e->data.func.argc; i++) {
            if (i)
                fputs(", ", f);
            d_expr(f, e->data.func.args[i]);
        }
        fputc(')', f);
        break;
    }
}
static void d_block(FILE* f, const ASTBlock* b);
static void d_stmt(FILE* f, const ASTStmt* s) {
    switch (s->type) {
    case STMT_DECL:
        fprintf(f, "%s %s:%s = ", s->data.decl.modifiable ? "var" : "val", s->data.decl.name, tn[s->data.decl.type]);
        d_expr(f, s->data.decl.value);
        break;
    case STMT_EXPR:
        fputs("expr ", f);
        d_expr(f, s->data.expr);
        break;
    case STMT_ASSIGN:
        fprintf(f, "%s := ", s->data.assign.name);
        d_expr(f, s->data.assign.value);
        break;
    case STMT_RETURN:
        fputs("return", f);
        if (s->data.return_value) {
            fputc(' ', f);
            d_expr(f, s->data.return_value);
        }
        break;
    case STMT_IF:
        fputs("if ", f);
        d_expr(f, s->data.if_stmt.cond);
        fputs(" {", f);
        d_block(f, s->data.if_stmt.then_block);
        fputs("} else {", f);
        d_block(f, s->data.if_stmt.else_block);
        fputc('}', f);
        break;
    case STMT_WHILE:
        fputs("while ", f);
        d_expr(f, s->data.while_stmt.cond);
        fputs(" {", f);
        d_block(f, s->data.while_stmt.do_block);
        fputc('}', f);
        break;
    }
}
static void d_block(FILE* f, const ASTBlock* b) {
    for (size_t i = 0; i < b->count; i++) {
        if (i)
            fputs("; ", f);
        d_stmt(f, b->statements[i]);
    }
}
char* dump_prog(ASTProgram* p) {
    char*  buf = NULL;
    size_t len = 0;
    FILE*  f   = open_memstream(&buf, &len);
    for (size_t i = 0; i < p->count; i++) {
        const ASTFunc* fn = p->funcs[i];
        if (i)
            fputs(" | ", f);
        fprintf(f, "%sdef %s(", fn->is_main ? "@main " : "", fn->name);
        for (unsigned k = 0; k < fn->param_count; k++)
            fprintf(f, "%s%s:%s", k ? ", " : "", fn->params[k].param_name, tn[fn->params[k].param_type]);
        fprintf(f, "):%s {", tn[fn->ret_type]);
        d_block(f, fn->func_body);
        fputc('}', f);
    }
    fclose(f);
    return buf;
}
ASTProgram* parse_full_prog(const char* src) {
    lex_reset(src);
    Parser p;
    parser_init(&p, NULL);
    ASTProgram* prog = parse_program(&p);
    parser_free(&p);
    return prog;
}
ASTProgram* parse_body_prog(const char* body) {
    char* s = NULL;
    if (asprintf(&s, "import ifj26.*\n%s", body) < 0)
        exit(99);
    ASTProgram* p = parse_full_prog(s);
    free(s);
    return p;
}
char* parse_full(const char* src) {
    ASTProgram* p = parse_full_prog(src);
    char*       s = dump_prog(p);
    prog_free(p);
    return s;
}
char* parse_body(const char* body) {
    ASTProgram* p = parse_body_prog(body);
    char*       s = dump_prog(p);
    prog_free(p);
    return s;
}
char* expr_str(const char* expr) {
    char* src = NULL;
    if (asprintf(&src, "def f() = %s\n", expr) < 0)
        exit(99);
    ASTProgram* p = parse_body_prog(src);
    free(src);
    char*  buf = NULL;
    size_t len = 0;
    FILE*  f   = open_memstream(&buf, &len);
    d_expr(f, p->funcs[0]->func_body->statements[0]->data.expr);
    fclose(f);
    prog_free(p);
    return buf;
}
void raw_parser(Parser* p, const char* src) {
    lex_reset(src);
    parser_init(p, NULL);
}
int func_line_of(ASTProgram* p, size_t i) {
    return p->funcs[i]->line;
}
int stmt_line_of(ASTProgram* p, size_t f, size_t s) {
    return p->funcs[f]->func_body->statements[s]->line;
}
size_t func_count_of(ASTProgram* p) {
    return p->count;
}
