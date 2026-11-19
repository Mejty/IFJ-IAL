/*
-- kod vygenerovany AI
Prompt: napis testy pro parser (rekurzivni sestup) vcetne vyrazu ktere jsou reseny pomoci PSA. vyuzij knihovnu
criterion. vetsinu testu pis jako blackbox.
*/

// BLACKBOX testy parseru (rekurzivni sestup + PSA).
// Vstup = zdrojovy text, vystup = kanonicky textovy vypis AST (viz test_helpers.c)
// nebo ukonceni procesu s kodem 2 (syntakticka chyba).
#include "test_helpers.h"
#include <criterion/criterion.h>
#include <criterion/redirect.h>
#include <stdlib.h>

#define EXPR_OK(name, src, want)   \
    Test(psa_expr, name) {         \
        char* s = expr_str(src);   \
        cr_assert_str_eq(s, want); \
        free(s);                   \
    }
#define EXPR_ERR(name, src)                                           \
    Test(psa_err, name, .exit_code = 2, .init = cr_redirect_stderr) { \
        free(expr_str(src));                                          \
    }
#define BODY_OK(suite, name, src, want) \
    Test(suite, name) {                 \
        char* s = parse_body(src);      \
        cr_assert_str_eq(s, want);      \
        free(s);                        \
    }
#define BODY_ERR(name, src)                                          \
    Test(rd_err, name, .exit_code = 2, .init = cr_redirect_stderr) { \
        free(parse_body(src));                                       \
    }
#define FULL_OK(suite, name, src, want) \
    Test(suite, name) {                 \
        char* s = parse_full(src);      \
        cr_assert_str_eq(s, want);      \
        free(s);                        \
    }
#define FULL_ERR(name, src)                                          \
    Test(rd_err, name, .exit_code = 2, .init = cr_redirect_stderr) { \
        free(parse_full(src));                                       \
    }

/* =============== PSA: literaly a identifikatory =============== */
EXPR_OK(int_literal, "42", "42")
EXPR_OK(double_literal, "1.5", "1.5")
EXPR_OK(string_literal, "\"hi\"", "\"hi\"")
EXPR_OK(unit_literal, "()", "()")
EXPR_OK(identifier, "a", "a")
EXPR_OK(parens_redundant, "((1))", "1")
EXPR_OK(parens_deep, "(((1 + 2)))", "(1 + 2)")

/* =============== PSA: priorita a asociativita =============== */
EXPR_OK(mul_over_add, "1 + 2 * 3", "(1 + (2 * 3))")
EXPR_OK(mul_first, "1 * 2 + 3", "((1 * 2) + 3)")
EXPR_OK(div_over_sub, "1 - 8 / 2", "(1 - (8 / 2))")
EXPR_OK(sub_left_assoc, "1 - 2 - 3", "((1 - 2) - 3)")
EXPR_OK(div_left_assoc, "8 / 4 / 2", "((8 / 4) / 2)")
EXPR_OK(sub_then_add, "1 - 2 + 3", "((1 - 2) + 3)")
EXPR_OK(mul_then_div, "2 * 3 / 4", "((2 * 3) / 4)")
EXPR_OK(div_then_mul, "8 / 4 * 2", "((8 / 4) * 2)")
EXPR_OK(parens_override_left, "(1 + 2) * 3", "((1 + 2) * 3)")
EXPR_OK(parens_override_right, "1 * (2 + 3)", "(1 * (2 + 3))")
EXPR_OK(parens_nested_mixed, "((1 + 2) * (3 - 4)) / 5", "(((1 + 2) * (3 - 4)) / 5)")
EXPR_OK(long_chain, "1 + 2 + 3 + 4 + 5", "((((1 + 2) + 3) + 4) + 5)")

/* =============== PSA: relacni operatory =============== */
EXPR_OK(lt, "a < b", "(a < b)")
EXPR_OK(le, "a <= b", "(a <= b)")
EXPR_OK(gt, "a > b", "(a > b)")
EXPR_OK(ge, "a >= b", "(a >= b)")
EXPR_OK(eq, "a == b", "(a == b)")
EXPR_OK(neq, "a != b", "(a != b)")
EXPR_OK(arith_over_rel, "1 + 2 < 3 * 4", "((1 + 2) < (3 * 4))")
EXPR_OK(rel_in_parens_chain, "(a < b) == (c > d)", "((a < b) == (c > d))")
EXPR_OK(rel_then_eq, "a < b == c", "((a < b) == c)")
EXPR_OK(eq_then_rel, "a == b < c", "(a == (b < c))")
EXPR_OK(neq_then_rel, "a != b >= c", "(a != (b >= c))")

