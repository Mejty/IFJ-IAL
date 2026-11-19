/*
    kód generovany ai
    promt: udelej mi unit testy na funkce kod generatoru s pouzitim Criterionu
*/

#include "../include/ast.h"
#include "../include/code_generator.h"
#include "../include/symbol_data.h"
#include <criterion/criterion.h>
#include <stdlib.h>
#include <string.h>

// Vložíme přímo .c soubor, abychom mohli testovat i static funkce
#include "symbol_data.h"

// --- Pomocné funkce pro tvorbu AST uzlů ---

static Expr* make_int_expr(long long val) {
    Expr* e = calloc(1, sizeof(Expr));
    cr_assert_not_null(e);
    e->expr_type      = EXPR_INT;
    e->data_type      = TYPE_INT;
    e->data.int_value = val;
    return e;
}

static Expr* make_double_expr(double val) {
    Expr* e = calloc(1, sizeof(Expr));
    cr_assert_not_null(e);
    e->expr_type         = EXPR_DOUBLE;
    e->data_type         = TYPE_DOUBLE;
    e->data.double_value = val;
    return e;
}

static Expr* make_string_expr(const char* val) {
    Expr* e = calloc(1, sizeof(Expr));
    cr_assert_not_null(e);
    e->expr_type         = EXPR_STRING;
    e->data_type         = TYPE_STR;
    e->data.string_value = strdup(val);
    cr_assert_not_null(e->data.string_value);
    return e;
}

static Expr* make_unit_expr(void) {
    Expr* e = calloc(1, sizeof(Expr));
    cr_assert_not_null(e);
    e->expr_type = EXPR_UNIT;
    e->data_type = TYPE_UNIT;
    return e;
}

static Expr* make_id_expr(const char* name) {
    Expr* e = calloc(1, sizeof(Expr));
    cr_assert_not_null(e);
    e->expr_type    = EXPR_ID;
    e->data.id.name = strdup(name);
    cr_assert_not_null(e->data.id.name);
    return e;
}

static Expr* make_unary_expr(Op op, DataType type, Expr* operand) {
    Expr* e = calloc(1, sizeof(Expr));
    cr_assert_not_null(e);
    e->expr_type = EXPR_UNARY;
    e->data_type = type;
    e->data.unary.operator= op;
    e->data.unary.operand = operand;
    return e;
}

static Expr* make_binary_expr(Op op, Expr* left, Expr* right) {
    Expr* e = calloc(1, sizeof(Expr));
    cr_assert_not_null(e);
    e->expr_type = EXPR_BINARY;
    e->data.binary.operator= op;
    e->data.binary.left  = left;
    e->data.binary.right = right;
    return e;
}

// --- Test suites ---

TestSuite(codegen_buffer_suite);
TestSuite(codegen_literals_suite);
TestSuite(codegen_expr_suite);
TestSuite(codegen_stmt_suite);
TestSuite(codegen_func_suite);

// --- StringBuffer & formatting ---

Test(codegen_buffer_suite, create_and_append) {
    StringBuffer* sb = sb_create(8);
    cr_assert_not_null(sb);
    cr_expect_eq(sb->length, 0);

    sb_add_string(sb, "DEFVAR ");
    sb_add_string(sb, "GF@x\n");

    char* result = sb_to_string_and_free(sb);
    cr_assert_not_null(result);
    cr_expect_str_eq(result, "DEFVAR GF@x\n");
    free(result);
}

Test(codegen_buffer_suite, null_buffer_to_string) {
    cr_expect_null(sb_to_string_and_free(NULL));
}

Test(codegen_buffer_suite, label_name_formatting) {
    char* label = label_name_to_str("main", 2, "while", "start");
    cr_assert_not_null(label);
    cr_expect_str_eq(label, "main$while$2$start");
    free(label);
}

// --- Literals ---

Test(codegen_literals_suite, int_literal) {
    char* val = int_to_str("int@%d", 42);
    cr_assert_not_null(val);
    cr_expect_str_eq(val, "int@42");
    free(val);
}

Test(codegen_literals_suite, double_hex_literal) {
    char* val = double_to_str("float@%a", 3.5);
    cr_assert_not_null(val);
    cr_expect_str_eq(val, "float@0x1.cp+1");
    free(val);
}

Test(codegen_literals_suite, string_literal_escaping) {
    char* val = str_to_str_literal("a b\n#\\");
    cr_assert_not_null(val);
    cr_expect_str_eq(val, "string@a\\032b\\010\\035\\092");
    free(val);
}

Test(codegen_literals_suite, unit_push) {
    StringBuffer* sb   = sb_create(64);
    Expr*         unit = make_unit_expr();

    push_expr(sb, unit);
    char* code = sb_to_string_and_free(sb);
    cr_assert_not_null(code);
    cr_expect_str_eq(code, "PUSHS nil@nil\n");

    free(code);
    free(unit);
}

// --- Expressions ---

Test(codegen_expr_suite, unary_neg_int) {
    StringBuffer* sb  = sb_create(128);
    Expr*         neg = make_unary_expr(OP_NEG, TYPE_INT, make_int_expr(7));

    push_expr(sb, neg);
    char* code = sb_to_string_and_free(sb);
    cr_assert_not_null(code);
    cr_expect_str_eq(code, "PUSHS int@0\nPUSHS int@7\nSUBS\n");

    free(code);
    free(neg->data.unary.operand);
    free(neg);
}

