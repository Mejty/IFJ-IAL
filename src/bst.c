/**
 * @file bst.c
 * @brief Soubor s funkcemi pro implementaci binarniho vyvažovacího stromu
 * @version 0.1
 * @date 2026-11-19
 * @author Jakub Urbanec xurbanj01
 * @copyright Copyright (c) 2026
 *
 */

 /*
    Využití AI pro generování komentářů
    Prompt: Vygeneruj mi k funkcím komentáře s brief, param, return
 */

#include "bst.h"
#include "bst_internal.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

/**
- @brief Inicializuje nový uzel stromu s výchozími hodnotami.
- @return Ukazatel na nově alokovaný uzel nebo NULL při selhání alokace.
 */
static TreeNode* bst_node_init() {
    TreeNode* node = (TreeNode*)malloc(sizeof(TreeNode));

    if (node == NULL) {
        return NULL;
    }

    node->height = 0;
    node->key    = NULL;
    node->value  = NULL;
    node->right  = NULL;
    node->left   = NULL;

    return node;
}


/**
- @brief Rekurzivně uvolní uzel včetně jeho podstromů, klíče a hodnoty.
- @param node Ukazatel na uvolňovaný uzel.
- @param free_func Funkce pro uvolnění uložené hodnoty (value).
 */
static void bst_free_node(TreeNode* node, void (*free_func)(void* data)) {
    if (node == NULL) {
        return;
    }

    bst_free_node(node->left, free_func);
    bst_free_node(node->right, free_func);

    free_func(node->value);
    free(node->key);

    free(node);
}

// Vyvažování:
/**
- @brief Aktualizuje výšku uzlu na základě výšek jeho levého a pravého podstromu.
- @param node Ukazatel na uzel, jehož výška se má přepočítat.
 */
static void bst_update_height(TreeNode* node) {
    if (node == NULL) {
        return;
    }

    if (!node->left && !node->right) {
        node->height = 0;    // nemá žádné potomky, výška je 0
    } else if (!node->left) {
        node->height = node->right->height + 1;
    } else if (!node->right) {
        node->height = node->left->height + 1;
    } else {
        node->height = (node->left->height > node->right->height ? node->left->height : node->right->height) +
                       1;    // porovnávání potomků + 1
    }
}

/**
- @brief Vypočítá balanční faktor uzlu (výška pravého podstromu minus výška levého podstromu).
- @param node Ukazatel na uzel.
- @return Balanční faktor uzlu (0 pro NULL).
 */
static int bst_get_node_weight(TreeNode* node) {
    if (node == NULL) {
        return 0;
    }

    int left_height  = node->left ? node->left->height : -1;    // pokud neexistuje potomek, výška je -1
    int right_height = node->right ? node->right->height : -1;

    return right_height - left_height;
}

/**
- @brief Provede pravou rotaci kolem zadaného uzlu a aktualizuje výšky dotčených uzlů.
- @param x_ptr Ukazatel na ukazatel na rotovaný uzel.
 */
static void bst_right_rotate(TreeNode** x_ptr) {
    assert(x_ptr != NULL);
    assert(*x_ptr != NULL);
    assert((*x_ptr)->left != NULL);

    TreeNode* x_node = *x_ptr;
    TreeNode* z_node = x_node->left;

    x_node->left  = z_node->right;
    z_node->right = x_node;
    *x_ptr        = z_node;

    bst_update_height(x_node);
    bst_update_height(z_node);
}

/**
- @brief Provede levou rotaci kolem zadaného uzlu a aktualizuje výšky dotčených uzlů.
- @param x_ptr Ukazatel na ukazatel na rotovaný uzel.
 */
static void bst_left_rotate(TreeNode** x_ptr) {
    assert(x_ptr != NULL);
    assert(*x_ptr != NULL);
    assert((*x_ptr)->right != NULL);

    TreeNode* x_node = *x_ptr;
    TreeNode* z_node = x_node->right;

    x_node->right = z_node->left;
    z_node->left  = x_node;
    *x_ptr        = z_node;

    bst_update_height(x_node);
    bst_update_height(z_node);
}

/**
- @brief Vyváží uzel pomocí jednoduché nebo dvojité rotace, pokud je jeho balanční faktor mimo rozsah [-1, 1].
- @param node_ptr Ukazatel na ukazatel na vyvažovaný uzel.
 */
