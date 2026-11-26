/**
 * @file code_generator.c
 * @brief Soubor s funkcemi, který převádí ast na IFJcode2026
 * @version 0.1
 * @date 2026-11-19
 * @author Jakub Urbanec xurbanj01
 * @copyright Copyright (c) 2026
 *
 */

#include "ast.h"
#include "code_generator_internal.h"
#include "symbol_data.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * @brief Vytvoří a inicializuje dynamický textový buffer pro generovaný kód.
 * @param initial_capacity Počáteční alokovaná kapacita bufferu v bajtech.
 * @return Ukazatel na nově vytvořený StringBuffer nebo NULL při selhání alokace.
 */
StringBuffer* sb_create(size_t initial_capacity) {
    StringBuffer* sb = malloc(sizeof(StringBuffer));
    if (!sb) {
        exit(99);
    }

    sb->code = malloc(initial_capacity);
    if (!sb->code) {
        free(sb);
        exit(99);
    }

    sb->code[0] = '\0';
    sb->length  = 0;
    sb->size    = initial_capacity;
    return sb;
}

/**
 * @brief Převede obsah bufferu na samostatný řetězec a uvolní samotnou strukturu bufferu.
 * @param sb Ukazatel na StringBuffer (může být NULL).
 * @return Ukazatel na alokovaný řetězec s kódem nebo NULL při vstupu NULL.
 */
char* sb_to_string_and_free(StringBuffer* sb) {
    if (sb == NULL) {
        exit(99);
    }
    char* code = sb->code;

    free(sb);

    return code;
}

/**
 * @brief Připojí řetězec na konec bufferu a v případě potřeby jeho kapacitu zdvojnásobí.
 * @param sb Cílový buffer pro zápis.
 * @param line Řetězec zakončený '\0', který se má připojit.
 */
void sb_add_string(StringBuffer* sb, const char* line) {
    size_t line_length = strlen(line);
    if (sb->length + line_length + 2 > sb->size) {
        while (sb->length + line_length + 2 > sb->size) {
            sb->size *= 2;
        }
        char* new_code = realloc(sb->code, sb->size);
        if (!new_code) {
            exit(99);
        }
        sb->code = new_code;
    }

    strncat(sb->code, line, sb->size);
    sb->length += line_length;
}

/**
 * @brief Převede jméno proměnné a identifikátor rámce/scope na formát proměnné v IFJcode26.
 * @param name Název proměnné.
 * @param frame Identifikátor rámce/scope (0 = GF@, jinak LF@).
 * @return Novoalokovaný řetězec s názvem proměnné nebo NULL při chybě alokace.
 */
char* var_to_str(const char* name, unsigned frame) {
    const char* frame_str = frame == 0 ? "GF@" : "LF@";

    int len = snprintf(NULL, 0, "%d", frame);
    char* var = malloc(3 + len + 1 + strlen(name) + 1);
    if (!var) {
        exit(99);
    }

    int a = snprintf(var, 3 + len + 1 + strlen(name) + 1, "%s%s$%d", frame_str, name, frame);
    if (a < 0) {
        free(var);
        exit(99);
    }

    return var;
}

/**
 * @brief Naformátuje celé číslo do nově alokovaného řetězce podle zadaného formátu.
 * @param format Formátovací řetězec pro snprintf (např. "int@%lld").
 * @param value Celé číslo typu long long.
 * @return Novoalokovaný řetězec s výsledkem nebo NULL při chybě.
 */
char* int_to_str(const char* format, long long value) {
    int len = snprintf(NULL, 0, format, value);

    char* num = malloc(len + 1);
    if (!num) {
        exit(99);
    }

    int a = snprintf(num, len + 1, format, value);
    if (a < 0) {
        free(num);
        exit(99);
    }

    return num;
}

/**
 * @brief Naformátuje desetinné číslo do nově alokovaného řetězce podle zadaného formátu.
 * @param format Formátovací řetězec pro snprintf (např. "float@%a").
 * @param value Hodnota typu double.
 * @return Novoalokovaný řetězec s výsledkem nebo NULL při chybě.
 */
