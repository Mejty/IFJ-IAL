#ifndef SCOPE_MANAGER_INTERNAL_H
#define SCOPE_MANAGER_INTERNAL_H

#include "../include/symtable.h"

typedef struct Scope Scope;

struct Scope {
    struct Scope* parent;            // ukazatel na sirsi scope
    Symtable*     scope_symtable;    // aktualni scope
};

struct ScopeManager {
    Scope*    top;
    Symtable* global_table;
    int       depth;
};

#endif
