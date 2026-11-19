/*
-- kod vygenerovany AI
Prompt: napis testy pro parser (rekurzivni sestup) vcetne vyrazu ktere jsou reseny pomoci PSA. vyuzij knihovnu
criterion. vetsinu testu pis jako blackbox.
*/

// WHITEBOX testy: stack, parser (cur/peek/advance), kontrakt PSA (kde skonci cur), AST konstruktory.
#include "ast.h"
#include "psa.h"
#include "stack.h"
#include "test_helpers.h"
#include <criterion/criterion.h>
#include <criterion/redirect.h>
#include <stdlib.h>
#include <string.h>

/* ---------------- stack ---------------- */
static StackItem it(PSASymbol s) {
    StackItem i = {s, NULL, 0};
    return i;
}

Test(wb_stack, init_is_empty) {
    Stack s;
    cr_assert(stack_init(&s));
    cr_assert_eq(s.size, (size_t)0);
    cr_assert_null(stack_top(&s));
    cr_assert_null(stack_top_terminal(&s));
    stack_free(&s);
}
Test(wb_stack, push_pop_lifo) {
    Stack s;
    stack_init(&s);
    stack_push(&s, it(SYM_ID));
    stack_push(&s, it(SYM_PLUS));
    stack_push(&s, it(SYM_E));
    cr_assert_eq(stack_top(&s)->sym, SYM_E);
    StackItem r;
    cr_assert(stack_pop(&s, &r));
    cr_assert_eq(r.sym, SYM_E);
    cr_assert(stack_pop(&s, &r));
    cr_assert_eq(r.sym, SYM_PLUS);
    cr_assert(stack_pop(&s, NULL));
    cr_assert_eq(s.size, (size_t)0);
    stack_free(&s);
}
Test(wb_stack, pop_empty_fails) {
    Stack s;
    stack_init(&s);
    cr_assert(!stack_pop(&s, NULL));
    stack_free(&s);
}
Test(wb_stack, growth_beyond_initial_capacity) {
    Stack s;
    stack_init(&s);
    for (int i = 0; i < 1000; i++)
        stack_push(&s, it(i % 2 ? SYM_ID : SYM_E));
    cr_assert_eq(s.size, (size_t)1000);
    cr_assert_eq(s.items[999].sym, SYM_ID);
    cr_assert_eq(s.items[998].sym, SYM_E);
    stack_free(&s);
}
Test(wb_stack, top_terminal_skips_nonterminals) {
    Stack s;
    stack_init(&s);
    stack_push(&s, it(SYM_END));
    stack_push(&s, it(SYM_PLUS));
    stack_push(&s, it(SYM_E));
    stack_push(&s, it(SYM_E));
    cr_assert_eq(stack_top_terminal(&s)->sym, SYM_PLUS);
    stack_free(&s);
}
Test(wb_stack, insert_stop_after_top_terminal) {
    Stack s;
    stack_init(&s);
    stack_push(&s, it(SYM_END));
    stack_push(&s, it(SYM_E));                              // $ E
    cr_assert(stack_insert_stop_after_top_terminal(&s));    // $ STOP E
    cr_assert_eq(s.size, (size_t)3);
    cr_assert_eq(s.items[0].sym, SYM_END);
    cr_assert_eq(s.items[1].sym, SYM_STOP);
    cr_assert_eq(s.items[2].sym, SYM_E);
    stack_free(&s);
}
Test(wb_stack, insert_stop_on_top_terminal) {
    Stack s;
    stack_init(&s);
    stack_push(&s, it(SYM_END));
    stack_push(&s, it(SYM_PLUS));                           // $ +
    cr_assert(stack_insert_stop_after_top_terminal(&s));    // $ + STOP
    cr_assert_eq(s.items[2].sym, SYM_STOP);
    stack_free(&s);
}
Test(wb_stack, insert_stop_without_terminal_fails) {
    Stack s;
    stack_init(&s);
    stack_push(&s, it(SYM_E));
    cr_assert(!stack_insert_stop_after_top_terminal(&s));
    stack_free(&s);
}
Test(wb_stack, insert_stop_at_full_capacity) {
    Stack s;
    stack_init(&s);
    stack_push(&s, it(SYM_END));
    for (size_t i = 1; i < s.cap; i++)
        stack_push(&s, it(SYM_E));    // plna kapacita
    cr_assert_eq(s.size, s.cap);
    cr_assert(stack_insert_stop_after_top_terminal(&s));
    cr_assert_eq(s.items[1].sym, SYM_STOP);
    stack_free(&s);
}

