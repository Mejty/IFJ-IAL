#include <criterion/criterion.h>

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/bst.h"
#include "../src/bst_internal.h"

#define ARR_LEN(arr) (sizeof((arr)) / sizeof((arr)[0]))

/*
-- Kod generovany AI --
Prompt: Napis testy do souboru #attachment:bst_test.c, vyuzivajici interface v souborech #attachment:bst_internal.h
#attachment:bst.h . Pouzi k tomu knihovnu criterion. Napis testy prevazne blackbox pro funkce definovane prave v
#attachment:bst.h (90 % testu) a par whitebox testu


Tady je prehled testu:

A. Inicializace a prázdný stav

test_init_not_null: Ověření, že bst_init() vrátí platný ukazatel (ne NULL).
test_empty_search: Vyhledání klíče v prázdném stromu vrátí NULL.
test_empty_delete: Mazání klíče z prázdného stromu bezpečně selže a vrátí false.
test_empty_free: Zavolání bst_free() na prázdný strom proběhne bez chyb.
test_free_null: Zavolání bst_free(NULL) nespadne na dereferenci ukazatele.

B. Vkládání a vyhledávání

test_insert_single: Vložení jednoho prvku a jeho následné vyhledání s kontrolou navrácené hodnoty.
test_insert_multiple: Vložení více prvků v náhodném pořadí a ověření, že jsou všechny k nalezení.
test_search_missing: Vyhledání klíče, který nebyl do stromu nikdy vložen.
test_insert_duplicate: Vložení duplicitního klíče s kontrolou očekávaného chování (zamítnutí nebo přepsání).
test_various_keys: Vkládání speciálních klíčů (prázdný řetězec "", dlouhé řetězce, speciální znaky).
test_invalid_inputs: Vkládání neplatných vstupů (např. klíč NULL nebo práce s ukazatelem NULL).

C. Mazání prvků (Delete)

test_delete_leaf: Smazání uzlu bez potomků (listu).
test_delete_node_one_child: Smazání uzlu s právě jedním potomkem.
test_delete_node_two_children: Smazání uzlu se dvěma potomky (kontrola náhrady in-order následníkem/předchůdcem).
test_delete_root: Postupné mazání uzlu, který je aktuálně kořenem.
test_delete_non_existent: Pokus o smazání neexistujícího klíče.
test_delete_all_sequential: Postupné vymazání všech prvků až do prázdného stromu a následné ověření vyhledávání.

D. Zátěž, časová složitost a paměť

test_large_sorted_input: Vložení 10 000+ seřazených prvků k ověření rychlosti v čase O(logn) a odolnosti proti přetečení
zásobníku. test_memory_leaks: Spuštění testů přes Valgrind nebo AddressSanitizer k ověření, že nezůstává neuvolněná
paměť.

Whitebox testy (bst_internal.h – Rotace a udržování výšky)
A. Testování kritických rotací

test_rotation_ll (Jednoduchá pravá rotace): Vložení klesající posloupnosti (např. 3, 2, 1) a kontrola, že kořenem se
stala 2 a potomci jsou 1 a 3. test_rotation_rr (Jednoduchá levá rotace): Vložení rostoucí posloupnosti (např. 1, 2, 3) a
kontrola, že kořenem se stala 2 a potomci jsou 1 a 3. test_rotation_lr (Dvojitá levá-pravá rotace): Vložení posloupnosti
3, 1, 2 a kontrola provedení obou rotací i výsledného kořene. test_rotation_rl (Dvojitá pravá-levá rotace): Vložení
posloupnosti 1, 3, 2 a kontrola provedení obou rotací i výsledného kořene. test_rotation_after_delete: Vyvolání rotace v
důsledku smazání uzlu v podstromu.

B. Udržování výšky a vyvážení

test_height_update_on_insert: Ověření správného přepočtu atributu node->height směrem k kořeni po vložení prvků.
test_height_update_on_delete: Ověření přepočtu atributu node->height po smazání uzlu.
test_balance_factor_invariant: Rekurzivní kontrola celého stromu, že pro každý uzel platí ∣height(left) −
height(right)∣≤ 1 test_height_against_calculated: Porovnání uložené hodnoty node->height vůči reálně spočítané výšce
podstromu rekurzivní funkcí.

-----

Vygenerovany kod jsem jeste 2x prosel a doupravil pro lepsi citelnost a skontroloval output pro korektnost a abych ho
hlavne pochopil

Model: GPT-6 - Luna (Copilot)

Test cases jsem navrhl a probral s Google gemini 3 flash extended

Prompt:
Vypiš mi prosím celý vyčištěný soubor bst_test.c, kde bude sjednocený validátor assert_tree_ok ve všech testech,
doplněný test_rotation_after_delete i kontrola výšky u 10 000 prvků.

Model: Gemini 4 Hydrogen (mid)
*/

