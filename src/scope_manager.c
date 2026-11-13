#include "scope_manager.h"
#include "scope_manager_internal.h"
#include "symbol_data.h"
#include "symtable.h"
#include <stdlib.h>

bool scope_manager_init(ScopeManager* manager, Symtable* glob_symtable) {
    if (manager == NULL || glob_symtable == NULL) {
        return false;
    }

    // funkce bude prijimat glob_symtable, ktery uz bude deklravony dopredu a bude obsahovat built-in funkce
    manager->global_table = glob_symtable;
    manager->top          = NULL;
    manager->depth        = 0;

    return true;
}

int scope_enter(ScopeManager* manager) {
    if (manager == NULL) {
        return -1;
    }

    Scope* new_scope = (Scope*)malloc(sizeof(Scope));
    if (!new_scope) {
        return -1;
    }

    Symtable* new_symtable = symtable_init();
    if (!new_symtable) {
        free(new_scope);
        return -1;
    }

    new_scope->scope_symtable = new_symtable;

    new_scope->parent = manager->top;
    manager->top      = new_scope;
    manager->depth++;

    return manager->depth;
}

int scope_exit(ScopeManager* manager) {
    if (manager == NULL || manager->depth == 0 || manager->top == NULL) {
        return -1;
    }

    // pokud bude dalsi ukazatel NULL == (depth == 1), tak se jenom dale prepise do top
    Scope* parent_scope = manager->top->parent;

    symtable_free(manager->top->scope_symtable);

    free(manager->top);

    manager->top = parent_scope;

    manager->depth--;
    return manager->depth;
}

SymbolData* scope_get_symbol(ScopeManager* manager, const char* name) {
    if (manager == NULL || name == NULL) {
        return NULL;
    }

    SymbolData* result;
    if (manager->top != NULL) {
        Scope* cur_scope = manager->top;

        while (cur_scope) {
            result = symtable_search(cur_scope->scope_symtable, name);

            if (result) {
                return result;
            }

            // posunuti se vys ve scope hierarchii
            cur_scope = cur_scope->parent;
        }    // end while
    }    // if depth > 0

    return symtable_search(manager->global_table, name);
}

bool scope_insert_var(ScopeManager* manager, const char* name, VarAttrib attr) {
    if (manager == NULL || name == NULL) {
        return false;
    }

    Symtable* target = manager->top == NULL ? manager->global_table : manager->top->scope_symtable;

    return symtable_insert_var(target, name, attr);
}

bool scope_insert_func(ScopeManager* manager, const char* name, FuncAttrib attr) {
    if (manager == NULL || name == NULL) {
        return false;
    }

    // funkce jsou vzdy v glob. symtablu, proto nemusime checkovat
    return symtable_insert_func(manager->global_table, name, attr);
}
