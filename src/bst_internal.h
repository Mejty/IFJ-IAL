#ifndef BST_INTERNAL_H
#define BST_INTERNAL_H
/**
    soubor vytvoreny jako pomocny struct pro ucely testovani vnitrni struktury BST

    @Author Matyas Polednak
*/

#include "../include/bst.h"

typedef struct TreeNode TreeNode;

struct TreeNode {
    char*     key;
    void*     value;
    int       height;
    TreeNode* right;
    TreeNode* left;
};

struct ADT_BST {
    TreeNode* root;
    unsigned  num_of_nodes;
};

#endif
