/*
 * Prompt: Tvým úkolem je vytvořit první část unit testů pro sémantickou analýzu jazyka IFJ26 (pouze základní zadání bez
 rozšíření) pomocí frameworku Criterion.

 ### Postup a pravidla
 1. Nejprve si přečti `include/ast.h`, `include/semantics.h`, `include/symbol_data.h`, `include/error.h` a
 `CMakeLists.txt` (případně `src/semantics.c`, abys viděl, zda vrací `bool` nebo volá `exit(code)`).
 2. Vytvoř nový soubor `tests/test_semantics.c` a přidej jej do testovacího executable v `CMakeLists.txt`.
 3. Vstupní AST programy v testech stavěj přímo pomocí konstruktorů z `ast.h` (`prog_new`, `func_new`, `block_new`,
 `stmt_new_*`, `expr_new_*`).
 4. Dodržuj `snake_case`, C23 a uvolňuj paměť (`prog_free`, `symtable_free`), aby nevznikaly memory leaky. Všechny testy
 implementuj kompletně, nepoužívej žádné `// TODO` zástupné komentáře.
 5. U chybových testů ověř očekávaný stav podle aktuální implementace `semantics.c` (buď
 `cr_assert_false(semantics_analyze(...))` pokud funkce vrací `bool`, nebo `.exit_code = <KOD>` u makra `Test(...)`,
 pokud `semantics.c` volá `exit()`).

 ### Implementuj tyto 2 TestSuites do `tests/test_semantics.c`:

 #### 1. `TestSuite: sem_functions_and_main_suite`
 - `valid_main_and_forward_call`: `@main def run(): Unit = foo()` a pod ní definovaná `def foo(): Unit = print("ok")` ->
 projde bez chyby.
 - `missing_main_function` (Chyba 3): Program obsahuje pouze `def foo(): Unit = return`, žádná funkce nemá `is_main ==
 true`.
 - `duplicate_main_function` (Chyba 4): Dvě funkce označené `is_main == true`.
 - `main_with_parameters` (Chyba 5): `@main def run(x: Int): Unit`.
 - `main_invalid_return_type` (Chyba 6): `@main def run(): Int = return 0` a druhý případ s odvozeným typem `@main def
 run() = 42`.
 - `call_undefined_function` (Chyba 3): Volání neexistující funkce `neexistujici(1, 2)`.
 - `redefine_user_function` (Chyba 4): Dvě uživatelské funkce se stejným jménem (i s odlišnými parametry).
 - `redefine_builtin_function` (Chyba 4): Definice uživatelské funkce pojmenované `print` nebo `readInt`.

 #### 2. `TestSuite: sem_scopes_and_symbols_suite`
 - `use_undeclared_variable` (Chyba 3): `var x = y + 1`, kde `y` není deklarováno.
 - `use_var_after_block_exit` (Chyba 3): Deklarace `var a = 5` uvnitř `if`, následné `print(a)` za blokem `if`.
 - `redefine_var_same_scope` (Chyba 4): `var x = 1` a v témže bloku `var x = 2` (nebo `val x = 2`).
 - `redefine_param_in_func_body` (Chyba 4): `def foo(a: Int): Unit` a přímo v těle funkce deklarace `var a = 10`.
 - `valid_shadowing_in_nested_block`: Vnější `var x: Int = 5`, uvnitř `if` nová `var x: String = "ahoj"`, za `if` pak
 `var y: Int = x + 1` -> projde; ověř, že vnitřní a vnější `x` mají odlišné `scope_id` / `ir_name`.
 - `sibling_blocks_same_var_name`: V `then` větvi `var x: Int = 1`, v `else` větvi `var x: String = "text"` -> projde;
 ověř, že mají odlišné `scope_id` / `ir_name`.
 - `same_name_for_function_and_local_var`: Funkce `def foo(): Int = 42` a v `@main` lokální `val foo = 10`, volání
 `foo()` i čtení `foo` -> projde bez chyby.
 - `use_function_name_as_variable` (Chyba 3): Použití identifikátoru funkce `foo` jako operandu ve výrazu `var x = foo +
 2`.

 ### Ověření
 Zkompiluj projekt (`cmake -B build && cmake --build build`) a spusť testy (`ctest --test-dir build
 --output-on-failure`), aby bylo jisté, že vše jde přeložit bez chyb.
 *

 Rozšiř existující soubor `tests/test_semantics.c` o zbývající 3 testovací sady pro sémantickou analýzu IFJ26 (základní
 zadání bez rozšíření). Použij stejný styl, pomocné funkce a způsob ověřování chyb jako v první části souboru. Všechny
 testy napiš kompletně bez zástupných `// TODO` komentářů.

 ### Doplň tyto 3 TestSuites do `tests/test_semantics.c`:

 #### 3. `TestSuite: sem_types_and_inference_suite`
 - `type_inference_basic`: Odvození `TYPE_UNKNOWN` u `var a = 10` (`Int`), `var b = 10 + 2.5` (`Double`), `var c = "a" +
 "b"` (`String`), `var d = readInt()` (`Int`) -> ověř přes `cr_assert_eq`, že sémantika doplnila správný `data_type` do
 AST.
 - `unit_type_explicit_and_inferred`: `val u: Unit = ()` a předání `u` do funkce `def f(x: Unit): Unit` -> projde.
 - `implicit_int_to_double_promotion`: `def f(d: Double): Double = return 5` volané s `Int` proměnnou -> projde.
 - `invalid_double_to_int_narrowing` (Chyba 6): `var x: Int = 3.14`.
 - `incompatible_binary_operands` (Chyba 6): `"ahoj" - "svete"`, `5 + "text"` a unární mínus `-"abc"`.
 - `non_boolean_condition` (Chyba 6): Podmínka `if (1)` nebo `while ("true")`.
 - `wrong_argument_count` (Chyba 5): Volání `ord("a")` (1 argument místo 2) nebo `chr(65, 1)` (2 argumenty místo 1).
 - `wrong_argument_type` (Chyba 5): Předání `Double` proměnné `d = 65.5` do `chr(d)` (očekává `Int`).
 - `missing_return_value_in_typed_func` (Chyba 6): `def foo(): Int = return` (s `value == NULL`).
 - `builtin_any_parameter_accepts_all_types`: Volání `print` a `toStr` s proměnnými/literály typu `Int`, `Double`,
 `String` i `Unit` -> projde.

 #### 4. `TestSuite: sem_mutability_suite`
 - `assign_to_val` (Chyba 7): `val x = 10` a následně přiřazení `x = 20`.
 - `assign_to_function_parameter` (Chyba 7): `def foo(p: Int): Unit` a v těle `p = 5`.
 - `assign_to_var_allowed`: `var x: Double = 1.0` a následně `x = 5` -> projde.

 #### 5. `TestSuite: sem_edge_cases_suite`
 - `assign_bool_expression_to_var` (Chyba 6): `var flag = 5 < 10` (interní typ `Bool` nelze uložit do proměnné v
 základním zadání).
 - `infer_bool_as_function_return_type` (Chyba 6): Funkce bez explicitního návratového typu `def isPos(x: Int) = x > 0`.
 - `uninitialized_var_used_in_own_initializer` (Chyba 3): `var x = x + 1` (když `x` v nadřazeném bloku neexistuje).
 - `shadowing_self_initialization`: Vnější `var x = 10`, uvnitř `if (x > 0)` pak `var x = x + 5` -> projde; ověř, že
 pravá strana čte vnější `x` (jiné `scope_id`) a levá vytváří nové vnitřní `x`.
 - `cyclic_type_inference_without_return_type` (Chyba 6): `def f(n: Int) = g(n)` a `def g(n: Int) = f(n)` bez uvedených
 návratových typů.
 - `forward_call_to_inferred_function`: `def a(): Int` volá `b(2)` definovanou až níže, kde `def b(x: Int) = x * 10`
 nemá explicitní návratový typ -> projde.
 - `dead_code_semantic_check` (Chyba 6): V `def f(): Int` je na prvním řádku `return 1` a za ním neplatné `var x: Int =
 "chyba"` -> sémantika musí i nedosažitelný kód zkontrolovat a hlásit chybu 6.
 - `branch_return_type_mismatch` (Chyba 6): V `def f(x: Int): Int` větev `then` vrací `1` (`Int`), ale větev `else`
 vrací `"chyba"` (`String`).
 - `discard_non_unit_function_return_value`: Volání `readInt()` jako samostatný příkaz (`STMT_EXPR`) v `@main` ->
 projde.

 ### Ověření
 Zkompiluj projekt (`cmake --build build`) a spusť všechny testy (`ctest --test-dir build --output-on-failure`).

 Model: Gemini Hydrogen (Low) Agent
 */