char* double_to_str(const char* format, double value) {
    int len = snprintf(NULL, 0, format, value);

    char* num = malloc(len + 1);
    if (!num) {
        exit(99);
    }

    int a = snprintf(num, len + 1, format, value);
    if (a < 0) {
        free(num);
        exit(99);
    }

    return num;
}

/**
 * @brief Převede vstupní řetězec na literál IFJcode26 (string@ + escape sekvence).
 * @param str Vstupní řetězec zakončený '\0'.
 * @return Novoalokovaný řetězec literálu nebo NULL při chybě.
 */
char* str_to_str_literal(const char* str) {
    StringBuffer* sb = sb_create(strlen(str) + 1);
    if (!sb) {
        exit(99);
    }
    sb_add_string(sb, "string@");
    unsigned int i = 0;
    char         c = 0;
    while (str[i] != '\0') {
        c = str[i++];
        if (c <= 32) {
            int ascii_value = (int)c;
            char* num = int_to_str("\\%03d", ascii_value);
            sb_add_string(sb, num);
            free(num);
        } else if (c == 92) {
            sb_add_string(sb, "\\092");
        } else if (c == 35) {
            sb_add_string(sb, "\\035");
        } else {
            char* char_str = malloc(2);
            if (!char_str) {
                exit(99);
            }
            char_str[0] = c;
            char_str[1] = '\0';
            sb_add_string(sb, char_str);
            free(char_str);
        }
    }
    return sb_to_string_and_free(sb);
}

/**
 * @brief Vygeneruje zásobníkové instrukce pro vyhodnocení výrazu na vrchol datového zásobníku.
 * @param sb Buffer pro výstupní IFJcode26 kód.
 * @param expr Ukazatel na uzel výrazu (Expr) v AST.
 */