static BST*     test_tree;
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

// Rekurzivní validátor AVL a BST invariantů:
// 1) uspořádání klíčů (min_key < node->key < max_key)
// 2) správnost uložené hodnoty node->height
// 3) vyváženost |right_h - left_h| <= 1
static int assert_valid_avl(TreeNode* node, const char* min_key, const char* max_key, size_t* counted_nodes) {
    if (node == NULL) {
        return -1;
    }

    (*counted_nodes)++;

    if (min_key != NULL) {
        cr_assert_gt(strcmp(node->key, min_key), 0, "BST invariant violated: key '%s' is not greater than '%s'",
                     node->key, min_key);
    }
    if (max_key != NULL) {
        cr_assert_lt(strcmp(node->key, max_key), 0, "BST invariant violated: key '%s' is not less than '%s'", node->key,
                     max_key);
    }

    int left_h  = assert_valid_avl(node->left, min_key, node->key, counted_nodes);
    int right_h = assert_valid_avl(node->right, node->key, max_key, counted_nodes);

    int expected_h = (left_h > right_h ? left_h : right_h) + 1;
    cr_assert_eq(node->height, expected_h, "Incorrect height at key '%s': expected %d, stored %d", node->key,
                 expected_h, node->height);

    int balance = right_h - left_h;
    cr_assert(balance >= -1 && balance <= 1, "AVL balance violated at key '%s': balance = %d (left_h=%d, right_h=%d)",
              node->key, balance, left_h, right_h);

    return expected_h;
}

static void assert_tree_ok(BST* tree) {
    cr_assert_not_null(tree);
    size_t counted = 0;
    assert_valid_avl(tree->root, NULL, NULL, &counted);
    cr_assert_eq(tree->num_of_nodes, counted, "Node count mismatch: tree->num_of_nodes=%u, actual=%zu",
                 (unsigned)tree->num_of_nodes, counted);
}

TestSuite(bst_public_api, .init = setup_tree, .fini = teardown_tree);
TestSuite(bst_avl_internals, .init = setup_tree, .fini = teardown_tree);

// ============================================================================
// A. Inicializace a prázdný stav
// ============================================================================

Test(bst_public_api, init_returns_non_null) {
    cr_assert_not_null(test_tree);
    cr_assert_null(test_tree->root);
    cr_assert_eq(test_tree->num_of_nodes, 0);
}

Test(bst_public_api, empty_search_returns_null) {
    cr_assert_null(bst_search(test_tree, "missing"));
}

Test(bst_public_api, empty_delete_returns_false) {
    cr_assert_not(bst_delete(test_tree, "missing", ignore_value));
    assert_tree_ok(test_tree);
}

Test(bst_public_api, empty_tree_can_be_freed) {
    bst_free(test_tree, ignore_value);
    test_tree = NULL;
}

Test(bst_public_api, free_accepts_null_tree) {
    bst_free(NULL, ignore_value);
}