/* =============== PSA: unarni minus =============== */
EXPR_OK(neg_literal, "-1", "(neg 1)")
EXPR_OK(neg_id, "-a", "(neg a)")
EXPR_OK(neg_after_binary, "1 - -2", "(1 - (neg 2))")
EXPR_OK(neg_binds_tighter_than_mul, "-a * b", "((neg a) * b)")
EXPR_OK(neg_of_parens, "-(1 + 2)", "(neg (1 + 2))")
EXPR_OK(neg_of_neg, "-(-1)", "(neg (neg 1))")
EXPR_OK(mul_by_neg, "2 * -3", "(2 * (neg 3))")
EXPR_OK(add_neg_mul, "1 + -2 * 3", "(1 + ((neg 2) * 3))")
EXPR_OK(neg_in_parens_start, "(-1) + 2", "((neg 1) + 2)")

/* =============== PSA + FUNEXP: volani funkci ve vyrazech =============== */
EXPR_OK(call_noargs, "f()", "f()")
EXPR_OK(call_one_arg, "f(1)", "f(1)")
EXPR_OK(call_two_args, "f(1, 2)", "f(1, 2)")
EXPR_OK(call_expr_args, "f(1 + 2, g(3))", "f((1 + 2), g(3))")
EXPR_OK(call_in_arith, "f(1) + g(2) * 3", "(f(1) + (g(2) * 3))")
EXPR_OK(call_neg, "-f(1)", "(neg f(1))")
EXPR_OK(call_nested3, "f(g(h(1)))", "f(g(h(1)))")
EXPR_OK(call_paren_arg, "f((1 + 2) * 3, 4)", "f(((1 + 2) * 3), 4)")
EXPR_OK(call_cmp_calls, "f(a) < g(b)", "(f(a) < g(b))")
EXPR_OK(call_unit_arg, "f(())", "f(())")
EXPR_OK(call_mixed_literals, "f(\"s\", 1.5, x)", "f(\"s\", 1.5, x)")
EXPR_OK(call_in_parens, "(f(1))", "f(1)")
EXPR_OK(call_times_parens, "f(1) * (2 + 3)", "(f(1) * (2 + 3))")
EXPR_OK(call_empty_inner, "f(g(), h())", "f(g(), h())")
EXPR_OK(id_not_a_call, "f + 1", "(f + 1)")
EXPR_OK(call_args_multiline, "f(1,\n   2)", "f(1, 2)")    // vyzaduje scanner bez EOL v zavorkach
EXPR_OK(paren_multiline, "(5 +\n   3)", "(5 + 3)")        // totez
EXPR_OK(unit_in_expr_parses, "() + 1", "(() + 1)")        // typovou chybu resi semantika

/* =============== PSA: syntakticke chyby =============== */
EXPR_ERR(trailing_operator, "1 +")
EXPR_ERR(leading_operator, "* 2")
EXPR_ERR(double_operator, "1 + * 2")
EXPR_ERR(mul_div_adjacent, "1 * / 2")
EXPR_ERR(open_paren_unclosed, "(1 + 2")
EXPR_ERR(close_paren_extra, "1 + 2)")
EXPR_ERR(lone_open, "(")
EXPR_ERR(lone_close, ")")
EXPR_ERR(empty_after_op_in_parens, "(1 +)")
EXPR_ERR(nested_unclosed, "((1)")
EXPR_ERR(two_operands, "1 2")
EXPR_ERR(two_ids, "a b")
EXPR_ERR(chain_lt, "1 < 2 < 3")
EXPR_ERR(chain_eq, "1 == 2 == 3")
EXPR_ERR(chain_mixed_rel, "a < b > c")
EXPR_ERR(chain_le_ge, "a <= b >= c")
EXPR_ERR(call_trailing_comma, "f(1,)")
EXPR_ERR(call_leading_comma, "f(,1)")
EXPR_ERR(call_double_comma, "f(1,,2)")
EXPR_ERR(call_missing_comma, "f(1 2)")
EXPR_ERR(call_unclosed_noargs, "f(")
EXPR_ERR(call_unclosed_args, "f(1")
EXPR_ERR(call_extra_close, "f(1))")
EXPR_ERR(call_of_call, "f(1)(2)")
EXPR_ERR(assign_in_expr, "a = 1")

