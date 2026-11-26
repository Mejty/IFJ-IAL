/**
 * @file code_generator_h
 * @brief Hlavičkový soubor se strukturama a funkcema pouzite v code_generator.c
 * @version 0.1
 * @date 2026-11-19
 * @author Jakub Urbanec xurbanj01
 * @copyright Copyright (c) 2026
 *
 */

#ifndef CODE_GENERATOR_H
#define CODE_GENERATOR_H

#include "ast.h"

typedef struct {
    char*  code;
    size_t length;
    size_t size;
} StringBuffer;

StringBuffer* sb_create(size_t initial_capacity);
char*         sb_to_string_and_free(StringBuffer* sb);
void          sb_add_string(StringBuffer* sb, const char* line);

char* var_to_str(const char* name, unsigned frame);
char* int_to_str(const char* format, long long value);
char* double_to_str(const char* format, double value);
char* str_to_str_literal(const char* str);
void  push_expr(Expr* expr);

char* label_name_to_str(const char* func_name, unsigned int block_type_counter, const char* block_type,
                        char* block_part);

void generate_stmt(ASTStmt* stmt, const char* func_name, unsigned int* while_counter,
                   unsigned int* if_counter, bool is_last);
void generate_while(Expr* cond, ASTBlock* do_block, const char* func_name,
                    unsigned int* while_counter, unsigned int* if_counter);
void generate_if(Expr* cond, ASTBlock* if_block, ASTBlock* else_block, const char* func_name,
                 unsigned int* while_counter, unsigned int* if_counter, bool is_last);
void generate_assign(char* name, Expr* expr, unsigned frame);
void generate_decl(ASTBlock* block);
void generate_return(Expr* expr);

void  generate_func(ASTFunc* func);
void generate_code(ASTProgram* prog);

#endif