// ============================================================================
// B. Vkládání a vyhledávání
// ============================================================================

Test(bst_public_api, insert_single_value_and_search_it) {
    int value = 42;

    cr_assert(bst_insert(test_tree, "answer", &value));
    cr_assert_eq(bst_search(test_tree, "answer"), &value);
    assert_tree_ok(test_tree);
}

Test(bst_public_api, insert_multiple_keys_in_mixed_order) {
    static const char* keys[] = {"delta", "alpha", "foxtrot", "charlie", "bravo", "echo"};
    int                values[ARR_LEN(keys)];

    for (size_t i = 0; i < ARR_LEN(keys); i++) {
        values[i] = (int)i;
        cr_assert(bst_insert(test_tree, keys[i], &values[i]));
        assert_tree_ok(test_tree);
    }

    for (size_t i = 0; i < ARR_LEN(keys); i++) {
        cr_expect_eq(bst_search(test_tree, keys[i]), &values[i], "Search failed for key '%s'", keys[i]);
    }
}

Test(bst_public_api, search_missing_key_returns_null) {
    int value = 1;

    cr_assert(bst_insert(test_tree, "present", &value));
    cr_assert_null(bst_search(test_tree, "absent"));
}

Test(bst_public_api, duplicate_insert_is_rejected_without_replacing_value) {
    int original    = 1;
    int replacement = 2;

    cr_assert(bst_insert(test_tree, "same", &original));
    cr_assert_not(bst_insert(test_tree, "same", &replacement));
    cr_assert_eq(bst_search(test_tree, "same"), &original);
    assert_tree_ok(test_tree);
}

Test(bst_public_api, accepts_empty_long_and_special_character_keys) {
    char long_key[1025];
    int  values[3] = {1, 2, 3};

    memset(long_key, 'x', sizeof(long_key) - 1);
    long_key[sizeof(long_key) - 1] = '\0';

    cr_assert(bst_insert(test_tree, "", &values[0]));
    cr_assert(bst_insert(test_tree, long_key, &values[1]));
    cr_assert(bst_insert(test_tree, " !#$%&'()*+,-./:;<=>?@[\\]^_`{|}~", &values[2]));
    assert_tree_ok(test_tree);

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
    assert_tree_ok(test_tree);
}

// ============================================================================
// C. Mazání prvků (Delete)
// ============================================================================

Test(bst_public_api, delete_leaf) {
    int values[] = {1, 2, 3};

    cr_assert(bst_insert(test_tree, "b", &values[0]));
    cr_assert(bst_insert(test_tree, "a", &values[1]));
    cr_assert(bst_insert(test_tree, "c", &values[2]));

    cr_assert(bst_delete(test_tree, "a", ignore_value));
    cr_expect_null(bst_search(test_tree, "a"));
    cr_expect_eq(bst_search(test_tree, "b"), &values[0]);
    cr_expect_eq(bst_search(test_tree, "c"), &values[2]);
    assert_tree_ok(test_tree);
}

Test(bst_public_api, delete_node_with_one_child_right_and_left) {
    int values[] = {1, 2, 3};

    // 1. Větev: uzel má pouze pravého potomka
    cr_assert(bst_insert(test_tree, "b", &values[0]));
    cr_assert(bst_insert(test_tree, "a", &values[1]));
    cr_assert(bst_insert(test_tree, "c", &values[2]));

    cr_assert(bst_delete(test_tree, "a", ignore_value));
    cr_assert(bst_delete(test_tree, "b", ignore_value));
    cr_assert_null(bst_search(test_tree, "b"));
    cr_expect_eq(bst_search(test_tree, "c"), &values[2]);
    assert_tree_ok(test_tree);

    // 2. Větev: uzel má pouze levého potomka
    cr_assert(bst_insert(test_tree, "b", &values[0]));
    cr_assert(bst_delete(test_tree, "c", ignore_value));
    cr_assert_null(bst_search(test_tree, "c"));
    cr_expect_eq(bst_search(test_tree, "b"), &values[0]);
    assert_tree_ok(test_tree);
}