#include "ast.h"
#include "semantics.h"
#include <criterion/criterion.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static ASTBlock* make_empty_main_body(void) {
    return block_new(0, NULL);
}

static ASTFunc* make_empty_main(int line) {
    return func_new(true, strdup("run"), NULL, 0, TYPE_UNIT, make_empty_main_body(), line);
}

static FuncParam* make_params_1(const char* name, DataType type) {
    FuncParam* params = malloc(sizeof(FuncParam));
    cr_assert_not_null(params);
    params[0].param_name = strdup(name);
    params[0].param_type = type;
    return params;
}

static ASTProgram* make_main_with_stmts(ASTStmt** stmts, size_t count, int line) {
    ASTBlock* body    = block_new(count, stmts);
    ASTFunc*  main_fn = func_new(true, strdup("run"), NULL, 0, TYPE_UNIT, body, line);
    ASTFunc** funcs   = malloc(sizeof(ASTFunc*));
    cr_assert_not_null(funcs);
    funcs[0] = main_fn;
    return prog_new(funcs, 1);
}

/* ========================================================================= */
/* TestSuite: sem_functions_and_main_suite                                   */
/* ========================================================================= */

Test(sem_functions_and_main_suite, valid_main_and_forward_call) {
    ASTStmt** main_stmts = malloc(sizeof(ASTStmt*));
    cr_assert_not_null(main_stmts);
    main_stmts[0]    = stmt_new_expr(expr_new_func("foo", NULL, 0, 1), 1);
    ASTFunc* main_fn = func_new(true, strdup("run"), NULL, 0, TYPE_UNIT, block_new(1, main_stmts), 1);

    Expr** print_args = malloc(sizeof(Expr*));
    cr_assert_not_null(print_args);
    print_args[0]       = expr_new_string("ok", 2);
    ASTStmt** foo_stmts = malloc(sizeof(ASTStmt*));
    cr_assert_not_null(foo_stmts);
    foo_stmts[0]    = stmt_new_expr(expr_new_func("print", print_args, 1, 2), 2);
    ASTFunc* foo_fn = func_new(false, strdup("foo"), NULL, 0, TYPE_UNIT, block_new(1, foo_stmts), 2);

    ASTFunc** funcs = malloc(2 * sizeof(ASTFunc*));
    cr_assert_not_null(funcs);
    funcs[0] = main_fn;
    funcs[1] = foo_fn;

    ASTProgram* prog = prog_new(funcs, 2);
    cr_assert(semantics_analyze(prog));
    prog_free(prog);
}

Test(sem_functions_and_main_suite, missing_main_function, .exit_code = 3) {
    ASTStmt** foo_stmts = malloc(sizeof(ASTStmt*));
    cr_assert_not_null(foo_stmts);
    foo_stmts[0]    = stmt_new_return_value(NULL, 1);
    ASTFunc* foo_fn = func_new(false, strdup("foo"), NULL, 0, TYPE_UNIT, block_new(1, foo_stmts), 1);

    ASTFunc** funcs = malloc(sizeof(ASTFunc*));
    cr_assert_not_null(funcs);
    funcs[0] = foo_fn;

    ASTProgram* prog = prog_new(funcs, 1);
    semantics_analyze(prog);
    prog_free(prog);
}

Test(sem_functions_and_main_suite, duplicate_main_function, .exit_code = 4) {
    ASTFunc** funcs = malloc(2 * sizeof(ASTFunc*));
    cr_assert_not_null(funcs);
    funcs[0] = make_empty_main(1);
    funcs[1] = func_new(true, strdup("run2"), NULL, 0, TYPE_UNIT, make_empty_main_body(), 2);

    ASTProgram* prog = prog_new(funcs, 2);
    semantics_analyze(prog);
    prog_free(prog);
}