void push_expr(StringBuffer* sb, Expr* expr) {
    char* value = NULL;
    switch (expr->expr_type) {
    case EXPR_INT: {
        value = int_to_str("int@%lld", expr->data.int_value);
        break;
    }
    case EXPR_DOUBLE: {
        value = double_to_str("float@%a", expr->data.double_value);
        break;
    }
    case EXPR_STRING: {
        value = str_to_str_literal(expr->data.string_value);
        break;
    }
    case EXPR_UNIT: {
        printf("PUSHS nil@nil\n");
        return;
    }
    case EXPR_ID: {
        value = var_to_str(expr->data.id.name, expr->data.id.scope_id);
        break;
    }
    case EXPR_UNARY: {
        switch (expr->data.unary.operator) {
        case OP_NEG: {
            char* zero = expr->data_type == TYPE_INT ? "PUSHS int@0\n" : "PUSHS float@0x0p+0\n";
            printf("%s", zero);

            push_expr(sb, expr->data.unary.operand);

            printf("SUBS\n");
            break;
        }
        default: {
            break;
        }
        }
        return;
    }
    case EXPR_BINARY: {
        if (expr->data.binary.operator != OP_DIV && expr->data.binary.operator != OP_MUL) {
            push_expr(sb, expr->data.binary.left);
            push_expr(sb, expr->data.binary.right);
        }

        switch (expr->data.binary.operator) {
        case OP_PLUS: {
            if (expr->data.binary.left->data_type == TYPE_STR)
            {
                printf("CALL concat\n");
            }else {
                printf("ADDS\n");
            }
            break;
        }
        case OP_MINUS: {
            printf("SUBS\n");
            break;
        }
        case OP_MUL: {
            printf("MULS\n");
            break;
        }
        case OP_DIV: {
            push_expr(sb, expr->data.binary.left);
            if (expr->data.binary.left->data_type == TYPE_INT)
            {
                printf("INT2FLOATS\n");
            }
            push_expr(sb, expr->data.binary.right);
            if (expr->data.binary.right->data_type == TYPE_INT)
            {
                printf("INT2FLOATS\n");
            }
            printf("DIVS\n");
            break;
        }
        case OP_LT: {
            printf("LTS\n");
            break;
        }
        case OP_GT: {
            printf("GTS\n");
            break;
        }
        case OP_EQ: {
            printf("EQS\n");
            break;
        }
        case OP_NEQ: {
            printf("EQS\n");
            printf("NOTS\n");
            break;
        }
        case OP_LE: {
            printf("GTS\n");
            printf("NOTS\n");
            break;
        }
        case OP_GE: {
            printf("LTS\n");
            printf("NOTS\n");
            break;
        }
        default: {
            break;
        }
        }
        return;
    }
    case EXPR_FUNC: {
        char*  func_name = expr->data.func.name;
        Expr** func_args = expr->data.func.args;

        if (strcmp("toStr", func_name) == 0) {
            push_expr(sb, func_args[0]);
            switch (func_args[0]->data_type) {
            case TYPE_INT: {
                printf("INT2STRS\n");
                break;
            }
            case TYPE_DOUBLE: {
                printf("FLOAT2STRS\n");
                break;
            }
            default: {
                break;
            }
            }
            return;
        }
        if (strcmp("toInt", func_name) == 0) {
            push_expr(sb, func_args[0]);
            switch (func_args[0]->data_type) {
            case TYPE_INT: {
                printf("STRI2INTS\n");
                break;
            }
            case TYPE_DOUBLE: {
                printf("FLOAT2INTS\n");
                break;
            }
            default: {
                break;
            }
            }
            return;
        }
        if (strcmp("toDouble", func_name) == 0) {
            push_expr(sb, func_args[0]);
            switch (func_args[0]->data_type) {
            case TYPE_INT: {
                printf("INT2FLOATS\n");
                break;
            }
            default: {
                break;
            }
            }
            return;
        }
        if (strcmp("chr", func_name) == 0) {
            push_expr(sb, func_args[0]);
            printf("INT2CHARS\n");
            return;
        }

        for (size_t i = 0; i < expr->data.func.argc; i++) {
            push_expr(sb, expr->data.func.args[i]);
        }
        printf("CALL ");
        printf("%s", expr->data.func.name);
        printf("\n");
        return;
    }
    default:
        return;
    }

    if (!value) {
        return;
    }
    printf("PUSHS ");
    printf("%s", value);
    printf("\n");
    free(value);
}

/**
 * @brief Sestaví unikátní název návěští pro řídicí strukturu ve funkci.
 * @param func_name Název aktuální funkce.
 * @param block_type_counter Počítadlo výskytů daného typu bloku ve funkci.
 * @param block_type Typ bloku (např. "while", "if").
 * @param block_part Část návěští (např. "start", "end", "else_start").
 * @return Novoalokovaný řetězec s názvem návěští nebo NULL při chybě.
 */
char* label_name_to_str(const char* func_name, unsigned int block_type_counter, const char* block_type,
                        char* block_part) {
    StringBuffer* sb = sb_create(1024);
    if (!sb) {
        exit(99);
    }
    char* counter_str = int_to_str("%d", (int)block_type_counter);

    // func_name$block_type$counter$block_part
    sb_add_string(sb, func_name);
    sb_add_string(sb, "$");
    sb_add_string(sb, block_type);
    sb_add_string(sb, "$");
    sb_add_string(sb, counter_str);
    sb_add_string(sb, "$");
    sb_add_string(sb, block_part);
    free(counter_str);
    return sb_to_string_and_free(sb);
}

/**
 * @brief Vygeneruje IFJcode26 instrukce pro libovolný příkaz (statement) AST.
 * @param sb Buffer pro výstupní kód.
 * @param stmt Ukazatel na příkaz (ASTStmt).
 * @param func_name Název aktuální funkce.
 * @param while_counter Ukazatel na čítač while cyklů ve funkci.
 * @param if_counter Ukazatel na čítač if podmínek ve funkci.
 */
