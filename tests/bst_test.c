#include <criterion/criterion.h>

<<<<<<< Updated upstream
#include <criterion/internal/assert.h>
=======
#include <stdio.h>
>>>>>>> Stashed changes
#include <stdlib.h>
#include <string.h>

#include "../include/bst.h"
#include "../src/bst_internal.h"
<<<<<<< Updated upstream
#include "../include/symtable.h"
=======
>>>>>>> Stashed changes

#define ARR_LEN(arr) (sizeof(arr) / sizeof(arr[0]))

static BST* test_tree;
static unsigned freed_values;

static void ignore_value(void* value) {
    (void)value;
}

static void count_freed_value(void* value) {
    (void)value;
    freed_values++;
}

static void setup_tree(void) {
    test_tree = bst_init();
    cr_assert_not_null(test_tree, "bst_init() must return a valid tree");
}

static void teardown_tree(void) {
    bst_free(test_tree, ignore_value);
    test_tree = NULL;
}

TestSuite(bst_public_api, .init = setup_tree, .fini = teardown_tree);
TestSuite(bst_avl_internals, .init = setup_tree, .fini = teardown_tree);

Test(bst_public_api, init_returns_non_null) {
    cr_assert_not_null(test_tree);
}

Test(bst_public_api, empty_search_returns_null) {
    cr_assert_null(bst_search(test_tree, "missing"));
}

Test(bst_public_api, empty_delete_returns_false) {
    cr_assert_not(bst_delete(test_tree, "missing", ignore_value));
}

Test(bst_public_api, empty_tree_can_be_freed) {
    bst_free(test_tree, ignore_value);
    test_tree = NULL;
}

Test(bst_public_api, free_accepts_null_tree) {
    bst_free(NULL, ignore_value);
}

Test(bst_public_api, insert_single_value_and_search_it) {
    int value = 42;

    cr_assert(bst_insert(test_tree, "answer", &value));
    cr_assert_eq(bst_search(test_tree, "answer"), &value);
}

Test(bst_public_api, insert_multiple_keys_in_mixed_order) {
    static const char* keys[] = {"delta", "alpha", "foxtrot", "charlie", "bravo", "echo"};
    int values[ARR_LEN(keys)];

    for (size_t i = 0; i < ARR_LEN(keys); i++) {
        values[i] = (int)i;
        cr_assert(bst_insert(test_tree, keys[i], &values[i]));
    }

    for (size_t i = 0; i < ARR_LEN(keys); i++) {
        cr_expect_eq(bst_search(test_tree, keys[i]), &values[i],
                     "Search failed for key '%s'", keys[i]);
    }
}

Test(bst_public_api, search_missing_key_returns_null) {
    int value = 1;

    cr_assert(bst_insert(test_tree, "present", &value));
    cr_assert_null(bst_search(test_tree, "absent"));
}

Test(bst_public_api, duplicate_insert_is_rejected_without_replacing_value) {
    int original = 1;
    int replacement = 2;

    cr_assert(bst_insert(test_tree, "same", &original));
    cr_assert_not(bst_insert(test_tree, "same", &replacement));
    cr_assert_eq(bst_search(test_tree, "same"), &original);
}

Test(bst_public_api, accepts_empty_long_and_special_character_keys) {
    char long_key[1025];
    int values[3] = {1, 2, 3};

    memset(long_key, 'x', sizeof(long_key) - 1);
    long_key[sizeof(long_key) - 1] = '\0';

    cr_assert(bst_insert(test_tree, "", &values[0]));
    cr_assert(bst_insert(test_tree, long_key, &values[1]));
    cr_assert(bst_insert(test_tree, " !#$%&'()*+,-./:;<=>?@[\\]^_`{|}~", &values[2]));

    cr_expect_eq(bst_search(test_tree, ""), &values[0], "Search failed for empty key");
    cr_expect_eq(bst_search(test_tree, long_key), &values[1], "Search failed for long key");
    cr_expect_eq(bst_search(test_tree, " !#$%&'()*+,-./:;<=>?@[\\]^_`{|}~"), &values[2],
                 "Search failed for key with special characters");
}