/* ---------------- parser: cur / peek / advance ---------------- */
Test(wb_parser, init_loads_first_token) {
    Parser p;
    raw_parser(&p, "import ifj26.*\n");
    cr_assert_eq(p.cur.type, TOK_KW_IMPORT);
    parser_free(&p);
}
Test(wb_parser, peek_does_not_move) {
    Parser p;
    raw_parser(&p, "a = 1\n");
    Token* n = parser_peek(&p);
    cr_assert_eq(n->type, TOK_ASSIGN);
    cr_assert_eq(p.cur.type, TOK_ID);
    parser_free(&p);
}
Test(wb_parser, peek_twice_same_token) {
    Parser p;
    raw_parser(&p, "a = 1\n");
    Token*    a  = parser_peek(&p);
    TokenType ta = a->type;
    Token*    b  = parser_peek(&p);
    cr_assert_eq(ta, b->type);
    cr_assert_eq(b->type, TOK_ASSIGN);
    parser_free(&p);
}
Test(wb_parser, advance_after_peek_returns_peeked) {
    Parser p;
    raw_parser(&p, "a = 1\n");
    parser_peek(&p);
    parser_advance(&p);
    cr_assert_eq(p.cur.type, TOK_ASSIGN);
    parser_advance(&p);
    cr_assert_eq(p.cur.type, TOK_INT);
    parser_free(&p);
}
Test(wb_parser, advance_without_peek_in_order) {
    Parser p;
    raw_parser(&p, "a = 1\n");
    TokenType want[] = {TOK_ID, TOK_ASSIGN, TOK_INT, TOK_EOL, TOK_EOF};
    for (int i = 0; i < 5; i++) {
        cr_assert_eq(p.cur.type, want[i]);
        if (want[i] != TOK_EOF)
            parser_advance(&p);
    }
    parser_free(&p);
}
Test(wb_parser, free_is_idempotent) {
    Parser p;
    raw_parser(&p, "name = \"s\"\n");
    parser_peek(&p);
    parser_free(&p);
    parser_free(&p);
}

/* ---------------- PSA: kontrakt "kde skonci cur" a tvar uzlu ---------------- */
static TokenType psa_end(const char* src, Expr** out) {
    Parser p;
    raw_parser(&p, src);
    Expr*     e = psa_parse_expr(&p);
    TokenType t = p.cur.type;
    if (out)
        *out = e;
    else
        expr_free(e);
    parser_free(&p);
    return t;
}
Test(wb_psa, stops_at_eol) {
    cr_assert_eq(psa_end("1 + 2\n", NULL), TOK_EOL);
}
Test(wb_psa, stops_at_comma) {
    cr_assert_eq(psa_end("1 + 2, 3\n", NULL), TOK_COMMA);
}
Test(wb_psa, stops_at_unmatched_rparen) {
    cr_assert_eq(psa_end("1 + 2) x\n", NULL), TOK_RPAREN);
}
Test(wb_psa, stops_at_semicolon) {
    cr_assert_eq(psa_end("a + 1; b\n", NULL), TOK_SEMICOLON);
}
Test(wb_psa, stops_at_then) {
    cr_assert_eq(psa_end("a < b then\n", NULL), TOK_KW_THEN);
}
Test(wb_psa, stops_at_do) {
    cr_assert_eq(psa_end("a > 0 do\n", NULL), TOK_KW_DO);
}
Test(wb_psa, stops_at_assign) {
    cr_assert_eq(psa_end("a + 1 = 2\n", NULL), TOK_ASSIGN);
}
Test(wb_psa, call_consumes_its_parens) {
    cr_assert_eq(psa_end("f(1, 2)\n", NULL), TOK_EOL);
}
Test(wb_psa, call_followed_by_comma) {
    cr_assert_eq(psa_end("f(1), 2\n", NULL), TOK_COMMA);
}
Test(wb_psa, unit_literal_consumed) {
    cr_assert_eq(psa_end("()\n", NULL), TOK_EOL);
}

