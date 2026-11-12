/*

Ai prompt:
    You have predefined declarations of test functions written with library criterion.
    Fill the body of those functions as theirs names tell you to.
    Use functions from scope_manager.h module.
    You can also use scope_manager_internal.h module where is Scope and ScopeManager structs declared.

    Autor: Matyáš Poledňák
*/

#include "../src/scope_manager_internal.h"
#include "../src/symtable_internal.h"
#include "scope_manager.h"
#include "symtable.h"
#include <criterion/criterion.h>

static ScopeManager test_scope_manager;
static Symtable*    test_glob_table;

static void setup_scope_manager(void) {
    test_glob_table = symtable_init();
    cr_assert_not_null(test_glob_table, "symtable_init() must return a valid pointer");
    cr_assert(scope_manager_init(&test_scope_manager, test_glob_table));
    test_scope_manager.depth = 0;
}

static void teardown_scope_manager(void) {
    while (test_scope_manager.depth > 0) {
        scope_exit(&test_scope_manager);
    }

    symtable_free(test_glob_table);

    test_glob_table          = NULL;
    test_scope_manager.top   = NULL;
    test_scope_manager.depth = 0;
}

TestSuite(scope_lifecycle_suite);
TestSuite(scope_stack_suite, .init = setup_scope_manager, .fini = teardown_scope_manager);
TestSuite(scope_var_suite, .init = setup_scope_manager, .fini = teardown_scope_manager);
TestSuite(scope_func_suite, .init = setup_scope_manager, .fini = teardown_scope_manager);
TestSuite(scope_lookup_suite, .init = setup_scope_manager, .fini = teardown_scope_manager);
TestSuite(scope_null_inputs_suite, .init = setup_scope_manager, .fini = teardown_scope_manager);

Test(scope_lifecycle_suite, init_valid) {
    Symtable* glob_table = symtable_init();
    cr_assert_not_null(glob_table);

    ScopeManager scope_manager;
    cr_assert(scope_manager_init(&scope_manager, glob_table), "scope_manager_init() must return true for valid inputs");

    cr_expect_eq(scope_manager.depth, 0, "After initialization, depth should be 0");
    cr_expect_not_null(scope_manager.global_table, "After initialization, global_table should not be NULL");
    cr_expect_null(scope_manager.top, "After initialization, top should be NULL");

    symtable_free(glob_table);
}

Test(scope_lifecycle_suite, init_null_manager) {
    Symtable* glob_table = symtable_init();
    cr_assert_not_null(glob_table);

    cr_assert_not(scope_manager_init(NULL, glob_table),
                  "Passing a NULL pointer as the scope manager should return false");

    symtable_free(glob_table);
}

Test(scope_lifecycle_suite, init_null_global_table) {
    ScopeManager scope_manager;
    cr_assert_not(scope_manager_init(&scope_manager, NULL),
                  "Passing a NULL pointer as the global table should return false");
}

Test(scope_stack_suite, enter_single_scope) {
    cr_assert_eq(scope_enter(&test_scope_manager), 1);
    cr_expect_eq(test_scope_manager.depth, 1);
    cr_expect_not_null(test_scope_manager.top);
    cr_expect_null(test_scope_manager.top->parent);
}

Test(scope_stack_suite, enter_nested_scopes) {
    cr_assert_eq(scope_enter(&test_scope_manager), 1);
    Scope* outer_scope = test_scope_manager.top;

    cr_assert_eq(scope_enter(&test_scope_manager), 2);
    cr_expect_eq(test_scope_manager.depth, 2);
    cr_expect_not_null(test_scope_manager.top);
    cr_expect_eq(test_scope_manager.top->parent, outer_scope);
}

Test(scope_stack_suite, exit_single_scope) {
    cr_assert_eq(scope_enter(&test_scope_manager), 1);
    cr_expect_eq(scope_exit(&test_scope_manager), 0);
    cr_expect_eq(test_scope_manager.depth, 0);
    cr_expect_null(test_scope_manager.top);
}

Test(scope_stack_suite, exit_nested_scopes) {
    cr_assert_eq(scope_enter(&test_scope_manager), 1);
    Scope* outer_scope = test_scope_manager.top;
    cr_assert_eq(scope_enter(&test_scope_manager), 2);

    cr_expect_eq(scope_exit(&test_scope_manager), 1);
    cr_expect_eq(test_scope_manager.depth, 1);
    cr_expect_eq(test_scope_manager.top, outer_scope);
    cr_expect_eq(scope_exit(&test_scope_manager), 0);
    cr_expect_null(test_scope_manager.top);
}