Test(bst_public_api, null_arguments_are_rejected_safely) {
    int value = 1;

    cr_assert_not(bst_insert(test_tree, NULL, &value));
    cr_assert_null(bst_search(test_tree, NULL));
    cr_assert_not(bst_delete(test_tree, NULL, ignore_value));
    cr_assert_not(bst_insert(NULL, "key", &value));
    cr_assert_null(bst_search(NULL, "key"));
    cr_assert_not(bst_delete(NULL, "key", ignore_value));
}

Test(bst_public_api, delete_leaf) {
    int values[] = {1, 2, 3};

    cr_assert(bst_insert(test_tree, "b", &values[0]));
    cr_assert(bst_insert(test_tree, "a", &values[1]));
    cr_assert(bst_insert(test_tree, "c", &values[2]));
    cr_assert(bst_delete(test_tree, "a", ignore_value));
    cr_expect_null(bst_search(test_tree, "a"));
    cr_expect_eq(bst_search(test_tree, "b"), &values[0]);
    cr_expect_eq(bst_search(test_tree, "c"), &values[2]);
}

Test(bst_public_api, delete_node_with_one_child) {
    int values[] = {1, 2, 3};

    cr_assert(bst_insert(test_tree, "b", &values[0]));
    cr_assert(bst_insert(test_tree, "a", &values[1]));
    cr_assert(bst_insert(test_tree, "c", &values[2]));
    cr_assert(bst_delete(test_tree, "a", ignore_value));
    cr_assert(bst_delete(test_tree, "b", ignore_value));
    cr_assert_null(bst_search(test_tree, "b"));
    cr_expect_eq(bst_search(test_tree, "c"), &values[2]);
}

Test(bst_public_api, delete_node_with_two_children) {
    static const char* keys[] = {"d", "b", "f", "a", "c", "e", "g"};
    int values[] = {1, 2, 3, 4, 5, 6, 7};

    for (size_t i = 0; i < ARR_LEN(keys); i++) {
        cr_assert(bst_insert(test_tree, keys[i], &values[i]));
    }

    cr_assert(bst_delete(test_tree, "d", ignore_value));
    cr_expect_null(bst_search(test_tree, "d"));
    for (size_t i = 1; i < ARR_LEN(keys); i++) {
        cr_expect_eq(bst_search(test_tree, keys[i]), &values[i],
                     "Search failed for key '%s' after deleting 'd'", keys[i]);
    }
}

Test(bst_public_api, delete_root_and_keep_remaining_keys_searchable) {
    static const char* keys[] = {"c", "b", "d", "a", "e"};
    int values[] = {1, 2, 3, 4, 5};

    for (size_t i = 0; i < ARR_LEN(keys); i++) {
        cr_assert(bst_insert(test_tree, keys[i], &values[i]));
    }

    cr_assert(bst_delete(test_tree, "c", ignore_value));
    cr_expect_null(bst_search(test_tree, "c"));
    for (size_t i = 1; i < ARR_LEN(keys); i++) {
        cr_expect_eq(bst_search(test_tree, keys[i]), &values[i],
                     "Search failed for key '%s' after deleting the root", keys[i]);
    }
}

Test(bst_public_api, deleting_missing_key_returns_false) {
    int value = 1;

    cr_assert(bst_insert(test_tree, "present", &value));
    cr_assert_not(bst_delete(test_tree, "absent", ignore_value));
    cr_assert_eq(bst_search(test_tree, "present"), &value);
}

Test(bst_public_api, delete_all_keys_sequentially) {
    static const char* keys[] = {"m", "a", "z", "c", "x", "b"};
    int values[ARR_LEN(keys)];

    for (size_t i = 0; i < ARR_LEN(keys); i++) {
        values[i] = (int)i;
        cr_assert(bst_insert(test_tree, keys[i], &values[i]));
    }
    for (size_t i = 0; i < ARR_LEN(keys); i++) {
        cr_assert(bst_delete(test_tree, keys[i], ignore_value));
        cr_expect_null(bst_search(test_tree, keys[i]),
                       "Deleted key '%s' is still searchable", keys[i]);
    }
    cr_assert_not(bst_delete(test_tree, "m", ignore_value));
}