Test(sem_functions_and_main_suite, main_with_parameters, .exit_code = 5) {
    FuncParam* params  = make_params_1("x", TYPE_INT);
    ASTFunc*   main_fn = func_new(true, strdup("run"), params, 1, TYPE_UNIT, make_empty_main_body(), 1);

    ASTFunc** funcs = malloc(sizeof(ASTFunc*));
    cr_assert_not_null(funcs);
    funcs[0] = main_fn;

    ASTProgram* prog = prog_new(funcs, 1);
    semantics_analyze(prog);
    prog_free(prog);
}

Test(sem_functions_and_main_suite, main_invalid_return_type, .exit_code = 6) {
    (void)fflush(NULL);
    pid_t pid = fork();
    cr_assert_neq(pid, -1);
    if (pid == 0) {
        ASTStmt** stmts   = malloc(sizeof(ASTStmt*));
        stmts[0]          = stmt_new_return_value(expr_new_int(0, 1), 1);
        ASTFunc*  main_fn = func_new(true, strdup("run"), NULL, 0, TYPE_INT, block_new(1, stmts), 1);
        ASTFunc** funcs   = malloc(sizeof(ASTFunc*));
        funcs[0]          = main_fn;
        ASTProgram* prog  = prog_new(funcs, 1);
        semantics_analyze(prog);
        prog_free(prog);
        exit(0);
    }

    int status = 0;
    cr_assert_neq(waitpid(pid, &status, 0), -1);
    cr_assert(WIFEXITED(status));
    cr_assert_eq(WEXITSTATUS(status), 6);

    ASTStmt** stmts = malloc(sizeof(ASTStmt*));
    cr_assert_not_null(stmts);
    stmts[0]          = stmt_new_expr(expr_new_int(42, 1), 1);
    ASTFunc*  main_fn = func_new(true, strdup("run"), NULL, 0, TYPE_UNKNOWN, block_new(1, stmts), 1);
    ASTFunc** funcs   = malloc(sizeof(ASTFunc*));
    cr_assert_not_null(funcs);
    funcs[0] = main_fn;

    ASTProgram* prog = prog_new(funcs, 1);
    semantics_analyze(prog);
    prog_free(prog);
}

Test(sem_functions_and_main_suite, call_undefined_function, .exit_code = 3) {
    Expr** args = malloc(2 * sizeof(Expr*));
    cr_assert_not_null(args);
    args[0] = expr_new_int(1, 1);
    args[1] = expr_new_int(2, 1);

    ASTStmt** stmts = malloc(sizeof(ASTStmt*));
    cr_assert_not_null(stmts);
    stmts[0] = stmt_new_expr(expr_new_func("neexistujici", args, 2, 1), 1);

    ASTProgram* prog = make_main_with_stmts(stmts, 1, 1);
    semantics_analyze(prog);
    prog_free(prog);
}

Test(sem_functions_and_main_suite, redefine_user_function, .exit_code = 4) {
    ASTFunc** funcs = malloc(3 * sizeof(ASTFunc*));
    cr_assert_not_null(funcs);
    funcs[0] = make_empty_main(1);
    funcs[1] = func_new(false, strdup("foo"), NULL, 0, TYPE_UNIT, block_new(0, NULL), 2);
    funcs[2] = func_new(false, strdup("foo"), make_params_1("a", TYPE_INT), 1, TYPE_UNIT, block_new(0, NULL), 3);

    ASTProgram* prog = prog_new(funcs, 3);
    semantics_analyze(prog);
    prog_free(prog);
}

Test(sem_functions_and_main_suite, redefine_builtin_function, .exit_code = 4) {
    ASTFunc** funcs = malloc(2 * sizeof(ASTFunc*));
    cr_assert_not_null(funcs);
    funcs[0] = make_empty_main(1);
    funcs[1] = func_new(false, strdup("print"), NULL, 0, TYPE_UNIT, block_new(0, NULL), 2);

    ASTProgram* prog = prog_new(funcs, 2);
    semantics_analyze(prog);
    prog_free(prog);
}

/* ========================================================================= */
/* TestSuite: sem_scopes_and_symbols_suite                                   */
/* ========================================================================= */

Test(sem_scopes_and_symbols_suite, use_undeclared_variable, .exit_code = 3) {
    Expr*     add   = expr_new_binary(expr_new_id("y", 1), OP_PLUS, expr_new_int(1, 1), 1);
    ASTStmt** stmts = malloc(sizeof(ASTStmt*));
    cr_assert_not_null(stmts);
    stmts[0] = stmt_new_decl(true, "x", TYPE_UNKNOWN, add, 1);

    ASTProgram* prog = make_main_with_stmts(stmts, 1, 1);
    semantics_analyze(prog);
    prog_free(prog);
}

Test(sem_scopes_and_symbols_suite, use_var_after_block_exit, .exit_code = 3) {
    ASTStmt** then_stmts = malloc(sizeof(ASTStmt*));
    cr_assert_not_null(then_stmts);
    then_stmts[0] = stmt_new_decl(true, "a", TYPE_INT, expr_new_int(5, 2), 2);

    Expr*    cond    = expr_new_binary(expr_new_int(1, 1), OP_EQ, expr_new_int(1, 1), 1);
    ASTStmt* if_stmt = stmt_new_if(cond, block_new(1, then_stmts), NULL, 1);

    Expr** print_args = malloc(sizeof(Expr*));
    cr_assert_not_null(print_args);
    print_args[0]       = expr_new_id("a", 3);
    ASTStmt* print_stmt = stmt_new_expr(expr_new_func("print", print_args, 1, 3), 3);

    ASTStmt** main_stmts = malloc(2 * sizeof(ASTStmt*));
    cr_assert_not_null(main_stmts);
    main_stmts[0] = if_stmt;
    main_stmts[1] = print_stmt;

    ASTProgram* prog = make_main_with_stmts(main_stmts, 2, 1);
    semantics_analyze(prog);
    prog_free(prog);
}