Test(bst_public_api, delete_node_with_two_children) {
    static const char* keys[]   = {"d", "b", "f", "a", "c", "e", "g"};
    int                values[] = {1, 2, 3, 4, 5, 6, 7};

    for (size_t i = 0; i < ARR_LEN(keys); i++) {
        cr_assert(bst_insert(test_tree, keys[i], &values[i]));
    }

    cr_assert(bst_delete(test_tree, "d", ignore_value));
    cr_expect_null(bst_search(test_tree, "d"));
    assert_tree_ok(test_tree);

    for (size_t i = 1; i < ARR_LEN(keys); i++) {
        cr_expect_eq(bst_search(test_tree, keys[i]), &values[i], "Search failed for key '%s' after deleting 'd'",
                     keys[i]);
    }
}

Test(bst_public_api, delete_root_and_keep_remaining_keys_searchable) {
    static const char* keys[]   = {"c", "b", "d", "a", "e"};
    int                values[] = {1, 2, 3, 4, 5};

    for (size_t i = 0; i < ARR_LEN(keys); i++) {
        cr_assert(bst_insert(test_tree, keys[i], &values[i]));
    }

    cr_assert(bst_delete(test_tree, "c", ignore_value));
    cr_expect_null(bst_search(test_tree, "c"));
    assert_tree_ok(test_tree);

    for (size_t i = 1; i < ARR_LEN(keys); i++) {
        cr_expect_eq(bst_search(test_tree, keys[i]), &values[i], "Search failed for key '%s' after deleting the root",
                     keys[i]);
    }
}

Test(bst_public_api, deleting_missing_key_returns_false) {
    int value = 1;

    cr_assert(bst_insert(test_tree, "present", &value));
    cr_assert_not(bst_delete(test_tree, "absent", ignore_value));
    cr_assert_eq(bst_search(test_tree, "present"), &value);
    assert_tree_ok(test_tree);
}

Test(bst_public_api, delete_all_keys_sequentially) {
    static const char* keys[] = {"m", "a", "z", "c", "x", "b"};
    int                values[ARR_LEN(keys)];

    for (size_t i = 0; i < ARR_LEN(keys); i++) {
        values[i] = (int)i;
        cr_assert(bst_insert(test_tree, keys[i], &values[i]));
    }

    for (size_t i = 0; i < ARR_LEN(keys); i++) {
        cr_assert(bst_delete(test_tree, keys[i], ignore_value));
        cr_expect_null(bst_search(test_tree, keys[i]), "Deleted key '%s' is still searchable", keys[i]);
        assert_tree_ok(test_tree);
    }

    cr_assert_null(test_tree->root);
    cr_assert_eq(test_tree->num_of_nodes, 0);
    cr_assert_not(bst_delete(test_tree, "m", ignore_value));
}

