/*
    Autor Matyáš Poledňák

    Prompt for AI:
    You have predefined declarations of test functions written with library criterion.
    Fill the body of those functions as theirs names tell you to.
    Use functions from symtable.h module.
    You can also use symtable_internal.h module where is symtable struct declaration

    Model: GPT-6 - Luna (Copilot)

    Test cases jsem navrhl a probral s Google gemini 3 flash extended medium effort
*/

#include "../include/symbol_data.h"
#include "../include/symtable.h"
#include "../src/symtable_internal.h"
#include <criterion/criterion.h>
#include <criterion/hooks.h>
#include <criterion/internal/assert.h>
#include <criterion/internal/test.h>

#define ARR_LEN(arr) (sizeof((arr)) / sizeof(arr[0]))

static Symtable* test_symtable;

static void setup_symtable(void) {
    test_symtable = symtable_init();
    cr_assert_not_null(test_symtable, "symtable_init() must return a valid pointer");
}

static void teardown_tree(void) {
    symtable_free(test_symtable);
    test_symtable = NULL;
}

TestSuite(symtable_lifecycle);
TestSuite(symtable_var_suite, .init = setup_symtable, .fini = teardown_tree);
TestSuite(symtable_func_suite, .init = setup_symtable, .fini = teardown_tree);
TestSuite(symtable_delete_suite, .init = setup_symtable, .fini = teardown_tree);
TestSuite(symtable_null_inputs_suite, .init = setup_symtable, .fini = teardown_tree);

Test(symtable_lifecycle, init_valid) {
    Symtable* symtable = symtable_init();
    cr_assert_not_null(symtable);

    symtable_free(symtable);
}

Test(symtable_lifecycle, free_empty) {
    Symtable* symtable = symtable_init();
    cr_assert_not_null(symtable);
    symtable_free(symtable);
}

Test(symtable_lifecycle, free_null) {
    symtable_free(NULL);
}

Test(symtable_var_suite, insert_valid) {
    VarAttrib test_attr = {.data_type = TYPE_INT, .defined = true, .modifiable = false};

    bool res = symtable_insert_var(test_symtable, "test", test_attr);

    cr_assert(res, "In case of inserting valid record, symtable should return true");
}

Test(symtable_var_suite, insert_multiple) {
    static const char* names[]   = {"first", "second", "third", "fourth", "fifth"};
    VarAttrib          test_attr = {.data_type = TYPE_INT, .defined = true, .modifiable = false};

    for (size_t i = 0; i < ARR_LEN(names); i++) {
        cr_assert(symtable_insert_var(test_symtable, names[i], test_attr));
    }

    cr_expect_eq(test_symtable->size, 5, "After adding 5 records, symtable size should've been 5. Actual size -> %d",
                 test_symtable->size);
}

Test(symtable_var_suite, insert_var_search) {
    VarAttrib test_attr = {.data_type = TYPE_DOUBLE, .defined = false, .modifiable = true};

    cr_assert(symtable_insert_var(test_symtable, "value", test_attr));
    SymbolData* result = symtable_search(test_symtable, "value");

    cr_assert_not_null(result);
    cr_assert_eq(result->symbol_type, TYPE_VAR);
    cr_assert_eq(result->SymbolAttrib.var_attrib.data_type, TYPE_DOUBLE);
    cr_assert_not(result->SymbolAttrib.var_attrib.defined);
    cr_assert(result->SymbolAttrib.var_attrib.modifiable);
}

Test(symtable_var_suite, insert_var_duplicate) {
    VarAttrib original    = {.data_type = TYPE_INT, .defined = true, .modifiable = false};
    VarAttrib replacement = {.data_type = TYPE_STR, .defined = false, .modifiable = true};

    cr_assert(symtable_insert_var(test_symtable, "duplicate", original));
    cr_assert_not(symtable_insert_var(test_symtable, "duplicate", replacement));
    cr_assert_eq(test_symtable->size, 1);

    SymbolData* result = symtable_search(test_symtable, "duplicate");
    cr_assert_not_null(result);
    cr_assert_eq(result->SymbolAttrib.var_attrib.data_type, TYPE_INT);
    cr_assert(result->SymbolAttrib.var_attrib.defined);
    cr_assert_not(result->SymbolAttrib.var_attrib.modifiable);
}