Test(sem_scopes_and_symbols_suite, redefine_var_same_scope, .exit_code = 4) {
    ASTStmt** stmts = malloc(2 * sizeof(ASTStmt*));
    cr_assert_not_null(stmts);
    stmts[0] = stmt_new_decl(true, "x", TYPE_UNKNOWN, expr_new_int(1, 1), 1);
    stmts[1] = stmt_new_decl(true, "x", TYPE_UNKNOWN, expr_new_int(2, 2), 2);

    ASTProgram* prog = make_main_with_stmts(stmts, 2, 1);
    semantics_analyze(prog);
    prog_free(prog);
}

Test(sem_scopes_and_symbols_suite, redefine_param_in_func_body, .exit_code = 4) {
    ASTStmt** foo_stmts = malloc(sizeof(ASTStmt*));
    cr_assert_not_null(foo_stmts);
    foo_stmts[0] = stmt_new_decl(true, "a", TYPE_UNKNOWN, expr_new_int(10, 2), 2);

    ASTFunc** funcs = malloc(2 * sizeof(ASTFunc*));
    cr_assert_not_null(funcs);
    funcs[0] = make_empty_main(1);
    funcs[1] = func_new(false, strdup("foo"), make_params_1("a", TYPE_INT), 1, TYPE_UNIT, block_new(1, foo_stmts), 2);

    ASTProgram* prog = prog_new(funcs, 2);
    semantics_analyze(prog);
    prog_free(prog);
}

Test(sem_scopes_and_symbols_suite, valid_shadowing_in_nested_block) {
    ASTStmt* outer_decl = stmt_new_decl(true, "x", TYPE_INT, expr_new_int(5, 1), 1);

    ASTStmt** then_stmts = malloc(sizeof(ASTStmt*));
    cr_assert_not_null(then_stmts);
    ASTStmt* inner_decl = stmt_new_decl(true, "x", TYPE_STR, expr_new_string("ahoj", 3), 3);
    then_stmts[0]       = inner_decl;

    Expr*    cond    = expr_new_binary(expr_new_int(1, 2), OP_EQ, expr_new_int(1, 2), 2);
    ASTStmt* if_stmt = stmt_new_if(cond, block_new(1, then_stmts), NULL, 2);

    Expr*    x_ref  = expr_new_id("x", 4);
    ASTStmt* y_decl = stmt_new_decl(true, "y", TYPE_INT, expr_new_binary(x_ref, OP_PLUS, expr_new_int(1, 4), 4), 4);

    ASTStmt** main_stmts = malloc(3 * sizeof(ASTStmt*));
    cr_assert_not_null(main_stmts);
    main_stmts[0] = outer_decl;
    main_stmts[1] = if_stmt;
    main_stmts[2] = y_decl;

    ASTProgram* prog = make_main_with_stmts(main_stmts, 3, 1);
    cr_assert(semantics_analyze(prog));

    cr_assert_neq(outer_decl->data.decl.scope_id, inner_decl->data.decl.scope_id);
    cr_assert_eq(x_ref->data.id.scope_id, outer_decl->data.decl.scope_id);

    prog_free(prog);
}

Test(sem_scopes_and_symbols_suite, sibling_blocks_same_var_name) {
    ASTStmt** then_stmts = malloc(sizeof(ASTStmt*));
    cr_assert_not_null(then_stmts);
    ASTStmt* then_decl = stmt_new_decl(true, "x", TYPE_INT, expr_new_int(1, 2), 2);
    then_stmts[0]      = then_decl;

    ASTStmt** else_stmts = malloc(sizeof(ASTStmt*));
    cr_assert_not_null(else_stmts);
    ASTStmt* else_decl = stmt_new_decl(true, "x", TYPE_STR, expr_new_string("text", 4), 4);
    else_stmts[0]      = else_decl;

    Expr*    cond    = expr_new_binary(expr_new_int(1, 1), OP_EQ, expr_new_int(1, 1), 1);
    ASTStmt* if_stmt = stmt_new_if(cond, block_new(1, then_stmts), block_new(1, else_stmts), 1);

    ASTStmt** main_stmts = malloc(sizeof(ASTStmt*));
    cr_assert_not_null(main_stmts);
    main_stmts[0] = if_stmt;

    ASTProgram* prog = make_main_with_stmts(main_stmts, 1, 1);
    cr_assert(semantics_analyze(prog));

    cr_assert_neq(then_decl->data.decl.scope_id, else_decl->data.decl.scope_id);

    prog_free(prog);
}

Test(sem_scopes_and_symbols_suite, same_name_for_function_and_local_var) {
    ASTStmt** foo_stmts = malloc(sizeof(ASTStmt*));
    cr_assert_not_null(foo_stmts);
    foo_stmts[0]    = stmt_new_return_value(expr_new_int(42, 1), 1);
    ASTFunc* foo_fn = func_new(false, strdup("foo"), NULL, 0, TYPE_INT, block_new(1, foo_stmts), 1);

    ASTStmt** main_stmts = malloc(3 * sizeof(ASTStmt*));
    cr_assert_not_null(main_stmts);
    main_stmts[0] = stmt_new_decl(false, "foo", TYPE_UNKNOWN, expr_new_int(10, 2), 2);
    main_stmts[1] = stmt_new_decl(true, "a", TYPE_INT, expr_new_func("foo", NULL, 0, 3), 3);
    main_stmts[2] = stmt_new_decl(true, "b", TYPE_INT, expr_new_id("foo", 4), 4);

    ASTFunc** funcs = malloc(2 * sizeof(ASTFunc*));
    cr_assert_not_null(funcs);
    funcs[0] = foo_fn;
    funcs[1] = func_new(true, strdup("run"), NULL, 0, TYPE_UNIT, block_new(3, main_stmts), 2);

    ASTProgram* prog = prog_new(funcs, 2);
    cr_assert(semantics_analyze(prog));
    prog_free(prog);
}

