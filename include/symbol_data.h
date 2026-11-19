/**
 * @file symbol_data.h
 * @author Matyáš Poledňák
 * @brief Hlavičkový soubor obsahující info o sktruktuře nesoucí informace o symbolech
 * @version 0.1
 * @date 2026-10-26
 *
 * @copyright Copyright (c) 2026
 *
 */

#ifndef SYMBOL_DATA_H
#define SYMBOL_DATA_H

/**
 * @brief Enum s typy symbolů
 *
 */
typedef enum {
    TYPE_FUNC,    /// Typ symbolu: funkce
    TYPE_VAR,     /// Typ symbolu: proměnná
} SymbolType;

/**
 * @brief Enum s datovými typy podporovanými IFJ26
 *
 */
typedef enum { TYPE_INT, TYPE_DOUBLE, TYPE_STR, TYPE_UNIT, TYPE_BOOL, TYPE_UNKNOWN, TYPE_ANY } DataType;

/**
 * @brief Struktura pro parametry funkce
 *
 */
typedef struct {
    char*    param_name;    /// Název parametru
    DataType param_type;    /// Dat. typ argumentu
} FuncParam;

/**
 * @brief Struktura pro atributy symbolu funkce
 *
 */
typedef struct {
    unsigned   param_cnt;      /// počet parametrů funkce
    DataType   return_type;    /// navratový typ funkce
    FuncParam* params;         /// všechny parametry funkce
    bool       is_builtin;     // priznak, zda se jedna o builtin funkci
} FuncAttrib;

/**
 * @brief Struktura pro atributy symbolu proměnné
 *
 */
typedef struct {
    DataType data_type;     /// dat. typ proměnné
    bool     defined;       // je proměnná definovaná/deklarovaná
    bool     modifiable;    // je typu var/val (modifikovatelná)
    unsigned scope_id;      // id lokalniho scopu
} VarAttrib;

/**
 * @brief Struktura držicí informace o symbolu
 *
 */
typedef struct SymbolData {
    SymbolType symbol_type;    /// typ symbolu

    union {
        FuncAttrib func_attrib;
        VarAttrib  var_attrib;
    } SymbolAttrib;            /// Union s hodnotou buď FuncAttrib, nebo VarAttrib
} SymbolData;

#endif