Test(symtable_var_suite, modify_via_search) {
    VarAttrib test_attr = {.data_type = TYPE_INT, .defined = false, .modifiable = true};

    cr_assert(symtable_insert_var(test_symtable, "mutable", test_attr));
    SymbolData* result = symtable_search(test_symtable, "mutable");
    cr_assert_not_null(result);

    result->SymbolAttrib.var_attrib.data_type  = TYPE_STR;
    result->SymbolAttrib.var_attrib.defined    = true;
    result->SymbolAttrib.var_attrib.modifiable = false;

    result = symtable_search(test_symtable, "mutable");
    cr_assert_not_null(result);
    cr_assert_eq(result->SymbolAttrib.var_attrib.data_type, TYPE_STR);
    cr_assert(result->SymbolAttrib.var_attrib.defined);
    cr_assert_not(result->SymbolAttrib.var_attrib.modifiable);
}

Test(symtable_func_suite, insert_valid) {
    FuncAttrib test_attr = {.param_cnt = 0, .return_type = TYPE_UNIT, .params = NULL};

    cr_assert(symtable_insert_func(test_symtable, "main", test_attr));
    cr_assert_eq(test_symtable->size, 1);
}

Test(symtable_func_suite, insert_func_search) {
    FuncAttrib test_attr = {.param_cnt = 0, .return_type = TYPE_DOUBLE, .params = NULL};

    cr_assert(symtable_insert_func(test_symtable, "calculate", test_attr));
    SymbolData* result = symtable_search(test_symtable, "calculate");

    cr_assert_not_null(result);
    cr_assert_eq(result->symbol_type, TYPE_FUNC);
    cr_assert_eq(result->SymbolAttrib.func_attrib.param_cnt, 0);
    cr_assert_eq(result->SymbolAttrib.func_attrib.return_type, TYPE_DOUBLE);
    cr_assert_null(result->SymbolAttrib.func_attrib.params);
}

Test(symtable_func_suite, insert_func_duplicate) {
    FuncAttrib original    = {.param_cnt = 0, .return_type = TYPE_INT, .params = NULL};
    FuncAttrib replacement = {.param_cnt = 0, .return_type = TYPE_STR, .params = NULL};

    cr_assert(symtable_insert_func(test_symtable, "duplicate", original));
    cr_assert_not(symtable_insert_func(test_symtable, "duplicate", replacement));
    cr_assert_eq(test_symtable->size, 1);

    SymbolData* result = symtable_search(test_symtable, "duplicate");
    cr_assert_not_null(result);
    cr_assert_eq(result->symbol_type, TYPE_FUNC);
    cr_assert_eq(result->SymbolAttrib.func_attrib.return_type, TYPE_INT);
}

Test(symtable_func_suite, modify_via_search) {
    FuncAttrib test_attr = {.param_cnt = 0, .return_type = TYPE_INT, .params = NULL};

    cr_assert(symtable_insert_func(test_symtable, "callable", test_attr));
    SymbolData* result = symtable_search(test_symtable, "callable");
    cr_assert_not_null(result);

    result->SymbolAttrib.func_attrib.return_type = TYPE_STR;

    result = symtable_search(test_symtable, "callable");
    cr_assert_not_null(result);
    cr_assert_eq(result->SymbolAttrib.func_attrib.return_type, TYPE_STR);
}

Test(symtable_delete_suite, delete_existing_var) {
    VarAttrib test_attr = {.data_type = TYPE_INT, .defined = true, .modifiable = true};

    cr_assert(symtable_insert_var(test_symtable, "value", test_attr));
    symtable_delete(test_symtable, "value");

    cr_assert_null(symtable_search(test_symtable, "value"));
    cr_assert_eq(test_symtable->size, 0);
}

Test(symtable_delete_suite, delete_existing_func) {
    FuncAttrib test_attr = {.param_cnt = 0, .return_type = TYPE_UNIT, .params = NULL};

    cr_assert(symtable_insert_func(test_symtable, "call", test_attr));
    symtable_delete(test_symtable, "call");

    cr_assert_null(symtable_search(test_symtable, "call"));
    cr_assert_eq(test_symtable->size, 0);
}

