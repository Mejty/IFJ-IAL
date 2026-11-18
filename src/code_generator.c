#include "code_generator_internal.h"
#include "ast.h"
#include "symbol_data.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static char* merge_strings(char* str1, char* str2) {
    int len = snprintf(NULL, 0, "%s%s", str1, str2);
    char* dest = malloc(len + 1);
    int a = snprintf(dest, len + 1, "%s%s", str1, str2);
    return dest;
}

static CodeBuffer* cb_create(size_t initial_capacity) {
    CodeBuffer* cb = malloc(sizeof(CodeBuffer));
    if (!cb)
        return NULL;

    cb->code = malloc(initial_capacity);
    if (!cb->code) {
        free(cb);
        return NULL;
    }

    cb->code[0] = '\0';
    cb->length  = 0;
    cb->size    = initial_capacity;
    return cb;
}
static char* cb_to_string_and_free(CodeBuffer* cb) {
    if (cb == NULL)
        return NULL;
    char* code = cb->code;

    free(cb);

    return code;
}
static void cb_add_string(CodeBuffer* cb, const char* line) {
    size_t line_length = strlen(line);
    if (cb->length + line_length + 2 > cb->size) {
        while (cb->length + line_length + 2 > cb->size) {
            cb->size *= 2;
        }
        char* new_code = realloc(cb->code, cb->size);
        if (!new_code)
            return;    // MEM ALOC FAIL
        cb->code = new_code;
    }

    strlcat(cb->code, line, cb->size);
    cb->length += line_length + 2;
}
static 
// Vyrazy:
static char* add_var(CodeBuffer* cb, unsigned int* temp_counter, const char* name, const char* frame) {
    if (!name) {
        unsigned int len = snprintf(NULL, 0, "t%d", *temp_counter);
        name = malloc(len + 1);
        if (!name) return NULL;
        int a = sprintf(name, "t%d", *temp_counter);
        (*temp_counter)++;
    }

    cb_add_string(cb, "DEFVAR ");
    cb_add_string(cb, frame);
    cb_add_string(cb, name);
    cb_add_string(cb, "\n");
    return name;
}

static char* generate_expr(CodeBuffer* cb, Expr* expr, unsigned int* temp_counter, const char* result_name, const char* frame) {
    switch (expr->exprType) {
        case EXPR_INT: {
            int len = snprintf(NULL, 0, "int@%lld", expr->data.int_value);
            
            char* result = malloc(len + 1);
            if (!result) return NULL;
            
            int a = snprintf(result, len + 1, "int@%lld", expr->data.int_value);
            return result;
        }
        case EXPR_DOUBLE: {
            int len = snprintf(NULL, 0, "float@%a", expr->data.double_value);

            char* result = malloc(len + 1);
            if (!result) return NULL;

            int a = snprintf(result, len + 1, "float@%a", expr->data.double_value);
            return result;
        }
        case EXPR_STRING: {
            unsigned int len = strlen("string@") + strlen(expr->data.string_value);

            char* result = malloc(len + 1);
            if (!result) return NULL;

            int a = snprintf(result, len + 1, "string@%s", expr->data.string_value);
            return result;
        }
        case EXPR_UNIT: {
            char* result = strdup("nil@nil");
            if (!result) return NULL;
            return result;
        }
        case EXPR_ID: {
            unsigned int len = strlen("ff@") + strlen(expr->data.id.name);

            char* result = malloc(len + 1);
            if (!result) return NULL;

            char* format = expr->data.id.is_global ? "gf@" : "lf@";
            int a = snprintf(result, len + 1, format, expr->data.id.name);

            return result;
        }
        case EXPR_UNARY: {
            switch (expr->data.unary.operator) {
                case OP_NEG: {
                    char *var = generate_expr(cb, expr->data.unary.operand, temp_counter, NULL, frame);
                    if (!var) return NULL;
                    
                    if (result_name) {
                        char* zero = expr->dataType == TYPE_INT ? " int@0 " : " float@0x0p+0 ";

                        cb_add_string(cb, "SUB ");
                        cb_add_string(cb, result_name);
                        cb_add_string(cb, zero);
                        cb_add_string(cb, var);
                        free(var);
                        return NULL;

                    }else {
                        char* temp = add_var(cb, temp_counter, NULL, frame);
                        char* zero = expr->dataType == TYPE_INT ? " int@0 " : " float@0x0p+0 ";

                        cb_add_string(cb, "SUB ");
                        cb_add_string(cb, temp);
                        cb_add_string(cb, zero);
                        cb_add_string(cb, var);
                        free(var);
                        return temp;
                    }
                }
                default: {
                    return NULL;
                }
            }
        }
        case EXPR_BINARY: {
            char* instruction = NULL;
            switch (expr->data.binary.operator) {
                case OP_PLUS:
                    instruction = "ADD";
                    break;
                case OP_MINUS:
                    instruction = "SUB";
                    break;
                case OP_MUL:
                    instruction = "MUL";
                    break;
                case OP_DIV:
                    instruction = "DIV";
                    break;
                case OP_LT:
                    instruction = "LT";
                    break;
                case OP_LE:
                default:
                    return NULL;
            }
        }
        default:
            return NULL;
    }
}

static void generate_decl(CodeBuffer* cb, Stmt* stmt, const char* frame) {

    free(add_var(cb, NULL, stmt->data.decl.name, frame));

    unsigned int temp_counter = 0;
    char* value = generate_expr(cb, stmt->data.decl.value, &temp_counter, NULL, frame);
    
    if (value) {
        cb_add_string(cb, "MOVE ");
        cb_add_string(cb, frame);
        cb_add_string(cb, stmt->data.decl.name);
        cb_add_string(cb, " ");
        cb_add_string(cb, value);
        cb_add_string(cb, "\n");
        free(value);
    }
}


char* generate_code(Prog* prog) {
    CodeBuffer* cb = cb_create(1024);
    if (!cb) return NULL;

    return cb_to_string_and_free(cb);
}