void generate_stmt(StringBuffer* sb, ASTStmt* stmt, const char* func_name, unsigned int* while_counter,
                   unsigned int* if_counter, bool is_last);

/**
 * @brief Vygeneruje kód pro cyklus while včetně návěští, podmínky a skoků.
 * @param sb Buffer pro výstupní kód.
 * @param cond Podmínkový výraz cyklu.
 * @param do_block Tělo cyklu.
 * @param func_name Název aktuální funkce.
 * @param while_counter Ukazatel na čítač while cyklů (inkrementuje se).
 * @param if_counter Ukazatel na čítač if podmínek pro vnořené příkazy.
 */

void generate_while(StringBuffer* sb, Expr* cond, ASTBlock* do_block, const char* func_name,
                    unsigned int* while_counter, unsigned int* if_counter) {
    char* while_start = label_name_to_str(func_name, *while_counter, "while", "start");
    char* while_end   = label_name_to_str(func_name, (*while_counter)++, "while", "end");

    // LABEL while_start
    printf("LABEL ");
    printf("%s", while_start);
    printf("\n");

    // podminka
    push_expr(sb, cond);
    printf("PUSHS bool@false\n");

    // JUMPIFEQ while_end
    printf("JUMPIFEQS ");
    printf("%s", while_end);
    printf("\n");

    // CLEARS
    //printf("CLEARS\n");

    // telo
    for (size_t i = 0; i < do_block->count; i++) {
        ASTStmt* stmt = do_block->statements[i];
        generate_stmt(sb, stmt, func_name, while_counter, if_counter, false);
    }

    // JUMP while_start
    printf("JUMP ");
    printf("%s", while_start);
    printf("\n");

    // LABEL while_end
    printf("LABEL ");
    printf("%s", while_end);
    printf("\n");

    free(while_start);
    free(while_end);
}

/**
 * @brief Vygeneruje kód pro větvení if / else včetně návěští a skoků.
 * @param sb Buffer pro výstupní kód.
 * @param cond Podmínkový výraz větvení.
 * @param if_block Blok příkazů pro větev pravdy.
 * @param else_block Blok příkazů pro větev nepravdy (else).
 * @param func_name Název aktuální funkce.
 * @param while_counter Ukazatel na čítač while cyklů pro vnořené příkazy.
 * @param if_counter Ukazatel na čítač if podmínek (inkrementuje se).
 */
void generate_if(StringBuffer* sb, Expr* cond, ASTBlock* if_block, ASTBlock* else_block, const char* func_name,
                 unsigned int* while_counter, unsigned int* if_counter, bool is_last) {
    char* if_else_start = label_name_to_str(func_name, *if_counter, "if", "else_start");
    char* if_end        = label_name_to_str(func_name, (*if_counter)++, "if", "end");

    // podminka
    push_expr(sb, cond);
    printf("PUSHS bool@false\n");

    // JUMPIFEQ if_else_end
    printf("JUMPIFEQS ");
    printf("%s", if_else_start);
    printf("\n");

    // CLEARS
    //printf("CLEARS\n");

    // telo if
    for (size_t i = 0; i < if_block->count; i++) {
        ASTStmt* stmt = if_block->statements[i];
        generate_stmt(sb, stmt, func_name, while_counter, if_counter,is_last && i == if_block->count - 1);
    }

    // JUMP if_end
    printf("JUMP ");
    printf("%s", if_end);
    printf("\n");

    // LABEL if_else_start
    printf("LABEL ");
    printf("%s", if_else_start);
    printf("\n");

    // telo else
    for (size_t i = 0; i < else_block->count; i++) {
        ASTStmt* stmt = else_block->statements[i];
        generate_stmt(sb, stmt, func_name, while_counter, if_counter,is_last && i == if_block->count - 1);
    }

    // LABEL if_end
    printf("LABEL ");
    printf("%s", if_end);
    printf("\n");

    free(if_else_start);
    free(if_end);
}