Test(symtable_delete_suite, delete_non_existent) {
    VarAttrib test_attr = {.data_type = TYPE_INT, .defined = true, .modifiable = false};

    cr_assert(symtable_insert_var(test_symtable, "present", test_attr));
    symtable_delete(test_symtable, "absent");

    cr_assert_not_null(symtable_search(test_symtable, "present"));
    cr_assert_eq(test_symtable->size, 1);
}

Test(symtable_delete_suite, delete_null) {
    symtable_delete(test_symtable, NULL);

    cr_assert_eq(test_symtable->size, 0);
}

Test(symtable_delete_suite, delete_all) {
    static const char* names[]   = {"alpha", "bravo", "charlie", "delta"};
    VarAttrib          test_attr = {.data_type = TYPE_INT, .defined = true, .modifiable = false};

    for (size_t i = 0; i < ARR_LEN(names); i++) {
        cr_assert(symtable_insert_var(test_symtable, names[i], test_attr));
    }

    for (size_t i = 0; i < ARR_LEN(names); i++) {
        symtable_delete(test_symtable, names[i]);
        cr_expect_null(symtable_search(test_symtable, names[i]));
    }

    cr_assert_eq(test_symtable->size, 0);
}

Test(symtable_delete_suite, delete_and_reinsert) {
    VarAttrib original    = {.data_type = TYPE_INT, .defined = true, .modifiable = false};
    VarAttrib replacement = {.data_type = TYPE_STR, .defined = false, .modifiable = true};

    cr_assert(symtable_insert_var(test_symtable, "reusable", original));
    symtable_delete(test_symtable, "reusable");
    cr_assert_eq(test_symtable->size, 0);
    cr_assert(symtable_insert_var(test_symtable, "reusable", replacement));

    SymbolData* result = symtable_search(test_symtable, "reusable");
    cr_assert_not_null(result);
    cr_assert_eq(result->SymbolAttrib.var_attrib.data_type, TYPE_STR);
    cr_assert_eq(test_symtable->size, 1);
}

Test(symtable_null_inputs_suite, insert_var_null_symtable) {
    VarAttrib test_attr = {.data_type = TYPE_INT, .defined = true, .modifiable = false};

    cr_assert_not(symtable_insert_var(NULL, "value", test_attr));
}

Test(symtable_null_inputs_suite, insert_func_null_symtable) {
    FuncAttrib test_attr = {.param_cnt = 0, .return_type = TYPE_UNIT, .params = NULL};

    cr_assert_not(symtable_insert_func(NULL, "call", test_attr));
}

Test(symtable_null_inputs_suite, insert_var_null_name) {
    VarAttrib test_attr = {.data_type = TYPE_INT, .defined = true, .modifiable = false};

    cr_assert_not(symtable_insert_var(test_symtable, NULL, test_attr));
}

Test(symtable_null_inputs_suite, insert_func_null_name) {
    FuncAttrib test_attr = {.param_cnt = 0, .return_type = TYPE_UNIT, .params = NULL};

    cr_assert_not(symtable_insert_func(test_symtable, NULL, test_attr));
}

Test(symtable_null_inputs_suite, search_var_null_symtable) {
    cr_assert_null(symtable_search(NULL, "value"));
}

Test(symtable_null_inputs_suite, search_func_null_symtable) {
    cr_assert_null(symtable_search(NULL, "call"));
}

Test(symtable_null_inputs_suite, search_var_null_name) {
    cr_assert_null(symtable_search(test_symtable, NULL));
}

Test(symtable_null_inputs_suite, search_func_null_name) {
    cr_assert_null(symtable_search(test_symtable, NULL));
}

Test(symtable_null_inputs_suite, delete_null_symtable) {
    symtable_delete(NULL, "value");

    cr_assert_eq(test_symtable->size, 0);
}

Test(symtable_null_inputs_suite, delete_null_name) {
    symtable_delete(test_symtable, NULL);

    cr_assert_eq(test_symtable->size, 0);
}
