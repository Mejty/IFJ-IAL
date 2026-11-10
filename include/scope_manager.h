/**
 * @file scope_manager.h
 * @brief Hlavičkový soubor obsahující interface pro práci se správou scope
 * @version 0.1
 * @date 2026-11-10
 *
 * @copyright Copyright (c) 2026
 *
 */

/*
    Autor Matyáš Poledňák

    Prompt for AI:
    Vytvor doxygen pro scope_manager podle predlohy z symtable.

    Model: GPT-6 - Luna (Copilot)

    Dokumentaci jsem si prošel, interface jsem vytvořil já
*/

#ifndef SCOPE_H
#define SCOPE_H

#include "symbol_data.h"
#include "symtable.h"

/**
 * @brief Správce hierarchie scope
 */
typedef struct ScopeManager ScopeManager;

/**
 * @brief Jeden scope v hierarchii
 */
typedef struct Scope Scope;

/**
 * @brief Inicializuje správce scope s již vytvořenou globální tabulkou symbolů
 *
 * Globální tabulka zůstává vnějšímu volajícímu; správce ji neuvolňuje.
 *
 * @param[out] manager Ukazatel na správce, který se má inicializovat.
 * @param[in] glob_symtable Ukazatel na globální tabulku symbolů.
 * @retval true Inicializace proběhla úspěšně.
 * @retval false Byl předán neplatný ukazatel.
 */
bool scope_manager_init(ScopeManager* manager, Symtable* glob_symtable);

/**
 * @brief Vytvoří a aktivuje nový vnořený scope
 *
 * @param[in,out] manager Ukazatel na správce scope.
 * @return Hloubka nového scope při úspěchu, -1 při neplatném ukazateli
 *         nebo neúspěšné alokaci.
 */
int scope_enter(ScopeManager* manager);

/**
 * @brief Opustí aktuální scope a uvolní jeho tabulku symbolů
 *
 * @param[in,out] manager Ukazatel na správce scope.
 * @return Hloubka zbývající hierarchie při úspěchu, -1 pokud správce
 *         nemá žádný aktivní scope.
 */
int scope_exit(ScopeManager* manager);

/**
 * @brief Vyhledá symbol v aktuálním scope, nadřazených scope a globální tabulce
 *
 * @param[in] manager Ukazatel na správce scope.
 * @param[in] name Název hledaného symbolu.
 * @retval SymbolData* Ukazatel na nalezený symbol.
 * @retval NULL Symbol nebyl nalezen nebo byl předán neplatný ukazatel.
 */
SymbolData* scope_get_symbol(ScopeManager* manager, const char* name);

/**
 * @brief Vloží funkci do globální tabulky symbolů
 *
 * @param[in] manager Ukazatel na správce scope.
 * @param[in] name Název funkce.
 * @param[in] attr Atributy funkce.
 * @retval true Funkci se podařilo vložit.
 * @retval false Byl předán neplatný ukazatel nebo funkci nebylo možné vložit.
 */
bool scope_insert_func(ScopeManager* manager, const char* name, FuncAttrib attr);

/**
 * @brief Vloží proměnnou do aktuálního scope, případně do globální tabulky
 *
 * Pokud není aktivní žádný scope, vloží proměnnou do globální tabulky.
 *
 * @param[in] manager Ukazatel na správce scope.
 * @param[in] name Název proměnné.
 * @param[in] attr Atributy proměnné.
 * @retval true Proměnnou se podařilo vložit.
 * @retval false Byl předán neplatný ukazatel nebo proměnnou nebylo možné vložit.
 */
bool scope_insert_var(ScopeManager* manager, const char* name, VarAttrib attr);

#endif