Test(sem_scopes_and_symbols_suite, use_function_name_as_variable, .exit_code = 3) {
    ASTStmt** foo_stmts = malloc(sizeof(ASTStmt*));
    cr_assert_not_null(foo_stmts);
    foo_stmts[0]    = stmt_new_return_value(expr_new_int(42, 1), 1);
    ASTFunc* foo_fn = func_new(false, strdup("foo"), NULL, 0, TYPE_INT, block_new(1, foo_stmts), 1);

    Expr*     add        = expr_new_binary(expr_new_id("foo", 2), OP_PLUS, expr_new_int(2, 2), 2);
    ASTStmt** main_stmts = malloc(sizeof(ASTStmt*));
    cr_assert_not_null(main_stmts);
    main_stmts[0] = stmt_new_decl(true, "x", TYPE_UNKNOWN, add, 2);

    ASTFunc** funcs = malloc(2 * sizeof(ASTFunc*));
    cr_assert_not_null(funcs);
    funcs[0] = foo_fn;
    funcs[1] = func_new(true, strdup("run"), NULL, 0, TYPE_UNIT, block_new(1, main_stmts), 2);

    ASTProgram* prog = prog_new(funcs, 2);
    semantics_analyze(prog);
    prog_free(prog);
}

/* ========================================================================= */
/* TestSuite: sem_types_and_inference_suite                                  */
/* ========================================================================= */

Test(sem_types_and_inference_suite, type_inference_basic) {
    ASTStmt* s_a = stmt_new_decl(true, "a", TYPE_UNKNOWN, expr_new_int(10, 1), 1);
    ASTStmt* s_b = stmt_new_decl(true, "b", TYPE_UNKNOWN,
                                 expr_new_binary(expr_new_int(10, 2), OP_PLUS, expr_new_double(2.5, 2), 2), 2);
    ASTStmt* s_c = stmt_new_decl(true, "c", TYPE_UNKNOWN,
                                 expr_new_binary(expr_new_string("a", 3), OP_PLUS, expr_new_string("b", 3), 3), 3);
    ASTStmt* s_d = stmt_new_decl(true, "d", TYPE_UNKNOWN, expr_new_func("readInt", NULL, 0, 4), 4);

    ASTStmt** stmts = malloc(4 * sizeof(ASTStmt*));
    cr_assert_not_null(stmts);
    stmts[0] = s_a;
    stmts[1] = s_b;
    stmts[2] = s_c;
    stmts[3] = s_d;

    ASTProgram* prog = make_main_with_stmts(stmts, 4, 1);
    cr_assert(semantics_analyze(prog));

    cr_assert_eq(s_a->data.decl.value->data_type, TYPE_INT);
    cr_assert_eq(s_b->data.decl.value->data_type, TYPE_DOUBLE);
    cr_assert_eq(s_c->data.decl.value->data_type, TYPE_STR);
    cr_assert_eq(s_d->data.decl.value->data_type, TYPE_INT);

    prog_free(prog);
}

Test(sem_types_and_inference_suite, unit_type_explicit_and_inferred) {
    ASTFunc* f_fn = func_new(false, strdup("f"), make_params_1("x", TYPE_UNIT), 1, TYPE_UNIT, block_new(0, NULL), 1);

    ASTStmt** main_stmts = malloc(2 * sizeof(ASTStmt*));
    cr_assert_not_null(main_stmts);
    main_stmts[0] = stmt_new_decl(false, "u", TYPE_UNIT, expr_new_unit(2), 2);

    Expr** f_args = malloc(sizeof(Expr*));
    cr_assert_not_null(f_args);
    f_args[0]     = expr_new_id("u", 3);
    main_stmts[1] = stmt_new_expr(expr_new_func("f", f_args, 1, 3), 3);

    ASTFunc** funcs = malloc(2 * sizeof(ASTFunc*));
    cr_assert_not_null(funcs);
    funcs[0] = f_fn;
    funcs[1] = func_new(true, strdup("run"), NULL, 0, TYPE_UNIT, block_new(2, main_stmts), 2);

    ASTProgram* prog = prog_new(funcs, 2);
    cr_assert(semantics_analyze(prog));
    prog_free(prog);
}

Test(sem_types_and_inference_suite, implicit_int_to_double_promotion) {
    ASTStmt** f_stmts = malloc(sizeof(ASTStmt*));
    cr_assert_not_null(f_stmts);
    f_stmts[0] = stmt_new_return_value(expr_new_int(5, 1), 1);
    ASTFunc* f_fn =
        func_new(false, strdup("f"), make_params_1("d", TYPE_DOUBLE), 1, TYPE_DOUBLE, block_new(1, f_stmts), 1);

    ASTStmt** main_stmts = malloc(2 * sizeof(ASTStmt*));
    cr_assert_not_null(main_stmts);
    main_stmts[0] = stmt_new_decl(true, "n", TYPE_INT, expr_new_int(3, 2), 2);

    Expr** f_args = malloc(sizeof(Expr*));
    cr_assert_not_null(f_args);
    f_args[0]     = expr_new_id("n", 3);
    main_stmts[1] = stmt_new_expr(expr_new_func("f", f_args, 1, 3), 3);

    ASTFunc** funcs = malloc(2 * sizeof(ASTFunc*));
    cr_assert_not_null(funcs);
    funcs[0] = f_fn;
    funcs[1] = func_new(true, strdup("run"), NULL, 0, TYPE_UNIT, block_new(2, main_stmts), 2);

    ASTProgram* prog = prog_new(funcs, 2);
    cr_assert(semantics_analyze(prog));
    prog_free(prog);
}

Test(sem_types_and_inference_suite, invalid_double_to_int_narrowing, .exit_code = 6) {
    ASTStmt** stmts = malloc(sizeof(ASTStmt*));
    cr_assert_not_null(stmts);
    stmts[0] = stmt_new_decl(true, "x", TYPE_INT, expr_new_double(3.14, 1), 1);

    ASTProgram* prog = make_main_with_stmts(stmts, 1, 1);
    semantics_analyze(prog);
    prog_free(prog);
}

