#include "ast.h"
#include "code_generator_internal.h"
#include "symbol_data.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define FRAME 0

// StringBuffer:
static StringBuffer* sb_create(size_t initial_capacity) {
    StringBuffer* sb = malloc(sizeof(StringBuffer));
    if (!sb)
        return NULL;

    sb->code = malloc(initial_capacity);
    if (!sb->code) {
        free(sb);
        return NULL;
    }

    sb->code[0] = '\0';
    sb->length  = 0;
    sb->size    = initial_capacity;
    return sb;
}
static char* sb_to_string_and_free(StringBuffer* sb) {
    if (sb == NULL)
        return NULL;
    char* code = sb->code;

    free(sb);

    return code;
}
static void sb_add_string(StringBuffer* sb, const char* line) {
    size_t line_length = strlen(line);
    if (sb->length + line_length + 2 > sb->size) {
        while (sb->length + line_length + 2 > sb->size) {
            sb->size *= 2;
        }
        char* new_code = realloc(sb->code, sb->size);
        if (!new_code)
            return;    // MEM ALOC FAIL
        sb->code = new_code;
    }

    strlcat(sb->code, line, sb->size);
    sb->length += line_length + 2;
}

// Vyrazy:
static char* var_to_str(const char* name, int frame) {
    const char* frame_str = frame == 0 ? "GF@" : "LF@";

    int len = snprintf(NULL, 0, "%d", frame);

    char* var = malloc(3 + len + strlen(name) + 1);
    if (!var)
        return NULL;

    int a = snprintf(var, 3 + len + strlen(name) + 1, "%s%s%d", frame_str, name, frame);
    if (a < 0) {
        free(var);
        return NULL;
    }

    return var;
}
static char* int_to_str(const char* format, int value) {
    int len = snprintf(NULL, 0, format, value);

    char* num = malloc(len + 1);
    if (!num)
        return NULL;    // MEM ALOC FAIL

    int a = snprintf(num, len + 1, format, value);
    if (a < 0) {
        free(num);
        return NULL;
    }

    return num;
}
static char* double_to_str(const char* format, double value) {
    int len = snprintf(NULL, 0, format, value);

    char* num = malloc(len + 1);
    if (!num)
        return NULL;    // MEM ALOC FAIL

    int a = snprintf(num, len + 1, format, value);
    if (a < 0) {
        free(num);
        return NULL;
    }

    return num;
}
static char* str_to_str_literal(const char* str) {
    StringBuffer* sb = sb_create(strlen(str) + 1);
    sb_add_string(sb, "string@");
    if (!sb)
        return NULL;
    unsigned int i = 0;
    char         c = 0;
    while (str[i] != '\0') {
        c = str[i++];
        if (c <= 32) {
            int ascii_value = (int)c;
            sb_add_string(sb, int_to_str("\\%03d", ascii_value));
        } else if (c == 92)
            sb_add_string(sb, "\\092");
        else if (c == 35)
            sb_add_string(sb, "\\035");
        else {
            char* char_str = malloc(2);
            if (!char_str)
                return NULL;
            char_str[0] = c;
            char_str[1] = '\0';
            sb_add_string(sb, char_str);
            free(char_str);
        }
    }
    sb_add_string(sb, "\0");
    return sb_to_string_and_free(sb);
}

