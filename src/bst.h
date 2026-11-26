#ifndef AVL_BIN_TREE_H
#define AVL_BIN_TREE_H

// TODO: dodelat dokumentaci

// @Author Matyas Polednak
// jedna se o hlavickovy soubor obsahuji funkce pro praci se strukturou

typedef struct ADT_BST BST;                                  // NOLINT(readability-identifier-naming)

BST*  bst_init();                                            // vytvori novy binary search tree
bool  bst_insert(BST* tree, const char* key, void* data);    // vlozi na "pozici" key node s hodnotami
void* bst_search(BST* tree, const char* key);                // vyhleda hodnoty podle zadaneho klice
bool  bst_delete(BST* tree, const char* key, void (*free_func)(void* data));    // smaze node stromu
void  bst_free(BST* tree, void (*free_func)(void* data));                       // uvolni strom z pameti

#endif