Test(codegen_expr_suite, unary_neg_double) {
    StringBuffer* sb  = sb_create(128);
    Expr*         neg = make_unary_expr(OP_NEG, TYPE_DOUBLE, make_double_expr(2.5));

    push_expr(sb, neg);
    char* code = sb_to_string_and_free(sb);
    cr_assert_not_null(code);
    cr_expect_str_eq(code, "PUSHS float@0x0p+0\nPUSHS float@0x1.4p+1\nSUBS\n");

    free(code);
    free(neg->data.unary.operand);
    free(neg);
}

Test(codegen_expr_suite, binary_add_and_neq) {
    StringBuffer* sb  = sb_create(256);
    Expr*         sum = make_binary_expr(OP_PLUS, make_int_expr(1), make_int_expr(2));
    Expr*         neq = make_binary_expr(OP_NEQ, sum, make_int_expr(3));

    push_expr(sb, neq);
    char* code = sb_to_string_and_free(sb);
    cr_assert_not_null(code);
    cr_expect_str_eq(code, "PUSHS int@1\n"
                           "PUSHS int@2\n"
                           "ADDS\n"
                           "PUSHS int@3\n"
                           "EQS\n"
                           "NOTS\n");

    free(code);
    free(sum->data.binary.left);
    free(sum->data.binary.right);
    free(sum);
    free(neq->data.binary.right);
    free(neq);
}

Test(codegen_expr_suite, func_call_no_args) {
    StringBuffer* sb   = sb_create(128);
    Expr*         call = calloc(1, sizeof(Expr));
    cr_assert_not_null(call);
    call->expr_type      = EXPR_FUNC;
    call->data.func.name = strdup("readline");
    call->data.func.argc = 0;
    call->data.func.args = NULL;

    push_expr(sb, call);
    char* code = sb_to_string_and_free(sb);
    cr_assert_not_null(code);
    cr_expect_str_eq(code, "CALL readline\n");

    free(code);
    free(call->data.func.name);
    free(call);
}

// --- Statements & loops ---

Test(codegen_stmt_suite, decl_statement) {
    StringBuffer* sb     = sb_create(256);
    ASTStmt       stmt   = {0};
    stmt.type            = STMT_DECL;
    stmt.data.decl.name  = strdup("x");
    stmt.data.decl.value = make_int_expr(10);

    unsigned int while_cnt = 0;
    unsigned int if_cnt    = 0;
    generate_stmt(sb, &stmt, "main", &while_cnt, &if_cnt);

    char* code = sb_to_string_and_free(sb);
    cr_assert_not_null(code);
    cr_expect_not_null(strstr(code, "DEFVAR "));
    cr_expect_not_null(strstr(code, "PUSHS int@10\n"));
    cr_expect_not_null(strstr(code, "POPS "));

    free(code);
    free(stmt.data.decl.name);
    free(stmt.data.decl.value);
}

Test(codegen_stmt_suite, while_loop_labels) {
    StringBuffer* sb        = sb_create(512);
    unsigned int  while_cnt = 0;
    unsigned int  if_cnt    = 0;

    ASTBlock body = {.statements = NULL, .count = 0};
    Expr*    cond = make_binary_expr(OP_LT, make_int_expr(0), make_int_expr(5));

    generate_while(sb, cond, &body, "main", &while_cnt, &if_cnt);
    char* code = sb_to_string_and_free(sb);
    cr_assert_not_null(code);

    cr_expect_eq(while_cnt, 1);
    cr_expect_not_null(strstr(code, "LABEL main$while$0$start\n"));
    cr_expect_not_null(strstr(code, "JUMPIFEQ main$while$0$end\n"));
    cr_expect_not_null(strstr(code, "JUMP main$while$0$start\n"));
    cr_expect_not_null(strstr(code, "LABEL main$while$0$end\n"));

    free(code);
    free(cond->data.binary.left);
    free(cond->data.binary.right);
    free(cond);
}

// --- ASTFunctions & program ---

Test(codegen_func_suite, empty_func_returns_nil) {
    StringBuffer* sb   = sb_create(512);
    ASTBlock      body = {.statements = NULL, .count = 0};
    ASTFunc       func = {0};
    func.name          = strdup("main");
    func.param_count   = 0;
    func.params        = NULL;
    func.func_body     = &body;

    generate_func(sb, &func);
    char* code = sb_to_string_and_free(sb);
    cr_assert_not_null(code);

    cr_expect_not_null(strstr(code, "LABEL main\n"));
    cr_expect_not_null(strstr(code, "CREATEFRAME\n"));
    cr_expect_not_null(strstr(code, "PUSHFRAME\n"));
    cr_expect_not_null(strstr(code, "POPFRAME\n"));
    cr_expect_not_null(strstr(code, "PUSHS nil@nil\n"));
    cr_expect_not_null(strstr(code, "RETURN\n"));

    free(code);
    free(func.name);
}

Test(codegen_func_suite, generate_prog_multiple_funcs) {
    ASTBlock body     = {.statements = NULL, .count = 0};
    ASTFunc  f1       = {.name = strdup("foo"), .param_count = 0, .params = NULL, .func_body = &body};
    ASTFunc  f2       = {.name = strdup("main"), .param_count = 0, .params = NULL, .func_body = &body};
    ASTFunc* funcs[2] = {&f1, &f2};

    ASTProgram prog = {.funcs = funcs, .count = 2};
    char*      code = generate_code(&prog);
    cr_assert_not_null(code);

    cr_expect_not_null(strstr(code, "LABEL foo\n"));
    cr_expect_not_null(strstr(code, "LABEL main\n"));

    free(code);
    free(f1.name);
    free(f2.name);
}