/**
 * @brief Vygeneruje vyhodnocení výrazu a uložení výsledku ze zásobníku do proměnné.
 * @param sb Buffer pro výstupní kód.
 * @param name Název cílové proměnné.
 * @param expr Výraz, jehož hodnota se má přiřadit.
 * @param frame Identifikátor rámce/scope cílové proměnné.
 */
void generate_assign(StringBuffer* sb, char* name, Expr* expr, unsigned frame) {
    push_expr(sb, expr);
    char* var = var_to_str(name, frame);
    printf("POPS ");
    printf("%s", var);
    printf("\n");
    free(var);
}

/**
 * @brief Rekurzivně vygeneruje deklaraci proměnné (DEFVAR).
 * @param sb Buffer pro výstupní kód.
 * @param block Block kódu.
 */
void generate_decl(StringBuffer* sb, ASTBlock* block) {
    for (size_t i = 0; i < block->count; i++)
    {
        ASTStmt* stmt = block->statements[i];
        if (stmt->type == STMT_DECL) {
            char* var = var_to_str(stmt->data.decl.name, stmt->data.decl.scope_id);
            printf("DEFVAR ");
            printf("%s", var);
            printf("\n");
            free(var);
        }
        else if (stmt->type == STMT_IF)
        {
            generate_decl(sb, stmt->data.if_stmt.then_block);
            generate_decl(sb, stmt->data.if_stmt.else_block);
        }
        else if (stmt->type == STMT_WHILE)
        {
            generate_decl(sb, stmt->data.while_stmt.do_block);
        }
        
    }
    
}

/**
 * @brief Vygeneruje vyhodnocení návratového výrazu a instrukci RETURN.
 * @param sb Buffer pro výstupní kód.
 * @param expr Návratový výraz funkce.
 */
void generate_return(StringBuffer* sb, Expr* expr) {
    push_expr(sb, expr);
    printf("POPFRAME\n");
    printf("RETURN\n");
}

/**
 * @brief Vygeneruje IFJcode26 instrukce pro jeden příkaz (ASTStmt) na základě jeho typu
 *        (deklarace, přiřazení, větvení if, cyklus while, návrat z funkce nebo výraz).
 * @param sb Buffer, do kterého se zapisuje vygenerovaný kód.
 * @param stmt Ukazatel na uzel příkazu v AST.
 * @param func_name Název aktuálně generované funkce (slouží pro tvorbu unikátních návěští).
 * @param while_counter Ukazatel na počítadlo cyklů while v aktuální funkci.
 * @param if_counter Ukazatel na počítadlo podmínek if v aktuální funkci.
 * @param is_last Přiznak zda je Stmt poslední v bloku před return
 */
void generate_stmt(StringBuffer* sb, ASTStmt* stmt, const char* func_name, unsigned int* while_counter,
                   unsigned int* if_counter, bool is_last) {
    switch (stmt->type) {
    case STMT_DECL: {
        generate_assign(sb, stmt->data.decl.name, stmt->data.decl.value, stmt->data.decl.scope_id);
        break;
    }
    case STMT_ASSIGN: {
        generate_assign(sb, stmt->data.assign.name, stmt->data.assign.value, stmt->data.assign.scope_id);
        break;
    }
    case STMT_IF: {
        generate_if(sb, stmt->data.if_stmt.cond, stmt->data.if_stmt.then_block, stmt->data.if_stmt.else_block,
                    func_name, while_counter, if_counter, is_last);
        break;
    }
    case STMT_WHILE: {
        generate_while(sb, stmt->data.while_stmt.cond, stmt->data.while_stmt.do_block, func_name, while_counter,
                       if_counter);
        break;
    }
    case STMT_RETURN: {
        generate_return(sb, stmt->data.return_value);
        break;
    }
    case STMT_EXPR: {
        push_expr(sb, stmt->data.expr);
        //printf("CLEARS\n");
        if(is_last) {
            printf("POPFRAME\n");
            printf("RETURN\n");                
        }
        break;
    }
    default:
        break;
    }
}

