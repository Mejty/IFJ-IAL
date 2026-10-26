/**
 * @file symtable.h
 * @author Matyáš Poledňák
 * @brief Hlavičkový soubor obsahující interface pro práci se strukturou Symtable
 * @version 0.1
 * @date 2026-10-26
 * 
 * @copyright Copyright (c) 2026
 * 
 */
#ifndef SYMTABLE_H
#define SYMTABLE_H

#include "symbol_data.h"

typedef struct Symtable Symtable;

/**
 * @brief Inicializuje strukturu Symtable na heapu
 * @retval NULL Při neúšpěšné alokaci vrací hodnotu ukazatele NULL
 * @retval Symtable* Při úspěchu vrací platný ukazatel na strukturu Symtable* 
 */
Symtable* symtable_init();

/**
 * @brief Vloží do Symtablu záznam SymbolData s name
 * 
 * @param[in] symtable Ukazatel na tabulku symbolů.
 * @param[in] name String hodnota v tabulce.
 * @param[in] attr VarAttrib struct obsahující info o proměnné
 * @retval true Podařilo se vložit prvek
 * @retval false Pokud byl předán neplatný ukazatel, nebo prvek s name už existuje
 */
bool symtable_insert_var(Symtable* symtable, const char* name, VarAttrib attr);

/**
 * @brief Vloží do Symtablu záznam SymbolData s name
 * 
 * @param[in] symtable Ukazatel na tabulku symbolů.
 * @param[in] name String hodnota v tabulce.
 * @param[in] attr FuncAttrib struct obsahující info o funkci
 * @retval true Podařilo se vložit prvek
 * @retval false Pokud byl předán neplatný ukazatel nebo prvek s name už existuje
 */
bool symtable_insert_func(Symtable* symtable, const char* name, FuncAttrib attr);

/**
 * @brief Vyhledá uzel s hodnotou name a vrátí jeho obsah
 * 
 * @param[in] symtable Ukazatel na tabulku symbolů.
 * @param[in] name String hodnota v tabulce.
 * @retval SymbolData* Ukazatel na SymbolData při úspěšném nalezení.
 * @retval NULL Pokud uzel neexistuje nebo byl předán neplatný ukazatel.
 */
SymbolData* symtable_search(const Symtable* symtable, const char* name);

/**
 * @brief Odstraní uzel ze Symtablu
 * 
 * @param[in] symtable Ukazatel na tabulku symbolů.
 * @param[in] name String hodnota v tabulce.
 */
void symtable_delete(Symtable* symtable, const char* name);

/**
 * @brief Uvolní z paměti celý Symtable
 * 
 * @param symtable 
 */
void symtable_free(Symtable* symtable);

#endif