/* =============== RD: prolog =============== */
FULL_OK(rd_prolog, only_prolog, "import ifj26.*\n", "")
FULL_OK(rd_prolog, prolog_no_final_newline, "import ifj26.*", "")
FULL_ERR(empty_file, "")
FULL_ERR(no_import, "def f() = 1\n")
FULL_ERR(wrong_package, "import foo.*\n")
FULL_ERR(import_no_dot, "import ifj26\n")
FULL_ERR(import_no_star, "import ifj26.\n")
FULL_ERR(import_no_name, "import\n")
FULL_ERR(import_then_def_same_line, "import ifj26.* def f() = 1\n")
FULL_ERR(import_twice, "import ifj26.*\nimport ifj26.*\n")

/* =============== RD: hlavicky funkci =============== */
BODY_OK(rd_func, oneline_noargs, "def f() = 1\n", "def f():? {expr 1}")
BODY_OK(rd_func, one_param, "def f(a: Int) = a\n", "def f(a:Int):? {expr a}")
BODY_OK(rd_func, param_types, "def f(a: Int, b: Double, c: String, d: Unit) = 1\n",
        "def f(a:Int, b:Double, c:String, d:Unit):? {expr 1}")
BODY_OK(rd_func, trailing_comma, "def f(a: Int, b: Int,) = a\n", "def f(a:Int, b:Int):? {expr a}")
BODY_OK(rd_func, trailing_comma_one, "def f(a: Int,) = a\n", "def f(a:Int):? {expr a}")
BODY_OK(rd_func, params_multiline, "def f(a: Int,\n  b: Int,\n) = a\n", "def f(a:Int, b:Int):? {expr a}")
BODY_OK(rd_func, nine_params_realloc,
        "def f(a: Int, b: Int, c: Int, d: Int, e: Int, f: Int, g: Int, h: Int, i: Int) = a\n",
        "def f(a:Int, b:Int, c:Int, d:Int, e:Int, f:Int, g:Int, h:Int, i:Int):? {expr a}")
BODY_OK(rd_func, ret_int, "def f(): Int = 1\n", "def f():Int {expr 1}")
BODY_OK(rd_func, ret_double, "def f(): Double = 1.5\n", "def f():Double {expr 1.5}")
BODY_OK(rd_func, ret_string, "def f(): String = \"a\"\n", "def f():String {expr \"a\"}")
BODY_OK(rd_func, ret_unit, "def f(): Unit = ()\n", "def f():Unit {expr ()}")
BODY_OK(rd_func, main_annotation, "@main\ndef main() = 1\n", "@main def main():? {expr 1}")
BODY_OK(rd_func, main_same_line, "@main def main() = 1\n", "@main def main():? {expr 1}")
BODY_OK(rd_func, two_functions, "def f() = 1\ndef g() = 2\n", "def f():? {expr 1} | def g():? {expr 2}")
BODY_OK(rd_func, blank_lines_between, "def f() = 1\n\n\ndef g() = 2\n", "def f():? {expr 1} | def g():? {expr 2}")
BODY_OK(rd_func, call_in_oneline_body, "def h(a: Int) = sq(a + 1) * -2\n",
        "def h(a:Int):? {expr (sq((a + 1)) * (neg 2))}")
BODY_OK(rd_func, no_final_newline, "def f() = 1", "def f():? {expr 1}")
Test(rd_func, five_functions_realloc) {
    char* s = parse_body("def a() = 1\ndef b() = 1\ndef c() = 1\ndef d() = 1\ndef e() = 1\n");
    cr_assert_str_eq(
        s, "def a():? {expr 1} | def b():? {expr 1} | def c():? {expr 1} | def d():? {expr 1} | def e():? {expr 1}");
    free(s);
}