Test(scope_stack_suite, exit_empty_stack) {
    cr_expect_eq(scope_exit(&test_scope_manager), -1);
    cr_expect_eq(test_scope_manager.depth, 0);
    cr_expect_null(test_scope_manager.top);
}

Test(scope_var_suite, insert_global_var) {
    VarAttrib attr = {.data_type = TYPE_INT, .defined = true, .modifiable = false};

    cr_assert(scope_insert_var(&test_scope_manager, "global", attr));
    cr_expect_eq(test_glob_table->size, 1);
    cr_expect_null(test_scope_manager.top);

    SymbolData* symbol = scope_get_symbol(&test_scope_manager, "global");
    cr_assert_not_null(symbol);
    cr_expect_eq(symbol->symbol_type, TYPE_VAR);
    cr_expect_eq(symbol->SymbolAttrib.var_attrib.data_type, TYPE_INT);
}

Test(scope_var_suite, insert_local_var) {
    VarAttrib attr = {.data_type = TYPE_DOUBLE, .defined = false, .modifiable = true};
    cr_assert_eq(scope_enter(&test_scope_manager), 1);

    cr_assert(scope_insert_var(&test_scope_manager, "local", attr));
    cr_expect_eq(test_scope_manager.top->scope_symtable->size, 1);
    cr_expect_eq(test_glob_table->size, 0);

    SymbolData* symbol = scope_get_symbol(&test_scope_manager, "local");
    cr_assert_not_null(symbol);
    cr_expect_eq(symbol->SymbolAttrib.var_attrib.data_type, TYPE_DOUBLE);
    cr_expect_not(symbol->SymbolAttrib.var_attrib.defined);
    cr_expect(symbol->SymbolAttrib.var_attrib.modifiable);
}

Test(scope_var_suite, insert_duplicate_var_same_scope) {
    VarAttrib first  = {.data_type = TYPE_INT, .defined = true, .modifiable = false};
    VarAttrib second = {.data_type = TYPE_STR, .defined = false, .modifiable = true};
    cr_assert_eq(scope_enter(&test_scope_manager), 1);

    cr_assert(scope_insert_var(&test_scope_manager, "duplicate", first));
    cr_expect_not(scope_insert_var(&test_scope_manager, "duplicate", second));
    cr_expect_eq(test_scope_manager.top->scope_symtable->size, 1);
    cr_expect_eq(scope_get_symbol(&test_scope_manager, "duplicate")->SymbolAttrib.var_attrib.data_type, TYPE_INT);
}

Test(scope_var_suite, insert_duplicate_var_different_scopes) {
    VarAttrib outer_attr = {.data_type = TYPE_INT, .defined = true, .modifiable = false};
    VarAttrib inner_attr = {.data_type = TYPE_STR, .defined = false, .modifiable = true};
    cr_assert(scope_insert_var(&test_scope_manager, "shadowed", outer_attr));
    cr_assert_eq(scope_enter(&test_scope_manager), 1);

    cr_assert(scope_insert_var(&test_scope_manager, "shadowed", inner_attr));
    cr_expect_eq(test_scope_manager.top->scope_symtable->size, 1);
    cr_expect_eq(test_glob_table->size, 1);
    cr_expect_eq(scope_get_symbol(&test_scope_manager, "shadowed")->SymbolAttrib.var_attrib.data_type, TYPE_STR);
}

Test(scope_func_suite, insert_always_global_func) {
    FuncAttrib attr = {.param_cnt = 0, .return_type = TYPE_UNIT, .params = NULL};
    cr_assert_eq(scope_enter(&test_scope_manager), 1);

    cr_assert(scope_insert_func(&test_scope_manager, "function", attr));
    cr_expect_eq(test_glob_table->size, 1);
    cr_expect_eq(test_scope_manager.top->scope_symtable->size, 0);

    SymbolData* symbol = scope_get_symbol(&test_scope_manager, "function");
    cr_assert_not_null(symbol);
    cr_expect_eq(symbol->symbol_type, TYPE_FUNC);
    cr_expect_eq(symbol->SymbolAttrib.func_attrib.return_type, TYPE_UNIT);
}

Test(scope_func_suite, insert_func_duplicate) {
    FuncAttrib attr = {.param_cnt = 0, .return_type = TYPE_INT, .params = NULL};

    cr_assert(scope_insert_func(&test_scope_manager, "duplicate", attr));
    cr_expect_not(scope_insert_func(&test_scope_manager, "duplicate", attr));
    cr_expect_eq(test_glob_table->size, 1);
}

