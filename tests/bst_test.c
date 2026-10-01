#include <criterion/criterion.h>

#include <criterion/internal/assert.h>
#include <stdlib.h>
#include <string.h>

#include "../include/bst.h"
#include "../src/bst_internal.h"
#include "../include/symtable.h"

/**
    TODO: popis souboru
*/

static BST* test_tree = NULL;
static int* test_data = NULL;

static void test_destroy_func(void* data) {
    free(data);
}

static void setup() {
    test_tree = bst_init();
    test_data = malloc(sizeof(int));
    
    cr_assert_not_null(test_data);
    *test_data = 42;

    cr_assert_not_null(test_tree, "Inicializace selhala...");
    cr_assert_eq(test_tree->num_of_nodes, 0);
    cr_assert_null(test_tree->root);
}

static void teardown() {
    bst_free(test_tree, test_destroy_func);
}

TestSuite(bst_empty_tree_suite, .init = setup, .fini = teardown);

Test(bst_empty_tree_suite, insert_into_empty_tree_valid_key) {
    cr_expect(bst_insert(test_tree, "test", test_data));

    cr_expect(test_tree->root);
    // TODO: zjistit, jaky ma height root
    // cr_expect(test_tree->root->height)

    cr_expect(test_tree->num_of_nodes == 1);
    cr_expect(strcmp(test_tree->root->key, "test") == 0);

    // pretypovani na int
    cr_assert_not_null(test_tree->root->value);
    int* test_tree_value = (int*)test_tree->root->value; 

    cr_expect_eq(*test_tree_value, 42);
}

// pridavani klice NULL
Test(bst_empty_tree_suite, insert_into_empty_tree_invalid_key) {
    cr_expect(!bst_insert(test_tree, NULL, test_data), "Pri neplatnem klici se ocekava vraceni NULL");

    free(test_data);
}

Test(bst_empty_tree_suite, insert_duplicate) {
    cr_assert(bst_insert(test_tree, "test", test_data), "Ocekava se vraceni true");

    cr_expect(!bst_insert(test_tree, "test", test_data), "Ocekava se vraceni false");
}

Test(bst_empty_tree_suite, insert_and_search_valid_search) {
    cr_assert(bst_insert(test_tree, "test", test_data), "Ocekava se vraceni true");

    void* test_tree_data = bst_search(test_tree, "test");
    cr_expect(test_tree_data, "Ocekava se vraceni platne adresy");

    int* casted_data = (int*) test_tree_data;
    cr_expect_eq(*casted_data, 42, "Ocekavana hodnota ulozena ve strome je 42");
}

Test(bst_empty_tree_suite, insert_and_search_invalid_search) {
    cr_assert(bst_insert(test_tree, "test", test_data));

    void* test_tree_data = bst_search(test_tree, "invalid_key");

    cr_expect_null(test_tree_data, "Pri neplatnem klici se ocekava vraceni NULL");
}

// hledani v neplatnem strome
Test(bst_null_tree_suite, invalid_tree_search) {
    BST* invalid_tree = NULL;

    cr_expect_null(bst_search(invalid_tree, "smth"));
}

// vkladani do neplatneho stromu
Test(bst_null_tree_suite, invalid_tree_insert) {
    int* local_data = malloc(sizeof(int));
    cr_assert_not_null(test_data);
    *local_data = 42;

    cr_expect(!bst_insert(NULL, "smth", local_data));

    free(local_data);
}

// Delete na prazdno
Test(bst_empty_tree_suite, delete_empty) {
    cr_expect(!bst_delete(test_tree, "test", test_destroy_func));
}

// Testuje se dvoji free
Test(bst_special_cases_suite, double_free) {
    test_tree = bst_init();
    cr_assert_not_null(test_tree);

    
    bst_free(test_tree, test_destroy_func);
    bst_free(NULL, test_destroy_func);
}

// Testuje se ohlidani validniho ukazatele na funkci
Test(bst_special_cases_suite, non_valid_func) {
    test_tree = bst_init();
    cr_assert_not_null(test_tree);
    
    bst_free(test_tree, NULL);

    free(test_tree);
}