/* =============== RD: prikazy =============== */
BODY_OK(rd_stmt, multiline_return, "def f() =\n  return 1\n", "def f():? {return 1}")
BODY_OK(rd_stmt, decl_val, "def f() =\n  val a = 1\n", "def f():? {val a:? = 1}")
BODY_OK(rd_stmt, decl_var_typed, "def f() =\n  var a: Int = 1\n", "def f():? {var a:Int = 1}")
BODY_OK(rd_stmt, decl_double, "def f() =\n  val x: Double = 1.5\n", "def f():? {val x:Double = 1.5}")
BODY_OK(rd_stmt, decl_string, "def f() =\n  val s: String = \"a\"\n", "def f():? {val s:String = \"a\"}")
BODY_OK(rd_stmt, decl_with_call, "def f() =\n  val x = f(1) + g(2)\n", "def f():? {val x:? = (f(1) + g(2))}")
BODY_OK(rd_stmt, assign, "def f() =\n  a = 1\n", "def f():? {a := 1}")
BODY_OK(rd_stmt, assign_expr, "def f() =\n  x = x + 1\n", "def f():? {x := (x + 1)}")
BODY_OK(rd_stmt, assign_call, "def f() =\n  x = g(1, 2)\n", "def f():? {x := g(1, 2)}")
BODY_OK(rd_stmt, return_bare, "def f() =\n  return\n", "def f():? {return}")
BODY_OK(rd_stmt, return_expr, "def f() =\n  return a * 2\n", "def f():? {return (a * 2)}")
BODY_OK(rd_stmt, call_stmt, "def f() =\n  write(1)\n", "def f():? {expr write(1)}")
BODY_OK(rd_stmt, id_stmt, "def f() =\n  a\n", "def f():? {expr a}")
BODY_OK(rd_stmt, id_eq_is_expr_not_assign, "def f() =\n  a == 1\n", "def f():? {expr (a == 1)}")
BODY_OK(rd_stmt, id_plus_is_expr, "def f() =\n  a + 1\n", "def f():? {expr (a + 1)}")
BODY_OK(rd_stmt, paren_stmt, "def f() =\n  (1 + 2)\n", "def f():? {expr (1 + 2)}")
BODY_OK(rd_stmt, literal_stmt, "def f() =\n  1\n", "def f():? {expr 1}")
BODY_OK(rd_stmt, string_stmt, "def f() =\n  \"s\"\n", "def f():? {expr \"s\"}")
BODY_OK(rd_stmt, neg_stmt, "def f() =\n  -a\n", "def f():? {expr (neg a)}")
BODY_OK(rd_stmt, unit_stmt, "def f() =\n  ()\n", "def f():? {expr ()}")
BODY_OK(rd_stmt, several_lines, "def f() =\n  val a = 1\n  var b: Int = 2\n  a = 3\n  return a\n",
        "def f():? {val a:? = 1; var b:Int = 2; a := 3; return a}")
BODY_OK(rd_stmt, semicolons, "def f() =\n  val a = 1; val b = 2; a = b\n",
        "def f():? {val a:? = 1; val b:? = 2; a := b}")
BODY_OK(rd_stmt, semicolons_with_calls, "def f() =\n  g(1); h(2); return\n", "def f():? {expr g(1); expr h(2); return}")
BODY_OK(rd_stmt, many_statements_realloc,
        "def f() =\n  a = 1\n  a = 2\n  a = 3\n  a = 4\n  a = 5\n  a = 6\n  a = 7\n  a = 8\n  a = 9\n",
        "def f():? {a := 1; a := 2; a := 3; a := 4; a := 5; a := 6; a := 7; a := 8; a := 9}")
BODY_OK(rd_stmt, blank_line_in_block, "def f() =\n  a = 1\n\n  a = 2\n", "def f():? {a := 1; a := 2}")

/* =============== RD: if / while =============== */
BODY_OK(rd_ctrl, if_else, "def f() =\n  if a < b then\n    return a\n  else\n    return b\n",
        "def f():? {if (a < b) {return a} else {return b}}")
BODY_OK(rd_ctrl, if_multi_stmt_branches, "def f() =\n  if a then\n    x = 1\n    y = 2\n  else\n    x = 3\n    y = 4\n",
        "def f():? {if a {x := 1; y := 2} else {x := 3; y := 4}}")
BODY_OK(rd_ctrl, if_cond_call, "def f() =\n  if g(1) == 2 then\n    return\n  else\n    return\n",
        "def f():? {if (g(1) == 2) {return} else {return}}")