Test(bst_public_api, delete_invokes_value_destructor_once) {
    int value = 1;

    freed_values = 0;
    cr_assert(bst_insert(test_tree, "key", &value));
    cr_assert(bst_delete(test_tree, "key", count_freed_value));
    cr_assert_eq(freed_values, 1);
}

Test(bst_public_api, free_invokes_value_destructor_for_each_value) {
    int values[] = {1, 2, 3};

    freed_values = 0;
    cr_assert(bst_insert(test_tree, "b", &values[0]));
    cr_assert(bst_insert(test_tree, "a", &values[1]));
    cr_assert(bst_insert(test_tree, "c", &values[2]));
    bst_free(test_tree, count_freed_value);
    test_tree = NULL;
    cr_assert_eq(freed_values, 3);
}

Test(bst_public_api, insert_and_search_large_sorted_input) {
    enum { KEY_COUNT = 10000 };
    int values[KEY_COUNT];
    char key[16];

    for (int i = 0; i < KEY_COUNT; i++) {
        values[i] = i;
        snprintf(key, sizeof(key), "%05d", i);
        cr_assert(bst_insert(test_tree, key, &values[i]));
    }

    for (int i = 0; i < KEY_COUNT; i++) {
        snprintf(key, sizeof(key), "%05d", i);
        cr_expect_eq(bst_search(test_tree, key), &values[i],
                     "Search failed for sorted key '%s'", key);
    }
}

static void assert_rotation_result(const char* first, const char* second, const char* third) {
    TreeNode* root;
    int values[] = {1, 2, 3};
    const char* keys[] = {first, second, third};

    for (size_t i = 0; i < ARR_LEN(keys); i++) {
        cr_assert(bst_insert(test_tree, keys[i], &values[i]));
    }

    root = test_tree->root;
    cr_assert_not_null(root);
    cr_assert_str_eq(root->key, "2");
    cr_assert_not_null(root->left);
    cr_assert_not_null(root->right);
    cr_assert_str_eq(root->left->key, "1");
    cr_assert_str_eq(root->right->key, "3");

    bst_free(test_tree, ignore_value);
    test_tree = bst_init();
    cr_assert_not_null(test_tree);
}

Test(bst_avl_internals, all_four_insert_rotations_restore_expected_root) {
    assert_rotation_result("3", "2", "1");
    assert_rotation_result("1", "2", "3");
    assert_rotation_result("3", "1", "2");
    assert_rotation_result("1", "3", "2");
}

static int assert_height_and_balance(TreeNode* node) {
    if (node == NULL) {
        return -1;
    }

    int left_height = assert_height_and_balance(node->left);
    int right_height = assert_height_and_balance(node->right);
    int expected_height = (left_height > right_height ? left_height : right_height) + 1;

    cr_assert_eq(node->height, expected_height, "Incorrect stored height at key '%s'", node->key);
    cr_assert(abs(left_height - right_height) <= 1, "AVL balance violated at key '%s'", node->key);
    return expected_height;
}

Test(bst_avl_internals, heights_and_balance_are_correct_after_insert_and_delete) {
    static const char* keys[] = {"4", "2", "6", "1", "3", "5"};
    int values[ARR_LEN(keys)];

    for (size_t i = 0; i < ARR_LEN(keys); i++) {
        values[i] = (int)i;
        cr_assert(bst_insert(test_tree, keys[i], &values[i]));
        assert_height_and_balance(test_tree->root);
    }

    cr_assert(bst_delete(test_tree, "5", ignore_value));
    cr_assert(bst_delete(test_tree, "6", ignore_value));
    assert_height_and_balance(test_tree->root);
}