Test(wb_psa, node_binary_plus) {
    Expr* e;
    psa_end("1 + 2\n", &e);
    cr_assert_eq(e->expr_type, EXPR_BINARY);
    cr_assert_eq(e->data.binary.operator, OP_PLUS);
    cr_assert_eq(e->data.binary.left->expr_type, EXPR_INT);
    cr_assert_eq(e->data.binary.left->data.int_value, 1);
    cr_assert_eq(e->data.binary.right->data.int_value, 2);
    expr_free(e);
}
Test(wb_psa, node_call_fields) {
    Expr* e;
    psa_end("f(1, x)\n", &e);
    cr_assert_eq(e->expr_type, EXPR_FUNC);
    cr_assert_str_eq(e->data.func.name, "f");
    cr_assert_eq(e->data.func.argc, (size_t)2);
    cr_assert_eq(e->data.func.args[1]->expr_type, EXPR_ID);
    expr_free(e);
}
Test(wb_psa, node_unary_fields) {
    Expr* e;
    psa_end("-a\n", &e);
    cr_assert_eq(e->expr_type, EXPR_UNARY);
    cr_assert_eq(e->data.unary.operator, OP_NEG);
    cr_assert_str_eq(e->data.unary.operand->data.string_value, "a");
    expr_free(e);
}
Test(wb_psa_err, empty_expression, .exit_code = 2, .init = cr_redirect_stderr) {
    psa_end("\n", NULL);
}
Test(wb_psa_err, only_operator, .exit_code = 2, .init = cr_redirect_stderr) {
    psa_end("+\n", NULL);
}
Test(wb_psa_err, call_unclosed, .exit_code = 2, .init = cr_redirect_stderr) {
    psa_end("f(1\n", NULL);
}

/* ---------------- AST konstruktory ---------------- */
Test(wb_ast, string_is_copied) {
    char  buf[8] = "abc";
    Expr* e      = expr_new_string(buf, 1);
    buf[0]       = 'X';
    cr_assert_str_eq(e->data.string_value, "abc");
    expr_free(e);
}
Test(wb_ast, id_is_copied) {
    char  buf[8] = "abc";
    Expr* e      = expr_new_id(buf, 1);
    buf[0]       = 'X';
    cr_assert_str_eq(e->data.string_value, "abc");
    expr_free(e);
}
Test(wb_ast, decl_copies_name_and_keeps_fields) {
    char     buf[8] = "x";
    ASTStmt* s      = stmt_new_decl(true, buf, TYPE_INT, expr_new_int(5, 3), 3);
    buf[0]          = 'y';
    cr_assert_eq(s->type, STMT_DECL);
    cr_assert(s->data.decl.modifiable);
    cr_assert_str_eq(s->data.decl.name, "x");
    cr_assert_eq(s->data.decl.type, TYPE_INT);
    cr_assert_eq(s->line, 3);
    stmt_free(s);
}
Test(wb_ast, nested_tree_free) {
    Expr * l = expr_new_int(1, 1), *r = expr_new_id("a", 1);
    Expr*  args[1] = {NULL};
    Expr** a       = malloc(sizeof *a);
    a[0]           = expr_new_binary(l, OP_MUL, r, 1);
    (void)args;
    Expr*    call = expr_new_func("f", a, 1, 1);
    ASTStmt* st   = stmt_new_expr(call, 1);
    stmt_free(st);
}
Test(wb_ast, if_while_return_free) {
    ASTStmt** a    = malloc(sizeof *a);
    a[0]           = stmt_new_return_value(NULL, 2);
    ASTBlock* then = block_new(1, a);
    ASTStmt** b    = malloc(sizeof *b);
    b[0]           = stmt_new_return_value(expr_new_int(1, 3), 3);
    ASTBlock* els  = block_new(1, b);
    ASTStmt*  i    = stmt_new_if(expr_new_id("c", 1), then, els, 1);
    stmt_free(i);
}