Test(bst_public_api, delete_invokes_value_destructor_once) {
    int value = 1;

    freed_values = 0;
    cr_assert(bst_insert(test_tree, "key", &value));
    cr_assert(bst_delete(test_tree, "key", count_freed_value));
    cr_assert_eq(freed_values, 1);
    assert_tree_ok(test_tree);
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

// ============================================================================
// D. Zátěž a ověření logaritmické výšky
// ============================================================================

Test(bst_public_api, insert_and_search_large_sorted_input) {
    enum { KEY_COUNT = 10000 };
    int  values[KEY_COUNT];
    char key[16];

    for (int i = 0; i < KEY_COUNT; i++) {
        values[i]   = i;
        int written = snprintf(key, sizeof(key), "%05d", i);
        cr_assert_eq(written, 5);
        cr_assert(bst_insert(test_tree, key, &values[i]));
    }

    assert_tree_ok(test_tree);
    cr_assert_not_null(test_tree->root);
    // Pro AVL strom s N = 10 000 uzly je teoretické maximum výšky ~1.44 * log2(10000) <= 19
    cr_assert_leq(test_tree->root->height, 19, "Tree height %d exceeds O(log n) AVL bound for %d nodes",
                  test_tree->root->height, KEY_COUNT);

    for (int i = 0; i < KEY_COUNT; i++) {
        int written = snprintf(key, sizeof(key), "%05d", i);
        cr_assert_eq(written, 5);
        cr_expect_eq(bst_search(test_tree, key), &values[i], "Search failed for sorted key '%s'", key);
    }
}

// ============================================================================
// Whitebox testy (bst_internal.h – Rotace a udržování výšky)
// ============================================================================

static void assert_rotation_result(const char* first, const char* second, const char* third) {
    TreeNode*   root;
    int         values[] = {1, 2, 3};
    const char* keys[]   = {first, second, third};

    for (size_t i = 0; i < ARR_LEN(keys); i++) {
        cr_assert(bst_insert(test_tree, keys[i], &values[i]));
    }

    assert_tree_ok(test_tree);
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
    assert_rotation_result("3", "2", "1");    // LL -> pravá rotace
    assert_rotation_result("1", "2", "3");    // RR -> levá rotace
    assert_rotation_result("3", "1", "2");    // LR -> dvojitá levá-pravá rotace
    assert_rotation_result("1", "3", "2");    // RL -> dvojitá pravá-levá rotace
}

Test(bst_avl_internals, rotation_after_delete_rebalances_tree) {
    static const char* keys[] = {"20", "10", "30", "25", "40"};
    int                values[ARR_LEN(keys)];

    for (size_t i = 0; i < ARR_LEN(keys); i++) {
        values[i] = (int)i;
        cr_assert(bst_insert(test_tree, keys[i], &values[i]));
    }
    assert_tree_ok(test_tree);

    // Smazání "10" sníží výšku levého podstromu kořene "20" -> vyvolá rotaci nad kořenem
    cr_assert(bst_delete(test_tree, "10", ignore_value));
    assert_tree_ok(test_tree);
    cr_assert_str_eq(test_tree->root->key, "30");
}

Test(bst_avl_internals, delete_node_with_two_children_triggers_rebalance_in_right_subtree) {
    /*
     * Mazaný uzel ("20") má oba potomky a jeho in-order následník ("25")
     * leží v hloubce 3 v levé větvi pravého podstromu:
     *
     *            [20]
     *           /    \
     *        [10]    [40]
     *        /       /  \
     *     [05]    [30]  [50]
     *             /  \     \
     *          [25]  [35]  [60]
     */
    static const char* keys[] = {"20", "10", "40", "05", "30", "50", "25", "35", "60"};
    int                values[ARR_LEN(keys)];

    for (size_t i = 0; i < ARR_LEN(keys); i++) {
        values[i] = (int)i;
        cr_assert(bst_insert(test_tree, keys[i], &values[i]));
    }
    assert_tree_ok(test_tree);

    // Smazání kořene "20" odpojí "25" zpod "30" a cestou zpět přepočítá výšky
    cr_assert(bst_delete(test_tree, "20", ignore_value));
    cr_assert_null(bst_search(test_tree, "20"));
    for (size_t i = 1; i < ARR_LEN(keys); i++) {
        cr_assert_not_null(bst_search(test_tree, keys[i]), "Key '%s' missing after deleting '20'", keys[i]);
    }
    assert_tree_ok(test_tree);

    // Následná mazání vynutí rotace v pravém podstromu, kde se dříve rozbily výšky
    cr_assert(bst_delete(test_tree, "35", ignore_value));
    assert_tree_ok(test_tree);

    cr_assert(bst_delete(test_tree, "25", ignore_value));
    assert_tree_ok(test_tree);
}