BODY_OK(rd_ctrl, while_loop, "def f() =\n  while i > 0 do\n    i = i - 1\n", "def f():? {while (i > 0) {i := (i - 1)}}")
BODY_OK(rd_ctrl, while_cond_arith, "def f() =\n  while a + 1 <= b * 2 do\n    a = a + 1\n",
        "def f():? {while ((a + 1) <= (b * 2)) {a := (a + 1)}}")
BODY_OK(rd_ctrl, stmt_after_if, "def f() =\n  if a then\n    x = 1\n  else\n    x = 2\n  return x\n",
        "def f():? {if a {x := 1} else {x := 2}; return x}")
BODY_OK(rd_ctrl, stmt_before_and_after_while, "def f() =\n  i = 0\n  while i < 3 do\n    i = i + 1\n  return i\n",
        "def f():? {i := 0; while (i < 3) {i := (i + 1)}; return i}")
BODY_OK(rd_ctrl, if_in_while, "def f() =\n  while a do\n    if b then\n      c = 1\n    else\n      c = 2\n",
        "def f():? {while a {if b {c := 1} else {c := 2}}}")
BODY_OK(rd_ctrl, while_in_else, "def f() =\n  if a then\n    return 1\n  else\n    while b do\n      b = b - 1\n",
        "def f():? {if a {return 1} else {while b {b := (b - 1)}}}")
BODY_OK(rd_ctrl, nested_if_in_then,
        "def f() =\n  if a then\n    if b then\n      x = 1\n    else\n      x = 2\n  else\n    x = 3\n",
        "def f():? {if a {if b {x := 1} else {x := 2}} else {x := 3}}")
BODY_OK(rd_ctrl, multi_dedent_then_next_func,
        "def f() =\n  while a do\n    if b then\n      c = 1\n    else\n      c = 2\ndef g() = 1\n",
        "def f():? {while a {if b {c := 1} else {c := 2}}} | def g():? {expr 1}")
BODY_OK(rd_ctrl, two_ifs_in_row,
        "def f() =\n  if a then\n    x = 1\n  else\n    x = 2\n  if b then\n    y = 1\n  else\n    y = 2\n",
        "def f():? {if a {x := 1} else {x := 2}; if b {y := 1} else {y := 2}}")
BODY_OK(rd_ctrl, deep_nesting_while4,
        "def f() =\n  while a do\n    while b do\n      while c do\n        while d do\n          x = 1\n",
        "def f():? {while a {while b {while c {while d {x := 1}}}}}")

/* program ze zadani (faktorial) */
FULL_OK(rd_prog, factorial_from_spec,
        "import ifj26.*\n"
        "def factorial(n: Int): Int =\n"
        "  var result: Int = 1\n"
        "  var i = n\n"
        "  while i > 1 do\n"
        "    result = result * i\n"
        "    i = i - 1\n"
        "  return result\n"
        "\n"
        "@main\n"
        "def main() =\n"
        "  val x = factorial(5)\n"
        "  write(x)\n",
        "def factorial(n:Int):Int {var result:Int = 1; var i:? = n; while (i > 1) {result := (result * i); i := (i - "
        "1)}; return result}"
        " | @main def main():? {val x:? = factorial(5); expr write(x)}")

/* =============== RD: syntakticke chyby v hlavickach =============== */
BODY_ERR(missing_def, "f() = 1\n")
BODY_ERR(def_no_name, "def = 1\n")
BODY_ERR(def_number_name, "def 1() = 1\n")
BODY_ERR(no_parens, "def f = 1\n")
BODY_ERR(unclosed_params, "def f( = 1\n")
BODY_ERR(param_no_type, "def f(a) = 1\n")
BODY_ERR(param_empty_type, "def f(a:) = 1\n")
BODY_ERR(param_bad_type, "def f(a: Foo) = 1\n")
BODY_ERR(param_no_comma, "def f(a: Int b: Int) = 1\n")
BODY_ERR(only_comma, "def f(,) = 1\n")
BODY_ERR(double_comma, "def f(a: Int,, b: Int) = 1\n")
BODY_ERR(param_no_name, "def f(: Int) = 1\n")
BODY_ERR(missing_assign, "def f() 1\n")
BODY_ERR(ret_type_no_type, "def f(): = 1\n")
BODY_ERR(ret_type_bad, "def f(): Foo = 1\n")
BODY_ERR(ret_type_no_body, "def f(): Int\n")
BODY_ERR(no_body_eof, "def f() =")
BODY_ERR(no_body_eol, "def f() =\n")
BODY_ERR(oneline_two_exprs, "def f() = 1 2\n")
BODY_ERR(oneline_trailing_op, "def f() = 1 +\n")
BODY_ERR(main_without_def, "@main\n")
BODY_ERR(main_twice, "@main\n@main\ndef main() = 1\n")
BODY_ERR(extra_token_after_func, "def f() = 1 )\n")
BODY_ERR(toplevel_statement, "def f() = 1\nreturn 3\n")
BODY_ERR(toplevel_after_block, "def f() =\n  return 1\nreturn 2\n")
BODY_ERR(multiline_body_not_indented, "def f() =\nreturn 1\n")