static void push_expr(StringBuffer* sb, Expr* expr) {
    char* value = NULL;
    switch (expr->exprType) {
    case EXPR_INT: {
        value = int_to_str("int@%lld", (int)expr->data.int_value);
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
        sb_add_string(sb, "PUSHS nil@nil\n");
        return;
    }
    case EXPR_ID: {
        value = var_to_str(expr->data.id.name, FRAME);
        break;
    }
    case EXPR_UNARY: {
        switch (expr->data.unary.operator) {
        case OP_NEG: {
            char* zero = expr->dataType == TYPE_INT ? "PUSHS int@0\n" : "PUSHS float@0x0p+0\n";
            sb_add_string(sb, zero);

            push_expr(sb, expr->data.unary.operand);

            sb_add_string(sb, "SUBS\n");
        }
        default: {
            break;
        }
        }
        return;
    }
    case EXPR_BINARY: {
        push_expr(sb, expr->data.binary.left);
        push_expr(sb, expr->data.binary.right);

        switch (expr->data.binary.operator) {
        case OP_PLUS: {
            sb_add_string(sb, "ADDS\n");
            break;
        }
        case OP_MINUS: {
            sb_add_string(sb, "SUBS\n");
            break;
        }
        case OP_MUL: {
            sb_add_string(sb, "MULS\n");
            break;
        }
        case OP_DIV: {
            sb_add_string(sb, "DIVS\n");
            break;
        }
        case OP_LT: {
            sb_add_string(sb, "LTS\n");
            break;
        }
        case OP_GT: {
            sb_add_string(sb, "GTS\n");
            break;
        }
        case OP_EQ: {
            sb_add_string(sb, "EQS\n");
            break;
        }
        case OP_NEQ: {
            sb_add_string(sb, "EQS\n");
            sb_add_string(sb, "NOTS\n");
            break;
        }
        case OP_LE: {
            sb_add_string(sb, "LTS\n");
            push_expr(sb, expr->data.binary.left);
            push_expr(sb, expr->data.binary.right);
            sb_add_string(sb, "EQS\n");
            sb_add_string(sb, "ORS\n");
            break;
        }
        case OP_GE: {
            sb_add_string(sb, "GTS\n");
            push_expr(sb, expr->data.binary.left);
            push_expr(sb, expr->data.binary.right);
            sb_add_string(sb, "EQS\n");
            sb_add_string(sb, "ORS\n");
            break;
        }
        default: {
            break;
        }
        }
        return;
    }
    case EXPR_FUNC: {
        for (size_t i = 0; i < expr->data.func.argc; i++) {
            push_expr(sb, expr->data.func.args[i]);
        }
        sb_add_string(sb, "CALL ");
        sb_add_string(sb, expr->data.func.name);
        sb_add_string(sb, "\n");
        return;
    }
    default:
        return;
    }

    if (!value)
        return;
    sb_add_string(sb, "PUSHS ");
    sb_add_string(sb, value);
    sb_add_string(sb, "\n");
    free(value);
}