Test(sem_types_and_inference_suite, incompatible_binary_operands, .exit_code = 6) {
    pid_t pid1 = fork();
    cr_assert_neq(pid1, -1);
    if (pid1 == 0) {
        ASTStmt** stmts = malloc(sizeof(ASTStmt*));
        stmts[0] =
            stmt_new_expr(expr_new_binary(expr_new_string("ahoj", 1), OP_MINUS, expr_new_string("svete", 1), 1), 1);
        ASTProgram* prog = make_main_with_stmts(stmts, 1, 1);
        semantics_analyze(prog);
        prog_free(prog);
        exit(0);
    }
    int status = 0;
    cr_assert_neq(waitpid(pid1, &status, 0), -1);
    cr_assert(WIFEXITED(status));
    cr_assert_eq(WEXITSTATUS(status), 6);

    pid_t pid2 = fork();
    cr_assert_neq(pid2, -1);
    if (pid2 == 0) {
        ASTStmt** stmts = malloc(sizeof(ASTStmt*));
        stmts[0]        = stmt_new_expr(expr_new_binary(expr_new_int(5, 1), OP_PLUS, expr_new_string("text", 1), 1), 1);
        ASTProgram* prog = make_main_with_stmts(stmts, 1, 1);
        semantics_analyze(prog);
        prog_free(prog);
        exit(0);
    }
    cr_assert_neq(waitpid(pid2, &status, 0), -1);
    cr_assert(WIFEXITED(status));
    cr_assert_eq(WEXITSTATUS(status), 6);

    ASTStmt** stmts = malloc(sizeof(ASTStmt*));
    cr_assert_not_null(stmts);
    stmts[0] = stmt_new_expr(expr_new_unary(OP_NEG, expr_new_string("abc", 1), 1), 1);

    ASTProgram* prog = make_main_with_stmts(stmts, 1, 1);
    semantics_analyze(prog);
    prog_free(prog);
}

Test(sem_types_and_inference_suite, non_boolean_condition, .exit_code = 6) {
    pid_t pid = fork();
    cr_assert_neq(pid, -1);
    if (pid == 0) {
        ASTStmt** stmts  = malloc(sizeof(ASTStmt*));
        stmts[0]         = stmt_new_if(expr_new_int(1, 1), block_new(0, NULL), NULL, 1);
        ASTProgram* prog = make_main_with_stmts(stmts, 1, 1);
        semantics_analyze(prog);
        prog_free(prog);
        exit(0);
    }
    int status = 0;
    cr_assert_neq(waitpid(pid, &status, 0), -1);
    cr_assert(WIFEXITED(status));
    cr_assert_eq(WEXITSTATUS(status), 6);

    ASTStmt** stmts = malloc(sizeof(ASTStmt*));
    cr_assert_not_null(stmts);
    stmts[0] = stmt_new_while(expr_new_string("true", 1), block_new(0, NULL), 1);

    ASTProgram* prog = make_main_with_stmts(stmts, 1, 1);
    semantics_analyze(prog);
    prog_free(prog);
}

Test(sem_types_and_inference_suite, wrong_argument_count, .exit_code = 5) {
    pid_t pid = fork();
    cr_assert_neq(pid, -1);
    if (pid == 0) {
        Expr** args      = malloc(sizeof(Expr*));
        args[0]          = expr_new_string("a", 1);
        ASTStmt** stmts  = malloc(sizeof(ASTStmt*));
        stmts[0]         = stmt_new_expr(expr_new_func("ord", args, 1, 1), 1);
        ASTProgram* prog = make_main_with_stmts(stmts, 1, 1);
        semantics_analyze(prog);
        prog_free(prog);
        exit(0);
    }
    int status = 0;
    cr_assert_neq(waitpid(pid, &status, 0), -1);
    cr_assert(WIFEXITED(status));
    cr_assert_eq(WEXITSTATUS(status), 5);

    Expr** args = malloc(2 * sizeof(Expr*));
    cr_assert_not_null(args);
    args[0] = expr_new_int(65, 1);
    args[1] = expr_new_int(1, 1);

    ASTStmt** stmts = malloc(sizeof(ASTStmt*));
    cr_assert_not_null(stmts);
    stmts[0] = stmt_new_expr(expr_new_func("chr", args, 2, 1), 1);

    ASTProgram* prog = make_main_with_stmts(stmts, 1, 1);
    semantics_analyze(prog);
    prog_free(prog);
}

Test(sem_types_and_inference_suite, wrong_argument_type, .exit_code = 5) {
    ASTStmt** stmts = malloc(2 * sizeof(ASTStmt*));
    cr_assert_not_null(stmts);
    stmts[0] = stmt_new_decl(true, "d", TYPE_DOUBLE, expr_new_double(65.5, 1), 1);

    Expr** args = malloc(sizeof(Expr*));
    cr_assert_not_null(args);
    args[0]  = expr_new_id("d", 2);
    stmts[1] = stmt_new_expr(expr_new_func("chr", args, 1, 2), 2);

    ASTProgram* prog = make_main_with_stmts(stmts, 2, 1);
    semantics_analyze(prog);
    prog_free(prog);
}

Test(sem_types_and_inference_suite, missing_return_value_in_typed_func, .exit_code = 6) {
    ASTStmt** foo_stmts = malloc(sizeof(ASTStmt*));
    cr_assert_not_null(foo_stmts);
    foo_stmts[0] = stmt_new_return_value(NULL, 1);

    ASTFunc** funcs = malloc(2 * sizeof(ASTFunc*));
    cr_assert_not_null(funcs);
    funcs[0] = make_empty_main(1);
    funcs[1] = func_new(false, strdup("foo"), NULL, 0, TYPE_INT, block_new(1, foo_stmts), 1);

    ASTProgram* prog = prog_new(funcs, 2);
    semantics_analyze(prog);
    prog_free(prog);
}

Test(sem_types_and_inference_suite, builtin_any_parameter_accepts_all_types) {
    ASTStmt** stmts = malloc(8 * sizeof(ASTStmt*));
    cr_assert_not_null(stmts);

    Expr** p1 = malloc(sizeof(Expr*));
    p1[0]     = expr_new_int(1, 1);
    stmts[0]  = stmt_new_expr(expr_new_func("print", p1, 1, 1), 1);

    Expr** p2 = malloc(sizeof(Expr*));
    p2[0]     = expr_new_double(2.5, 2);
    stmts[1]  = stmt_new_expr(expr_new_func("print", p2, 1, 2), 2);

    Expr** p3 = malloc(sizeof(Expr*));
    p3[0]     = expr_new_string("hi", 3);
    stmts[2]  = stmt_new_expr(expr_new_func("print", p3, 1, 3), 3);

    Expr** p4 = malloc(sizeof(Expr*));
    p4[0]     = expr_new_unit(4);
    stmts[3]  = stmt_new_expr(expr_new_func("print", p4, 1, 4), 4);

    Expr** t1 = malloc(sizeof(Expr*));
    t1[0]     = expr_new_int(1, 5);
    stmts[4]  = stmt_new_expr(expr_new_func("toStr", t1, 1, 5), 5);

    Expr** t2 = malloc(sizeof(Expr*));
    t2[0]     = expr_new_double(2.5, 6);
    stmts[5]  = stmt_new_expr(expr_new_func("toStr", t2, 1, 6), 6);

    Expr** t3 = malloc(sizeof(Expr*));
    t3[0]     = expr_new_string("hi", 7);
    stmts[6]  = stmt_new_expr(expr_new_func("toStr", t3, 1, 7), 7);

    Expr** t4 = malloc(sizeof(Expr*));
    t4[0]     = expr_new_unit(8);
    stmts[7]  = stmt_new_expr(expr_new_func("toStr", t4, 1, 8), 8);

    ASTProgram* prog = make_main_with_stmts(stmts, 8, 1);
    cr_assert(semantics_analyze(prog));
    prog_free(prog);
}