/**
 * @brief Vygeneruje kompletní tělo funkce včetně rámců, načtení parametrů a návratu.
 * @param sb Buffer pro výstupní kód.
 * @param func Ukazatel na definici funkce (ASTFunc) v AST.
 */
void generate_func(StringBuffer* sb, ASTFunc* func) {
    unsigned int while_counter = 0;
    unsigned int if_counter    = 0;

    // LABEL func_name
    printf("LABEL ");
    char* name = func->is_main ? "main" : func->name;
    printf("%s", name);
    printf("\n");

    printf("CREATEFRAME\n");
    printf("PUSHFRAME\n");

    // DEFVAR x
    // POPS x
    for (size_t i = 0; i < func->param_count; i++) {
        char* var = var_to_str(func->params[i].param_name, 1);
        printf("DEFVAR ");
        printf("%s", var);
        printf("\n");
        printf("POPS ");
        printf("%s", var);
        printf("\n");
        free(var);
    }

    generate_decl(sb, func->func_body);

    // telo
    ASTStmt* return_stmt = NULL;
    for (size_t i = 0; i < func->func_body->count; i++) {
        ASTStmt* stmt = func->func_body->statements[i];
        generate_stmt(sb, stmt, func->name, &while_counter, &if_counter, !func->is_main && i == func->func_body->count - 1);
        if (stmt->type == STMT_RETURN) {
            return_stmt = stmt;
            break;
        }
    }

    // POPFRAME
    // PUSHS return_value or nil
    // RETURN
    if (return_stmt == NULL) {
        if (func->is_main)
        {
            printf("POPFRAME\n");
            printf("EXIT int@0\n");
        }else {
            printf("POPFRAME\n");
            printf("PUSHS nil@nil\n");
            printf("RETURN\n");                
        }
        
    } else {
        generate_return(sb, return_stmt->data.return_value);
    }
}

/**
 * @brief Vygeneruje celý výsledný program v jazyce IFJcode26 ze stromu ASTProgram.
 * @param prog Ukazatel na kořenový uzel programu.
 * @return Novoalokovaný řetězec se zdrojovým kódem IFJcode26 nebo NULL při chybě.
 */