Test(scope_func_suite, insert_func_var_collision) {
    FuncAttrib func_attr = {.param_cnt = 0, .return_type = TYPE_UNIT, .params = NULL};
    VarAttrib  var_attr  = {.data_type = TYPE_INT, .defined = true, .modifiable = false};

    cr_assert(scope_insert_func(&test_scope_manager, "collision", func_attr));
    cr_expect_not(scope_insert_var(&test_scope_manager, "collision", var_attr));
    cr_expect_eq(scope_get_symbol(&test_scope_manager, "collision")->symbol_type, TYPE_FUNC);
}

Test(scope_func_suite, insert_var_func_collision) {
    FuncAttrib func_attr = {.param_cnt = 0, .return_type = TYPE_UNIT, .params = NULL};
    VarAttrib  var_attr  = {.data_type = TYPE_INT, .defined = true, .modifiable = false};

    cr_assert(scope_insert_var(&test_scope_manager, "collision", var_attr));
    cr_expect_not(scope_insert_func(&test_scope_manager, "collision", func_attr));
    cr_expect_eq(scope_get_symbol(&test_scope_manager, "collision")->symbol_type, TYPE_VAR);
}

Test(scope_lookup_suite, lookup_var_global) {
    VarAttrib attr = {.data_type = TYPE_DOUBLE, .defined = true, .modifiable = true};
    cr_assert(scope_insert_var(&test_scope_manager, "global", attr));

    SymbolData* symbol = scope_get_symbol(&test_scope_manager, "global");
    cr_assert_not_null(symbol);
    cr_expect_eq(symbol->symbol_type, TYPE_VAR);
    cr_expect_eq(symbol->SymbolAttrib.var_attrib.data_type, TYPE_DOUBLE);
}

Test(scope_lookup_suite, lookup_var_local) {
    VarAttrib attr = {.data_type = TYPE_STR, .defined = false, .modifiable = false};
    cr_assert_eq(scope_enter(&test_scope_manager), 1);
    cr_assert(scope_insert_var(&test_scope_manager, "local", attr));

    SymbolData* symbol = scope_get_symbol(&test_scope_manager, "local");
    cr_assert_not_null(symbol);
    cr_expect_eq(symbol->symbol_type, TYPE_VAR);
    cr_expect_eq(symbol->SymbolAttrib.var_attrib.data_type, TYPE_STR);
}

Test(scope_lookup_suite, lookup_var_shadowed) {
    VarAttrib global_attr = {.data_type = TYPE_INT, .defined = true, .modifiable = false};
    VarAttrib local_attr  = {.data_type = TYPE_STR, .defined = false, .modifiable = true};
    cr_assert(scope_insert_var(&test_scope_manager, "value", global_attr));
    cr_assert_eq(scope_enter(&test_scope_manager), 1);
    cr_assert(scope_insert_var(&test_scope_manager, "value", local_attr));

    SymbolData* symbol = scope_get_symbol(&test_scope_manager, "value");
    cr_assert_not_null(symbol);
    cr_expect_eq(symbol->SymbolAttrib.var_attrib.data_type, TYPE_STR);
    cr_expect_not(symbol->SymbolAttrib.var_attrib.defined);
}

Test(scope_lookup_suite, lookup_func_global) {
    FuncAttrib attr = {.param_cnt = 0, .return_type = TYPE_DOUBLE, .params = NULL};
    cr_assert(scope_insert_func(&test_scope_manager, "function", attr));
    cr_assert_eq(scope_enter(&test_scope_manager), 1);

    SymbolData* symbol = scope_get_symbol(&test_scope_manager, "function");
    cr_assert_not_null(symbol);
    cr_expect_eq(symbol->symbol_type, TYPE_FUNC);
    cr_expect_eq(symbol->SymbolAttrib.func_attrib.return_type, TYPE_DOUBLE);
}

Test(scope_lookup_suite, lookup_local_over_global) {
    VarAttrib global_attr = {.data_type = TYPE_INT, .defined = true, .modifiable = false};
    VarAttrib local_attr  = {.data_type = TYPE_DOUBLE, .defined = true, .modifiable = true};
    cr_assert(scope_insert_var(&test_scope_manager, "name", global_attr));
    cr_assert_eq(scope_enter(&test_scope_manager), 1);
    cr_assert(scope_insert_var(&test_scope_manager, "name", local_attr));

    SymbolData* symbol = scope_get_symbol(&test_scope_manager, "name");
    cr_assert_not_null(symbol);
    cr_expect_eq(symbol->SymbolAttrib.var_attrib.data_type, TYPE_DOUBLE);
}

