#include "../include/stack.h"
#include "../include/psa.h"
#include "../include/token.h"
#include "../include/ast.h"
#include <stdlib.h>

typedef enum { PSA_ERR, PSA_LT, PSA_EQ, PSA_GT } PSARel;

#define TABLE_SIZE (SYM_RPAREN + 1) // posledni terminal v enum PSASymbol + 1

static const PSARel psaTable[TABLE_SIZE][TABLE_SIZE] = { // radek predstavuje symbol na stacku
    {PSA_LT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_LT,	PSA_LT,	PSA_GT},        // unarni -
    {PSA_LT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_LT,	PSA_LT,	PSA_GT},        // *
    {PSA_LT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_LT,	PSA_LT,	PSA_GT},        // /
    {PSA_LT,	PSA_LT,	PSA_LT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_LT,	PSA_LT,	PSA_GT},        // +
    {PSA_LT,	PSA_LT,	PSA_LT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_LT,	PSA_LT,	PSA_GT},        // -
    {PSA_LT,	PSA_LT,	PSA_LT,	PSA_LT,	PSA_LT,	PSA_ERR, PSA_ERR, PSA_ERR, PSA_ERR, PSA_GT,	PSA_GT,	PSA_GT,	PSA_LT,	PSA_LT,	PSA_GT},    // <
    {PSA_LT,	PSA_LT,	PSA_LT,	PSA_LT,	PSA_LT,	PSA_ERR, PSA_ERR, PSA_ERR, PSA_ERR, PSA_GT,	PSA_GT,	PSA_GT,	PSA_LT,	PSA_LT,	PSA_GT},    // <=
    {PSA_LT,	PSA_LT,	PSA_LT,	PSA_LT,	PSA_LT,	PSA_ERR, PSA_ERR, PSA_ERR, PSA_ERR, PSA_GT,	PSA_GT,	PSA_GT,	PSA_LT,	PSA_LT,	PSA_GT},    // >
    {PSA_LT,	PSA_LT,	PSA_LT,	PSA_LT,	PSA_LT,	PSA_ERR, PSA_ERR, PSA_ERR, PSA_ERR, PSA_GT,	PSA_GT,	PSA_GT,	PSA_LT,	PSA_LT,	PSA_GT},    // >=
    {PSA_LT,	PSA_LT,	PSA_LT,	PSA_LT,	PSA_LT,	PSA_LT,	PSA_LT,	PSA_LT,	PSA_LT,	PSA_ERR, PSA_ERR, PSA_GT,	PSA_LT,	PSA_LT,	PSA_GT},    // ==
    {PSA_LT,	PSA_LT,	PSA_LT,	PSA_LT,	PSA_LT,	PSA_LT,	PSA_LT,	PSA_LT,	PSA_LT,	PSA_ERR, PSA_ERR,PSA_GT,	PSA_LT,	PSA_LT,	PSA_GT},    // !=
    {PSA_LT,	PSA_LT,	PSA_LT,	PSA_LT,	PSA_LT,	PSA_LT,	PSA_LT,	PSA_LT,	PSA_LT,	PSA_LT,	PSA_LT,	PSA_ERR, PSA_LT,	PSA_LT, PSA_ERR},   // $
    {PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_ERR, PSA_ERR,PSA_GT},       // id
    {PSA_LT,	PSA_LT,	PSA_LT,	PSA_LT,	PSA_LT,	PSA_LT,	PSA_LT,	PSA_LT,	PSA_LT,	PSA_LT,	PSA_LT,	PSA_ERR, PSA_LT,	PSA_LT,	PSA_EQ},    // (
    {PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_GT,	PSA_ERR, PSA_ERR,PSA_GT},       // )
};

static PSASymbol token_to_sym(Token *t, PSASymbol prev, int lParenCount) {
    switch (t->type) {
        // operatory
        case TOK_MUL: return SYM_MUL;
        case TOK_DIV: return SYM_DIV;
        case TOK_PLUS: return SYM_PLUS;
        case TOK_MINUS: 
            // pokud je - za operandem nebo za ) je to binarni -
            if (prev == SYM_ID || prev == SYM_RPAREN) {
                return SYM_MINUS;
            }
            return SYM_UNARY_MINUS;
        case TOK_LT: return SYM_LT;
        case TOK_LE: return SYM_LE;
        case TOK_GT: return SYM_GT;
        case TOK_GE: return SYM_GE;
        case TOK_EQ: return SYM_EQ;
        case TOK_NEQ: return SYM_NEQ;
        // operandy
        case TOK_ID: 
        case TOK_INT:
        case TOK_DOUBLE:
        case TOK_STRING:
            return SYM_ID;
        // zavorky
        case TOK_LPAREN: return SYM_LPAREN;
        case TOK_RPAREN: 
            if (lParenCount > 0) {
                return SYM_RPAREN;
            }
            return SYM_END;
        default: return SYM_END;
    }
}

static bool is_operator(PSASymbol s) {
    return s >= SYM_MUL && s <= SYM_NEQ;
}

static Op symbol_to_op(PSASymbol sym) {
    switch (sym) {
    case SYM_MUL: return OP_MUL;
    case SYM_DIV: return OP_DIV;
    case SYM_PLUS: return OP_PLUS;
    case SYM_MINUS: return OP_MINUS;
    case SYM_LT: return OP_LT;
    case SYM_LE: return OP_LE;
    case SYM_GT: return OP_GT;
    case SYM_GE: return OP_GE;
    case SYM_EQ: return OP_EQ;
    case SYM_NEQ: return OP_NEQ;
    default:
        break;
    }
    return OP_NEG; // nemelo by nastat
}

static bool reduce(Stack *s) {
    int end = (int) s->size - 1;
    while (end >= 0 && s->items[end].sym != SYM_STOP) {
        end--;
    }
    if (end < 0) {
        return false;
    }

    StackItem *handle = &s->items[end + 1];
    int count = (int) s->size - 1 - end;
    Expr *e = NULL;

    if (count == 1 && handle[0].sym == SYM_ID) { // E :: id
        e = handle[0].node;
    } else if (count == 2 && handle[0].sym == SYM_UNARY_MINUS && handle[1].sym == SYM_E) { // E :: -E
        e = expr_new_unary(OP_NEG, handle[1].node, handle[0].line);
    } else if (count == 3 && handle[0].sym == SYM_E && is_operator(handle[1].sym) && handle[2].sym == SYM_E) { // E :: E op E
        e = expr_new_binary(handle[0].node, symbol_to_op(handle[1].sym), handle[2].node, handle[1].line);
    } else if (count == 3 && handle[0].sym == SYM_LPAREN && handle[1].sym == SYM_E && handle[2].sym == SYM_RPAREN) { // E :: (E)
        e = handle[1].node;
    } else {
        return false;
    }
    if (e == NULL) {
        exit(99);
    }
    
    s->size = (size_t) end;
    StackItem item = {SYM_E, e, e->line};
    return stack_push(s, item);
}
