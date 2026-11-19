/**
 * @file bst.c
 * @brief Soubor s funkcemi pro implementaci binarniho vyvažovacího stromu
 * @version 0.1
 * @date 2026-11-19
 * @author Jakub Urbanec xurbanj01
 * @copyright Copyright (c) 2026
 *
 */

#include "../include/bst.h"
#include "bst_internal.h"
#include <assert.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

// inicializuje nový uzel stromu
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
// rekurzivní funkce pro uvolnění uzlu a jeho potomků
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
// aktualizuje výšku uzlu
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
// vrací vyváženost uzlu, pokud > 0 pravý potomek je vyšší, pokud < 0 levý potomek je vyšší, pokud = 0 jsou stejně
// vysoké
static int bst_get_node_weight(TreeNode* node) {
    if (node == NULL) {
        return 0;
    }

    int left_height  = node->left ? node->left->height : -1;    // pokud neexistuje potomek, výška je -1
    int right_height = node->right ? node->right->height : -1;

    return right_height - left_height;
}
// rotuje kriticky uzel doprava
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
// rotuje kriticky uzel doleva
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
// hlavní funkce pro vyvážení uzlu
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

// rekurzivní funkce pro vložení uzlu do stromu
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

// speciální funkce pro smazání uzlu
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
// rekurzivní funkce pro odstranění uzlu ze stromu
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

BST* bst_init() {
    BST* tree = (BST*)malloc(sizeof(BST));
    if (tree == NULL) {
        return NULL;
    }

    tree->root         = NULL;
    tree->num_of_nodes = 0;

    return tree;
}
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
bool bst_insert(BST* tree, const char* key, void* data) {
    if (tree == NULL || key == NULL) {
        return false;
    }

    return bst_insert_r(&(tree->root), key, data, tree);
}
bool bst_delete(BST* tree, const char* key, void (*free_func)(void* data)) {
    if (tree == NULL || key == NULL || free_func == NULL) {
        return false;
    }

    return bst_delete_r(&(tree->root), key, free_func, tree);
}
void bst_free(BST* tree, void (*free_func)(void* data)) {
    if (tree == NULL || free_func == NULL) {
        return;
    }

    bst_free_node(tree->root, free_func);

    free(tree);
}