Test(scope_lookup_suite, lookup_parent_scope) {
    VarAttrib attr = {.data_type = TYPE_INT, .defined = true, .modifiable = false};
    cr_assert_eq(scope_enter(&test_scope_manager), 1);
    cr_assert(scope_insert_var(&test_scope_manager, "parent_value", attr));
    cr_assert_eq(scope_enter(&test_scope_manager), 2);

    SymbolData* symbol = scope_get_symbol(&test_scope_manager, "parent_value");
    cr_assert_not_null(symbol);
    cr_expect_eq(symbol->SymbolAttrib.var_attrib.data_type, TYPE_INT);
}

Test(scope_lookup_suite, lookup_nonexistent) {
    cr_expect_null(scope_get_symbol(&test_scope_manager, "missing"));
    cr_assert_eq(scope_enter(&test_scope_manager), 1);
    cr_expect_null(scope_get_symbol(&test_scope_manager, "missing"));
}

Test(scope_lookup_suite, lookup_after_exit) {
    VarAttrib attr = {.data_type = TYPE_INT, .defined = true, .modifiable = false};
    cr_assert_eq(scope_enter(&test_scope_manager), 1);
    cr_assert(scope_insert_var(&test_scope_manager, "temporary", attr));
    cr_assert_eq(scope_exit(&test_scope_manager), 0);

    cr_expect_null(scope_get_symbol(&test_scope_manager, "temporary"));
}

Test(scope_lookup_suite, lookup_after_exit_parent) {
    VarAttrib attr = {.data_type = TYPE_INT, .defined = true, .modifiable = false};
    cr_assert_eq(scope_enter(&test_scope_manager), 1);
    cr_assert(scope_insert_var(&test_scope_manager, "parent_value", attr));
    cr_assert_eq(scope_enter(&test_scope_manager), 2);
    cr_assert(scope_insert_var(&test_scope_manager, "temporary", attr));
    cr_assert_eq(scope_exit(&test_scope_manager), 1);

    cr_assert_not_null(scope_get_symbol(&test_scope_manager, "parent_value"));
    cr_expect_null(scope_get_symbol(&test_scope_manager, "temporary"));
}

Test(scope_null_inputs_suite, enter_null_manager) {
    cr_expect_eq(scope_enter(NULL), -1);
}

Test(scope_null_inputs_suite, exit_null_manager) {
    cr_expect_eq(scope_exit(NULL), -1);
}

Test(scope_null_inputs_suite, insert_var_null_manager) {
    VarAttrib attr = {.data_type = TYPE_INT, .defined = true, .modifiable = false};
    cr_expect_not(scope_insert_var(NULL, "name", attr));
}

Test(scope_null_inputs_suite, insert_var_null_name) {
    VarAttrib attr = {.data_type = TYPE_INT, .defined = true, .modifiable = false};
    cr_expect_not(scope_insert_var(&test_scope_manager, NULL, attr));
}

Test(scope_null_inputs_suite, insert_func_null_manager) {
    FuncAttrib attr = {.param_cnt = 0, .return_type = TYPE_UNIT, .params = NULL};
    cr_expect_not(scope_insert_func(NULL, "name", attr));
}

Test(scope_null_inputs_suite, insert_func_null_name) {
    FuncAttrib attr = {.param_cnt = 0, .return_type = TYPE_UNIT, .params = NULL};
    cr_expect_not(scope_insert_func(&test_scope_manager, NULL, attr));
}

Test(scope_null_inputs_suite, lookup_var_null_manager) {
    cr_expect_null(scope_get_symbol(NULL, "name"));
}

Test(scope_null_inputs_suite, lookup_var_null_name) {
    cr_expect_null(scope_get_symbol(&test_scope_manager, NULL));
}

Test(scope_null_inputs_suite, lookup_func_null_manager) {
    cr_expect_null(scope_get_symbol(NULL, "name"));
}

Test(scope_null_inputs_suite, lookup_func_null_name) {
    cr_expect_null(scope_get_symbol(&test_scope_manager, NULL));
}

Test(scope_null_inputs_suite, get_symbol_null_manager) {
    cr_expect_null(scope_get_symbol(NULL, "name"));
}

Test(scope_null_inputs_suite, get_symbol_null_name) {
    cr_expect_null(scope_get_symbol(&test_scope_manager, NULL));
}