/* ========================================================================= */
/* TestSuite: sem_mutability_suite                                           */
/* ========================================================================= */

Test(sem_mutability_suite, assign_to_val, .exit_code = 7) {
    ASTStmt** stmts = malloc(2 * sizeof(ASTStmt*));
    cr_assert_not_null(stmts);
    stmts[0] = stmt_new_decl(false, "x", TYPE_UNKNOWN, expr_new_int(10, 1), 1);
    stmts[1] = stmt_new_assign("x", expr_new_int(20, 2), 2);

    ASTProgram* prog = make_main_with_stmts(stmts, 2, 1);
    semantics_analyze(prog);
    prog_free(prog);
}

Test(sem_mutability_suite, assign_to_function_parameter, .exit_code = 7) {
    ASTStmt** foo_stmts = malloc(sizeof(ASTStmt*));
    cr_assert_not_null(foo_stmts);
    foo_stmts[0] = stmt_new_assign("p", expr_new_int(5, 2), 2);

    ASTFunc** funcs = malloc(2 * sizeof(ASTFunc*));
    cr_assert_not_null(funcs);
    funcs[0] = make_empty_main(1);
    funcs[1] = func_new(false, strdup("foo"), make_params_1("p", TYPE_INT), 1, TYPE_UNIT, block_new(1, foo_stmts), 1);

    ASTProgram* prog = prog_new(funcs, 2);
    semantics_analyze(prog);
    prog_free(prog);
}

Test(sem_mutability_suite, assign_to_var_allowed) {
    ASTStmt** stmts = malloc(2 * sizeof(ASTStmt*));
    cr_assert_not_null(stmts);
    stmts[0] = stmt_new_decl(true, "x", TYPE_DOUBLE, expr_new_double(1.0, 1), 1);
    stmts[1] = stmt_new_assign("x", expr_new_int(5, 2), 2);

    ASTProgram* prog = make_main_with_stmts(stmts, 2, 1);
    cr_assert(semantics_analyze(prog));
    prog_free(prog);
}

/* ========================================================================= */
/* TestSuite: sem_edge_cases_suite                                           */
/* ========================================================================= */

Test(sem_edge_cases_suite, assign_bool_expression_to_var, .exit_code = 6) {
    Expr*     cmp   = expr_new_binary(expr_new_int(5, 1), OP_LT, expr_new_int(10, 1), 1);
    ASTStmt** stmts = malloc(sizeof(ASTStmt*));
    cr_assert_not_null(stmts);
    stmts[0] = stmt_new_decl(true, "flag", TYPE_UNKNOWN, cmp, 1);

    ASTProgram* prog = make_main_with_stmts(stmts, 1, 1);
    semantics_analyze(prog);
    prog_free(prog);
}

Test(sem_edge_cases_suite, infer_bool_as_function_return_type, .exit_code = 6) {
    Expr*     cmp      = expr_new_binary(expr_new_id("x", 1), OP_GT, expr_new_int(0, 1), 1);
    ASTStmt** fn_stmts = malloc(sizeof(ASTStmt*));
    cr_assert_not_null(fn_stmts);
    fn_stmts[0] = stmt_new_expr(cmp, 1);

    ASTFunc** funcs = malloc(2 * sizeof(ASTFunc*));
    cr_assert_not_null(funcs);
    funcs[0] = make_empty_main(1);
    funcs[1] =
        func_new(false, strdup("isPos"), make_params_1("x", TYPE_INT), 1, TYPE_UNKNOWN, block_new(1, fn_stmts), 1);

    ASTProgram* prog = prog_new(funcs, 2);
    semantics_analyze(prog);
    prog_free(prog);
}

Test(sem_edge_cases_suite, uninitialized_var_used_in_own_initializer, .exit_code = 3) {
    Expr*     add   = expr_new_binary(expr_new_id("x", 1), OP_PLUS, expr_new_int(1, 1), 1);
    ASTStmt** stmts = malloc(sizeof(ASTStmt*));
    cr_assert_not_null(stmts);
    stmts[0] = stmt_new_decl(true, "x", TYPE_UNKNOWN, add, 1);

    ASTProgram* prog = make_main_with_stmts(stmts, 1, 1);
    semantics_analyze(prog);
    prog_free(prog);
}

Test(sem_edge_cases_suite, shadowing_self_initialization) {
    ASTStmt* outer_decl = stmt_new_decl(true, "x", TYPE_UNKNOWN, expr_new_int(10, 1), 1);

    Expr*    rhs_x = expr_new_id("x", 3);
    ASTStmt* inner_decl =
        stmt_new_decl(true, "x", TYPE_UNKNOWN, expr_new_binary(rhs_x, OP_PLUS, expr_new_int(5, 3), 3), 3);

    ASTStmt** then_stmts = malloc(sizeof(ASTStmt*));
    cr_assert_not_null(then_stmts);
    then_stmts[0] = inner_decl;

    Expr*    cond    = expr_new_binary(expr_new_id("x", 2), OP_GT, expr_new_int(0, 2), 2);
    ASTStmt* if_stmt = stmt_new_if(cond, block_new(1, then_stmts), NULL, 2);

    ASTStmt** main_stmts = malloc(2 * sizeof(ASTStmt*));
    cr_assert_not_null(main_stmts);
    main_stmts[0] = outer_decl;
    main_stmts[1] = if_stmt;

    ASTProgram* prog = make_main_with_stmts(main_stmts, 2, 1);
    cr_assert(semantics_analyze(prog));

    cr_assert_neq(outer_decl->data.decl.scope_id, inner_decl->data.decl.scope_id);
    cr_assert_eq(rhs_x->data.id.scope_id, outer_decl->data.decl.scope_id);

    prog_free(prog);
}