static void bst_balance_node(TreeNode** node_ptr) {
    assert(node_ptr != NULL);

    TreeNode* node = *node_ptr;
    if (node == NULL) {
        return;
    }

    int weight = bst_get_node_weight(node);
    if (weight >= -1 && weight <= 1) {
        return;    // uzel je vyvazen
    }

    bool      critical_node_is_heavy_left = weight < 0;
    TreeNode* heavy_child                 = critical_node_is_heavy_left ? node->left : node->right;

    assert(heavy_child != NULL);

    bool critical_node_child_is_heavy_left = bst_get_node_weight(heavy_child) < 0;

    // provádí rotace podle toho, zda je kritický uzel těžší vlevo nebo vpravo a zda je jeho těžší potomek vlevo nebo
    // vpravo
    if (critical_node_is_heavy_left) {
        if (critical_node_child_is_heavy_left) {
            bst_right_rotate(node_ptr);
        } else {
            TreeNode** z_ptr = &node->left;
            bst_left_rotate(z_ptr);
            bst_right_rotate(node_ptr);
        }
    } else {
        if (!critical_node_child_is_heavy_left) {
            bst_left_rotate(node_ptr);
        } else {
            TreeNode** z_ptr = &node->right;
            bst_right_rotate(z_ptr);
            bst_left_rotate(node_ptr);
        }
    }
}

/**
- @brief Rekurzivně vloží nový uzel s klíčem a hodnotou do stromu a vyváží cestu zpět ke kořeni.
- @param current_node Ukazatel na ukazatel na aktuální uzel v rekurzi.
- @param key Klíč vkládaného uzlu.
- @param data Ukazatel na ukládaná data.
- @param tree Ukazatel na strukturu stromu (pro aktualizaci počtu uzlů).
- @return true při úspěšném vložení, false při chybě alokace nebo existenci klíče.
 */
static bool bst_insert_r(TreeNode** current_node, const char* key, void* data, BST* tree) {
    assert(current_node != NULL);

    if (*current_node == NULL) {
        TreeNode* new_node = bst_node_init();
        if (new_node == NULL) {
            return false;
        }

        new_node->key = strdup(key);
        if (!new_node->key) {
            free(new_node);
            return false;
        }

        new_node->value = data;
        *current_node   = new_node;

        tree->num_of_nodes++;

        bst_update_height(new_node);
        return true;
    }

    int cmp = strcmp(key, (*current_node)->key);
    if (cmp == 0) {
        return false;    // udaj už existuje
    }

    bool ok;
    if (cmp < 0) {
        ok = bst_insert_r(&(*current_node)->left, key, data, tree);
    } else {
        ok = bst_insert_r(&(*current_node)->right, key, data, tree);
    }

    if (ok) {
        bst_update_height(*current_node);
        bst_balance_node(current_node);
    }
    return ok;
}

/**
- @brief Odpojí a vrátí uzel s nejmenším klíčem v zadaném podstromu a průběžně podstrom vyvažuje.
- @param curr_ptr Ukazatel na ukazatel na kořen podstromu.
- @return Odpojený uzel s nejmenším klíčem.
 */
static TreeNode* bst_detach_min(TreeNode** curr_ptr) {
    assert(curr_ptr != NULL && *curr_ptr != NULL);

    TreeNode* curr = *curr_ptr;
    if (curr->left == NULL) {
        *curr_ptr   = curr->right;
        curr->right = NULL;
        return curr;
    }

    TreeNode* min_node = bst_detach_min(&curr->left);
    bst_update_height(curr);
    bst_balance_node(curr_ptr);
    return min_node;
}

/**
- @brief Smaže zadaný uzel ze stromu (pro 0, 1 i 2 potomky), uvolní jeho paměť a upraví vyvážení.
- @param node_ptr Ukazatel na ukazatel na mazaný uzel.
- @param free_func Funkce pro uvolnění uložené hodnoty (value).
- @param tree Ukazatel na strukturu stromu (pro aktualizaci počtu uzlů).
 */
static void bst_delete_node(TreeNode** node_ptr, void (*free_func)(void* data), BST* tree) {
    assert(node_ptr != NULL && *node_ptr != NULL);

    TreeNode* node = *node_ptr;

    if (node->left == NULL && node->right == NULL) {
        bst_free_node(node, free_func);
        tree->num_of_nodes--;
        *node_ptr = NULL;
        return;
    }

    if (node->left == NULL) {    // vymena za praveho potomka a smazani
        TreeNode* child = node->right;
        *node_ptr       = child;

        node->right = NULL;
        bst_free_node(node, free_func);
        tree->num_of_nodes--;
        return;
    }

    if (node->right == NULL) {    // vymena za leveho potomka a smazani
        TreeNode* child = node->left;
        *node_ptr       = child;

        node->left = NULL;
        bst_free_node(node, free_func);
        tree->num_of_nodes--;
        return;
    }

    // Uzel má oba potomky: odpojíme nejmenší uzel z pravého podstromu (včetně vyvážení)
    TreeNode* successor = bst_detach_min(&node->right);

    successor->left  = node->left;
    successor->right = node->right;
    *node_ptr        = successor;

    node->left  = NULL;
    node->right = NULL;
    bst_free_node(node, free_func);
    tree->num_of_nodes--;

    bst_update_height(*node_ptr);
    bst_balance_node(node_ptr);
}

