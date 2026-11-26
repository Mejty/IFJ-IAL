#include "builtins.h"
#include "symtable.h"
#include <stdlib.h>

const BuiltinSpec builtins[BUILTIN_COUNT] = {
    [BUILTIN_READ_LINE]   = {"readLine", TYPE_STR, 0, {{0}}},
    [BUILTIN_READ_INT]    = {"readInt", TYPE_INT, 0, {{0}}},
    [BUILTIN_READ_DOUBLE] = {"readDouble", TYPE_DOUBLE, 0, {{0}}},
    [BUILTIN_PRINT]       = {"print", TYPE_UNIT, 1, {{"value", TYPE_ANY}}},
    [BUILTIN_TO_STR]      = {"toStr", TYPE_STR, 1, {{"value", TYPE_ANY}}},
    [BUILTIN_TO_INT]      = {"toInt", TYPE_INT, 1, {{"value", TYPE_DOUBLE}}},
    [BUILTIN_STR_LENGTH]  = {"strLength", TYPE_INT, 1, {{"value", TYPE_STR}}},
    [BUILTIN_SUB_STR]     = {"subStr", TYPE_STR, 3, {{"value", TYPE_STR}, {"start", TYPE_INT}, {"end", TYPE_INT}}},
    [BUILTIN_ORD]         = {"ord", TYPE_INT, 2, {{"value", TYPE_STR}, {"index", TYPE_INT}}},
    [BUILTIN_CHR]         = {"chr", TYPE_STR, 1, {{"code", TYPE_INT}}},
};

bool builtins_fill_symtable(Symtable* glob_symtable) {
    if (!glob_symtable) {
        return false;
    }

    for (BuiltinId id = 0; id < BUILTIN_COUNT; id++) {
        const BuiltinSpec* spec = &builtins[id];

        FuncAttrib attr = {.param_cnt   = spec->param_cnt,
                           .params      = spec->param_cnt > 0 ? (FuncParam*)spec->params : NULL,
                           .return_type = spec->ret_type,
                           .is_builtin  = true};

        if (symtable_insert_func(glob_symtable, spec->name, attr) == 0) {
            return false;
        }
    }

    return true;
}