Test(sem_edge_cases_suite, cyclic_type_inference_without_return_type, .exit_code = 6) {
    Expr** g_args = malloc(sizeof(Expr*));
    cr_assert_not_null(g_args);
    g_args[0]         = expr_new_id("n", 1);
    ASTStmt** f_stmts = malloc(sizeof(ASTStmt*));
    cr_assert_not_null(f_stmts);
    f_stmts[0] = stmt_new_expr(expr_new_func("g", g_args, 1, 1), 1);

    Expr** f_args = malloc(sizeof(Expr*));
    cr_assert_not_null(f_args);
    f_args[0]         = expr_new_id("n", 2);
    ASTStmt** g_stmts = malloc(sizeof(ASTStmt*));
    cr_assert_not_null(g_stmts);
    g_stmts[0] = stmt_new_expr(expr_new_func("f", f_args, 1, 2), 2);

    ASTFunc** funcs = malloc(3 * sizeof(ASTFunc*));
    cr_assert_not_null(funcs);
    funcs[0] = make_empty_main(1);
    funcs[1] = func_new(false, strdup("f"), make_params_1("n", TYPE_INT), 1, TYPE_UNKNOWN, block_new(1, f_stmts), 1);
    funcs[2] = func_new(false, strdup("g"), make_params_1("n", TYPE_INT), 1, TYPE_UNKNOWN, block_new(1, g_stmts), 2);

    ASTProgram* prog = prog_new(funcs, 3);
    semantics_analyze(prog);
    prog_free(prog);
}

Test(sem_edge_cases_suite, forward_call_to_inferred_function) {
    Expr** b_args = malloc(sizeof(Expr*));
    cr_assert_not_null(b_args);
    b_args[0]         = expr_new_int(2, 1);
    ASTStmt** a_stmts = malloc(sizeof(ASTStmt*));
    cr_assert_not_null(a_stmts);
    a_stmts[0]    = stmt_new_return_value(expr_new_func("b", b_args, 1, 1), 1);
    ASTFunc* a_fn = func_new(false, strdup("a"), NULL, 0, TYPE_INT, block_new(1, a_stmts), 1);

    ASTStmt** b_stmts = malloc(sizeof(ASTStmt*));
    cr_assert_not_null(b_stmts);
    b_stmts[0] = stmt_new_expr(expr_new_binary(expr_new_id("x", 2), OP_MUL, expr_new_int(10, 2), 2), 2);
    ASTFunc* b_fn =
        func_new(false, strdup("b"), make_params_1("x", TYPE_INT), 1, TYPE_UNKNOWN, block_new(1, b_stmts), 2);

    ASTFunc** funcs = malloc(3 * sizeof(ASTFunc*));
    cr_assert_not_null(funcs);
    funcs[0] = make_empty_main(1);
    funcs[1] = a_fn;
    funcs[2] = b_fn;

    ASTProgram* prog = prog_new(funcs, 3);
    cr_assert(semantics_analyze(prog));
    prog_free(prog);
}

Test(sem_edge_cases_suite, dead_code_semantic_check, .exit_code = 6) {
    ASTStmt** f_stmts = malloc(2 * sizeof(ASTStmt*));
    cr_assert_not_null(f_stmts);
    f_stmts[0] = stmt_new_return_value(expr_new_int(1, 1), 1);
    f_stmts[1] = stmt_new_decl(true, "x", TYPE_INT, expr_new_string("chyba", 2), 2);

    ASTFunc** funcs = malloc(2 * sizeof(ASTFunc*));
    cr_assert_not_null(funcs);
    funcs[0] = make_empty_main(1);
    funcs[1] = func_new(false, strdup("f"), NULL, 0, TYPE_INT, block_new(2, f_stmts), 1);

    ASTProgram* prog = prog_new(funcs, 2);
    semantics_analyze(prog);
    prog_free(prog);
}

Test(sem_edge_cases_suite, branch_return_type_mismatch, .exit_code = 6) {
    ASTStmt** then_stmts = malloc(sizeof(ASTStmt*));
    cr_assert_not_null(then_stmts);
    then_stmts[0] = stmt_new_return_value(expr_new_int(1, 2), 2);

    ASTStmt** else_stmts = malloc(sizeof(ASTStmt*));
    cr_assert_not_null(else_stmts);
    else_stmts[0] = stmt_new_return_value(expr_new_string("chyba", 4), 4);

    Expr*    cond    = expr_new_binary(expr_new_id("x", 1), OP_GT, expr_new_int(0, 1), 1);
    ASTStmt* if_stmt = stmt_new_if(cond, block_new(1, then_stmts), block_new(1, else_stmts), 1);

    ASTStmt** f_stmts = malloc(sizeof(ASTStmt*));
    cr_assert_not_null(f_stmts);
    f_stmts[0] = if_stmt;

    ASTFunc** funcs = malloc(2 * sizeof(ASTFunc*));
    cr_assert_not_null(funcs);
    funcs[0] = make_empty_main(1);
    funcs[1] = func_new(false, strdup("f"), make_params_1("x", TYPE_INT), 1, TYPE_INT, block_new(1, f_stmts), 1);

    ASTProgram* prog = prog_new(funcs, 2);
    semantics_analyze(prog);
    prog_free(prog);
}

Test(sem_edge_cases_suite, discard_non_unit_function_return_value) {
    ASTStmt** stmts = malloc(sizeof(ASTStmt*));
    cr_assert_not_null(stmts);
    stmts[0] = stmt_new_expr(expr_new_func("readInt", NULL, 0, 1), 1);

    ASTProgram* prog = make_main_with_stmts(stmts, 1, 1);
    cr_assert(semantics_analyze(prog));
    prog_free(prog);
}