/**
- @brief Rekurzivně vyhledá a odstraní uzel se zadaným klíčem a vyváží cestu zpět ke kořeni.
- @param current_node_ptr Ukazatel na ukazatel na aktuální uzel v rekurzi.
- @param key Klíč mazaného uzlu.
- @param free_func Funkce pro uvolnění uložené hodnoty (value).
- @param tree Ukazatel na strukturu stromu (pro aktualizaci počtu uzlů).
- @return true pokud byl uzel nalezen a smazán, jinak false.
 */
static bool bst_delete_r(TreeNode** current_node_ptr, const char* key, void (*free_func)(void* data), BST* tree) {
    assert(current_node_ptr != NULL);

    TreeNode* current_node = *current_node_ptr;
    if (current_node == NULL) {
        return false;    // nenasel node k odstraneni
    }

    bool ok;
    int  cmp = strcmp(key, (current_node)->key);
    if (cmp == 0) {
        bst_delete_node(current_node_ptr, free_func, tree);
        if (*current_node_ptr != NULL) {
            bst_update_height(*current_node_ptr);
            bst_balance_node(current_node_ptr);
        }
        return true;
    }

    if (cmp < 0) {
        ok = bst_delete_r(&current_node->left, key, free_func, tree);
    } else {
        ok = bst_delete_r(&current_node->right, key, free_func, tree);
    }

    if (ok) {
        bst_update_height(current_node);
        bst_balance_node(current_node_ptr);
    }

    return ok;
}

/**
- @brief Vytvoří a inicializuje prázdný vyhledávací strom.
- @return Ukazatel na nově alokovaný strom nebo NULL při selhání alokace.
 */
BST* bst_init() {
    BST* tree = (BST*)malloc(sizeof(BST));
    if (tree == NULL) {
        return NULL;
    }

    tree->root         = NULL;
    tree->num_of_nodes = 0;

    return tree;
}

/**
- @brief Vyhledá hodnotu podle zadaného klíče ve stromu.
- @param tree Ukazatel na strom.
- @param key Hledaný klíč.
- @return Ukazatel na uloženou hodnotu nebo NULL, pokud klíč nebyl nalezen nebo je vstup neplatný.
 */
void* bst_search(BST* tree, const char* key) {
    if (tree == NULL || key == NULL) {
        return NULL;
    }

    TreeNode* current_node = tree->root;
    while (current_node) {
        int cmp = strcmp(key, current_node->key);
        if (cmp == 0) {
            return current_node->value;
        }

        if (cmp < 0) {
            current_node = current_node->left;
        } else {
            current_node = current_node->right;
        }
    }

    return NULL;
}

/**
- @brief Vloží nový záznam (klíč a hodnotu) do stromu a udrží strom výškově vyvážený.
- @param tree Ukazatel na strom.
- @param key Klíč nového záznamu (zkopíruje se).
- @param data Ukazatel na ukládanou hodnotu.
- @return true při úspěšném vložení, false při chybě nebo pokud klíč již ve stromu existuje.
 */
bool bst_insert(BST* tree, const char* key, void* data) {
    if (tree == NULL || key == NULL) {
        return false;
    }

    return bst_insert_r(&(tree->root), key, data, tree);
}

/**
- @brief Odstraní ze stromu uzel se zadaným klíčem a uvolní jeho data.
- @param tree Ukazatel na strom.
- @param key Klíč mazaného uzlu.
- @param free_func Funkce pro uvolnění uložené hodnoty.
- @return true při úspěšném smazání, jinak false.
 */
bool bst_delete(BST* tree, const char* key, void (*free_func)(void* data)) {
    if (tree == NULL || key == NULL || free_func == NULL) {
        return false;
    }

    return bst_delete_r(&(tree->root), key, free_func, tree);
}

/**
- @brief Uvolní celý strom včetně všech uzlů, klíčů a uložených hodnot.
- @param tree Ukazatel na uvolňovaný strom.
- @param free_func Funkce pro uvolnění uložených hodnot.
 */
void bst_free(BST* tree, void (*free_func)(void* data)) {
    if (tree == NULL || free_func == NULL) {
        return;
    }

    bst_free_node(tree->root, free_func);

    free(tree);
}