// Navesti:
static char* label_name_to_str(const char* func_name, unsigned int block_type_counter, const char* block_type,
                               char* block_part) {
    StringBuffer* sb = sb_create(1024);
    if (!sb)
        return NULL;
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

// Stmts:

static void generate_stmt(StringBuffer* sb, Stmt* stmt, const char* func_name, unsigned int* while_counter,
                          unsigned int* if_counter);

static void generate_while(StringBuffer* sb, Expr* cond, Block* do_block, const char* func_name,
                           unsigned int* while_counter, unsigned int* if_counter) {
    char* while_start = label_name_to_str(func_name, *while_counter, "while", "start");
    char* while_end   = label_name_to_str(func_name, (*while_counter)++, "while", "end");

    // LABEL while_start
    sb_add_string(sb, "LABEL ");
    sb_add_string(sb, while_start);
    sb_add_string(sb, "\n");

    // podminka
    push_expr(sb, cond);
    sb_add_string(sb, "PUSHS bool@false\n");

    // JUMPIFEQ while_end
    sb_add_string(sb, "JUMPIFEQ ");
    sb_add_string(sb, while_end);
    sb_add_string(sb, "\n");

    // CLEARS
    sb_add_string(sb, "CLEARS\n");

    // telo
    for (size_t i = 0; i < do_block->count; i++) {
        Stmt* stmt = do_block->statements[i];
        generate_stmt(sb, stmt, func_name, while_counter, if_counter);
    }

    // JUMP while_start
    sb_add_string(sb, "JUMP ");
    sb_add_string(sb, while_start);
    sb_add_string(sb, "\n");

    // LABEL while_end
    sb_add_string(sb, "LABEL ");
    sb_add_string(sb, while_end);
    sb_add_string(sb, "\n");

    free(while_start);
    free(while_end);
}
static void generate_if(StringBuffer* sb, Expr* cond, Block* do_block, const char* func_name,
                        unsigned int* while_counter, unsigned int* if_counter) {
    char* if_else_start = label_name_to_str(func_name, *if_counter, "if", "else_start");
    char* if_end        = label_name_to_str(func_name, (*if_counter)++, "if", "end");

    // podminka
    push_expr(sb, cond);
    sb_add_string(sb, "PUSHS bool@false\n");

    // JUMPIFEQ if_else_end
    sb_add_string(sb, "JUMPIFEQ ");
    sb_add_string(sb, if_else_start);
    sb_add_string(sb, "\n");

    // CLEARS
    sb_add_string(sb, "CLEARS\n");

    // telo if
    for (size_t i = 0; i < do_block->count; i++) {
        Stmt* stmt = do_block->statements[i];
        generate_stmt(sb, stmt, func_name, while_counter, if_counter);
    }

    // JUMP if_end
    sb_add_string(sb, "JUMP ");
    sb_add_string(sb, if_end);
    sb_add_string(sb, "\n");

    // LABEL if_else_start
    sb_add_string(sb, "LABEL ");
    sb_add_string(sb, if_else_start);
    sb_add_string(sb, "\n");

    // telo else
    for (size_t i = 0; i < do_block->count; i++) {
        Stmt* stmt = do_block->statements[i];
        generate_stmt(sb, stmt, func_name, while_counter, if_counter);
    }

    // JUMP if_end
    sb_add_string(sb, "JUMP ");
    sb_add_string(sb, if_end);
    sb_add_string(sb, "\n");

    // LABEL if_end
    sb_add_string(sb, "LABEL ");
    sb_add_string(sb, if_end);
    sb_add_string(sb, "\n");

    free(if_else_start);
    free(if_end);
}
static void generate_assign(StringBuffer* sb, char* name, Expr* expr, int frame) {
    push_expr(sb, expr);
    char* var = var_to_str(name, frame);
    sb_add_string(sb, "POPS ");
    sb_add_string(sb, var);
    sb_add_string(sb, "\n");
    sb_add_string(sb, "CLEARS\n");
    free(var);
}
static void generate_decl(StringBuffer* sb, char* name, Expr* expr, int frame) {
    char* var = var_to_str(name, frame);
    sb_add_string(sb, "DEFVAR ");
    sb_add_string(sb, var);
    sb_add_string(sb, "\n");
    free(var);
    generate_assign(sb, name, expr, frame);
}
static void generate_return(StringBuffer* sb, Expr* expr) {
    push_expr(sb, expr);
    sb_add_string(sb, "RETURN\n");
}

static void generate_stmt(StringBuffer* sb, Stmt* stmt, const char* func_name, unsigned int* while_counter,
                          unsigned int* if_counter) {
    switch (stmt->type) {
    case STMT_DECL: {
        generate_decl(sb, stmt->data.decl.name, stmt->data.decl.value, FRAME);
        break;
    }
    case STMT_ASSIGN: {
        generate_assign(sb, stmt->data.assign.name, stmt->data.assign.value, FRAME);
        break;
    }
    case STMT_IF: {
        generate_if(sb, stmt->data.if_stmt.cond, stmt->data.if_stmt.then_block, func_name, while_counter, if_counter);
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
    default:
        break;
    }
}

// Funcs:
static void generate_func(StringBuffer* sb, Func* func) {
    unsigned int while_counter = 0;
    unsigned int if_counter    = 0;

    // LABEL func_name
    sb_add_string(sb, "LABEL ");
    sb_add_string(sb, func->name);
    sb_add_string(sb, "\n");

    sb_add_string(sb, "CREATEFRAME\n");
    sb_add_string(sb, "PUSHFRAME\n");

    // DEFVAR x
    // POPS x
    for (size_t i = 0; i < func->param_count; i++) {
        char* var = var_to_str(func->params[i].param_name, FRAME);
        sb_add_string(sb, "DEFVAR ");
        sb_add_string(sb, var);
        sb_add_string(sb, "\n");
        sb_add_string(sb, "POPS ");
        sb_add_string(sb, var);
        sb_add_string(sb, "\n");
        free(var);
    }

    // telo
    Stmt* return_stmt = NULL;
    for (size_t i = 0; i < func->func_body->count; i++) {
        Stmt* stmt = func->func_body->statements[i];
        generate_stmt(sb, stmt, func->name, &while_counter, &if_counter);
        if (stmt->type == STMT_RETURN) {
            return_stmt = stmt;
            break;
        }
    }

    // POPFRAME
    // PUSHS return_value or nil
    // RETURN
    sb_add_string(sb, "POPFRAME\n");
    if (return_stmt == NULL) {
        sb_add_string(sb, "PUSHS nil@nil\n");
        sb_add_string(sb, "RETURN\n");
    } else {
        generate_return(sb, return_stmt->data.return_value);
    }
}

// Prog:
char* generate_code(Prog* prog) {
    StringBuffer* sb = sb_create(1024);
    if (!sb)
        return NULL;

    for (size_t i = 0; i < prog->count; i++) {
        Func* func = prog->funcs[i];
        generate_func(sb, func);
    }

    return sb_to_string_and_free(sb);
}