/* =============== RD: syntakticke chyby v prikazech =============== */
BODY_ERR(val_alone, "def f() =\n  val\n")
BODY_ERR(val_no_assign, "def f() =\n  val x\n")
BODY_ERR(val_no_value, "def f() =\n  val x =\n")
BODY_ERR(val_no_name, "def f() =\n  val = 1\n")
BODY_ERR(var_empty_type, "def f() =\n  var x: = 1\n")
BODY_ERR(var_bad_type, "def f() =\n  var x: Foo = 1\n")
BODY_ERR(assign_no_value, "def f() =\n  x =\n")
BODY_ERR(assign_no_target, "def f() =\n  = 1\n")
BODY_ERR(assign_chain, "def f() =\n  a = b = 1\n")
BODY_ERR(assign_to_literal, "def f() =\n  1 = 2\n")
BODY_ERR(return_two_exprs, "def f() =\n  return 1 2\n")
BODY_ERR(return_return, "def f() =\n  return return\n")
BODY_ERR(two_decls_one_line, "def f() =\n  val x = 1 val y = 2\n")
BODY_ERR(semicolon_trailing, "def f() =\n  val a = 1;\n")
BODY_ERR(semicolon_double, "def f() =\n  a = 1;; b = 2\n")
BODY_ERR(semicolon_leading, "def f() =\n  ; a = 1\n")
BODY_ERR(if_after_semicolon, "def f() =\n  a = 1; if a then\n    return\n  else\n    return\n")
BODY_ERR(def_in_body, "def f() =\n  def g() = 1\n")
BODY_ERR(import_in_body, "def f() =\n  import ifj26.*\n")
BODY_ERR(close_paren_stmt, "def f() =\n  )\n")
BODY_ERR(stray_else, "def f() =\n  else\n")
BODY_ERR(stray_then, "def f() =\n  then\n")
BODY_ERR(if_no_then, "def f() =\n  if a\n    return 1\n  else\n    return 2\n")
BODY_ERR(if_no_cond, "def f() =\n  if then\n    return 1\n  else\n    return 2\n")
BODY_ERR(if_no_else, "def f() =\n  if a then\n    return 1\n  return 2\n")
BODY_ERR(if_no_else_at_eof, "def f() =\n  if a then\n    return 1\n")
BODY_ERR(else_without_block, "def f() =\n  if a then\n    return 1\n  else\n  return 2\n")
BODY_ERR(then_without_block, "def f() =\n  if a then\n  return 1\n  else\n    return 2\n")
BODY_ERR(else_if_chain, "def f() =\n  if a then\n    return 1\n  else if b then\n    return 2\n")
BODY_ERR(while_no_do, "def f() =\n  while a\n    x = 1\n")
BODY_ERR(while_no_cond, "def f() =\n  while do\n    x = 1\n")
BODY_ERR(while_no_body, "def f() =\n  while a do\n  x = 1\n")
BODY_ERR(while_body_eof, "def f() =\n  while a do\n")
BODY_ERR(cond_trailing_op, "def f() =\n  while a < do\n    x = 1\n")
BODY_ERR(cond_chain_rel, "def f() =\n  if a < b < c then\n    return\n  else\n    return\n")

/* =============== cislovani radku v AST =============== */
Test(rd_lines, function_and_statement_lines) {
    ASTProgram* p = parse_body_prog("def f() =\n  val a = 1\n\n  return a\n");
    cr_assert_eq(func_count_of(p), (size_t)1);
    cr_assert_eq(func_line_of(p, 0), 2);
    cr_assert_eq(stmt_line_of(p, 0, 0), 3);
    cr_assert_eq(stmt_line_of(p, 0, 1), 5);
    prog_free(p);
}
