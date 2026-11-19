#include "symtable.h"
#include "bst.h"
#include "symbol_data.h"
#include "symtable_internal.h"

#include <stdlib.h>

Symtable* symtable_init() {
    Symtable* new_symtable = (Symtable*)malloc(sizeof(Symtable));

    if (!new_symtable) {
        return NULL;
    }

    new_symtable->size = 0;
    new_symtable->tree = bst_init();

    if (!new_symtable->tree) {
        free(new_symtable);
        return NULL;
    }

    return new_symtable;
}

int symtable_insert_func(Symtable* symtable, const char* name, FuncAttrib attr) {
    if (!symtable || !name) {
        return 99;
    }

    // Pokud se jedna o redefinici -> error 4
    if (bst_search(symtable->tree, name)) {
        return 4;
    }

    SymbolData* sym_data = (SymbolData*)malloc(sizeof(SymbolData));

    if (!sym_data) {
        return 99;
    }

    sym_data->symbol_type              = TYPE_FUNC;
    sym_data->SymbolAttrib.func_attrib = attr;

    if (!bst_insert(symtable->tree, name, sym_data)) {
        free(sym_data);
        return 99;
    }

    symtable->size += 1;
    return 0;
}

int symtable_insert_var(Symtable* symtable, const char* name, VarAttrib attr) {
    if (!symtable || !name) {
        return 99;
    }

    // Pokud se jedna o redefinici -> error 4
    if (bst_search(symtable->tree, name)) {
        return 4;
    }

    SymbolData* sym_data = (SymbolData*)malloc(sizeof(SymbolData));

    // interni chyba prekladace
    if (!sym_data) {
        return 99;
    }

    sym_data->symbol_type             = TYPE_VAR;
    sym_data->SymbolAttrib.var_attrib = attr;

    if (!bst_insert(symtable->tree, name, sym_data)) {
        free(sym_data);
        return 99;
    }

    symtable->size += 1;
    return 0;    // uspesne pridany novy var
}

SymbolData* symtable_search(const Symtable* symtable, const char* name) {
    if (!symtable || !name) {
        return NULL;
    }

    SymbolData* sym_data = (SymbolData*)bst_search(symtable->tree, name);

    return sym_data;
}

static void symdata_free_func(void* data) {
    SymbolData* typed_data = (SymbolData*)data;

    if (typed_data) {
        if (typed_data->symbol_type == TYPE_FUNC) {
            FuncAttrib func_attribs = typed_data->SymbolAttrib.func_attrib;

            if (func_attribs.params && !func_attribs.is_builtin) {
                for (size_t i = 0; i < func_attribs.param_cnt; i++) {
                    free(func_attribs.params[i].param_name);
                }
                free(func_attribs.params);
            }
        }
        free(typed_data);
    }

    return;
}

void symtable_delete(Symtable* symtable, const char* name) {
    if (!symtable || !name) {
        return;
    }

    if (symtable_search(symtable, name)) {
        symtable->size -= 1;
    } else {
        return;
    }

    bst_delete(symtable->tree, name, symdata_free_func);
}

void symtable_free(Symtable* symtable) {
    if (!symtable) {
        return;
    }

    bst_free(symtable->tree, symdata_free_func);

    free(symtable);
}
