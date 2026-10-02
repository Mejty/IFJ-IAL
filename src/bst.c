#include "bst_internal.h"
#include "../include/bst.h"
#include <stdbool.h>

BST* bst_init();
bool bst_insert(BST* tree, const char* key, void* value);
void* bst_search(BST* tree, const char* key);
bool bst_delete(BST* tree, const char* key, void (*free_func)(void* data));
void bst_free(BST* tree, void (*free_func)(void* data));