char* generate_code(ASTProgram* prog) {
    StringBuffer* sb = sb_create(1024);
    if (!sb) {
        exit(99);
    }

    printf(".IFJcode26\n");
    printf("JUMP main\n");
    static const char* builtin_functions = "LABEL print\n"
                                           "CREATEFRAME\n"
                                           "PUSHFRAME\n"
                                           "DEFVAR LF@x$print\n"
                                           "POPS LF@x$print\n"
                                           "WRITE LF@x$print\n"
                                           "PUSHS nil@nil\n"
                                           "POPFRAME\n"
                                           "RETURN\n"
                                           "\n"
                                           "LABEL readLine\n"
                                           "CREATEFRAME\n"
                                           "PUSHFRAME\n"
                                           "DEFVAR LF@str$readLine\n"
                                           "READ LF@str$readLine string\n"
                                           "PUSHS LF@str$readLine\n"
                                           "POPFRAME\n"
                                           "RETURN\n"
                                           "\n"
                                           "LABEL concat\n"
                                           "CREATEFRAME\n"
                                           "PUSHFRAME\n"
                                           "DEFVAR LF@concat1\n"
                                           "DEFVAR LF@concat2\n"
                                           "DEFVAR LF@result\n"
                                           "POPS LF@concat2\n"
                                           "POPS LF@concat1\n"
                                           "CONCAT LF@result LF@concat1 LF@concat2\n"
                                           "PUSHS LF@result\n"
                                           "POPFRAME\n"
                                           "RETURN\n"
                                           "\n"
                                           "LABEL readInt\n"
                                           "CREATEFRAME\n"
                                           "PUSHFRAME\n"
                                           "DEFVAR LF@str$readInt\n"
                                           "READ LF@str$readInt int\n"
                                           "PUSHS LF@str$readInt\n"
                                           "POPFRAME\n"
                                           "RETURN\n"
                                           "\n"
                                           "LABEL readDouble\n"
                                           "CREATEFRAME\n"
                                           "PUSHFRAME\n"
                                           "DEFVAR LF@str$readDouble\n"
                                           "READ LF@str$readDouble float\n"
                                           "PUSHS LF@str$readDouble\n"
                                           "POPFRAME\n"
                                           "RETURN\n"
                                           "\n"
                                           "LABEL strLength\n"
                                           "CREATEFRAME\n"
                                           "PUSHFRAME\n"
                                           "DEFVAR LF@str$strLength\n"
                                           "POPS LF@str$strLength\n"
                                           "DEFVAR LF@var$strLength\n"
                                           "STRLEN LF@var$strLength LF@str$strLength\n"
                                           "PUSHS LF@var$strLength\n"
                                           "POPFRAME\n"
                                           "RETURN\n"
                                           "\n"
                                           "LABEL ord\n"
                                           "CREATEFRAME\n"
                                           "PUSHFRAME\n"
                                           "DEFVAR LF@int$ord\n"
                                           "POPS LF@int$ord\n"
                                           "DEFVAR LF@str$ord\n"
                                           "POPS LF@str$ord\n"
                                           "DEFVAR LF@var$ord\n"
                                           "STRI2INT LF@var$ord LF@str$ord LF@int$ord\n"
                                           "PUSHS LF@var$ord\n"
                                           "POPFRAME\n"
                                           "RETURN\n"
                                           "\n"
                                           "LABEL subStr\n"
                                           "CREATEFRAME\n"
                                           "PUSHFRAME\n"
                                           "DEFVAR LF@end\n"
                                           "POPS LF@end\n"
                                           "DEFVAR LF@start\n"
                                           "POPS LF@start\n"
                                           "DEFVAR LF@value\n"
                                           "POPS LF@value\n"
                                           "DEFVAR LF@len\n"
                                           "STRLEN LF@len LF@value\n"
                                           "DEFVAR LF@cond\n"
                                           "DEFVAR LF@res\n"
                                           "MOVE LF@res string@\n"
                                           "DEFVAR LF@i\n"
                                           "MOVE LF@i LF@start\n"
                                           "DEFVAR LF@char\n"
                                           "LT LF@cond LF@start int@0\n"
                                           "JUMPIFEQ $substr$err40 LF@cond bool@true\n"
                                           "LT LF@cond LF@end int@0\n"
                                           "JUMPIFEQ $substr$err40 LF@cond bool@true\n"
                                           "GT LF@cond LF@start LF@end\n"
                                           "JUMPIFEQ $substr$err40 LF@cond bool@true\n"
                                           "LT LF@cond LF@start LF@len\n"
                                           "JUMPIFEQ $substr$err40 LF@cond bool@false\n"
                                           "GT LF@cond LF@end LF@len\n"
                                           "JUMPIFEQ $substr$err40 LF@cond bool@true\n"
                                           "LABEL $substr$loop_start\n"
                                           "LT LF@cond LF@i LF@end\n"
                                           "JUMPIFEQ $substr$loop_end LF@cond bool@false\n"
                                           "GETCHAR LF@char LF@value LF@i\n"
                                           "CONCAT LF@res LF@res LF@char\n"
                                           "ADD LF@i LF@i int@1\n"
                                           "JUMP $substr$loop_start\n"
                                           "LABEL $substr$loop_end\n"
                                           "PUSHS LF@res\n"
                                           "POPFRAME\n"
                                           "RETURN\n"
                                           "LABEL $substr$err40\n"
                                           "EXIT int@40\n";
    printf("%s", builtin_functions);

    for (size_t i = 0; i < prog->count; i++) {
        ASTFunc* func = prog->funcs[i];
        generate_func(sb, func);
    }

    return sb_to_string_and_free(sb);
}
