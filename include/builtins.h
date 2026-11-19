#ifndef BUILTINS_H
#define BUILTINS_H

#include "symbol_data.h"
#include "symtable.h"
#include <stdbool.h>

#define MAX_BUILTIN_PARAMS 3

typedef enum {
    BUILTIN_READ_LINE = 0,
    BUILTIN_READ_INT,
    BUILTIN_READ_DOUBLE,
    BUILTIN_PRINT,
    BUILTIN_TO_STR,
    BUILTIN_TO_INT,
    BUILTIN_STR_LENGTH,
    BUILTIN_SUB_STR,
    BUILTIN_ORD,
    BUILTIN_CHR,
    BUILTIN_COUNT
} BuiltinId;

typedef struct {
    const char* name;
    DataType    type;
} BuiltinParamSpec;

typedef struct {
    const char*      name;
    DataType         ret_type;
    unsigned         param_cnt;
    BuiltinParamSpec params[MAX_BUILTIN_PARAMS];
} BuiltinSpec;

extern const BuiltinSpec builtins[BUILTIN_COUNT];

/**
 * @brief Předvyplní globální tabulku symbolů vestavěnými funkcemi jazyka IFJ26
 * @param[in,out] glob_symtable Ukazatel na inicializovanou globální tabulku symbolů.
 * @retval true Všechny vestavěné funkce byly úspěšně vloženy.
 * @retval false Byl předán neplatný ukazatel nebo selhala alokace paměti.
 */
bool builtins_fill_symtable(Symtable* glob_symtable);

#endif    // BUILTINS_H
