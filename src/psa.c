#include "../include/stack.h"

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

    return stack_push(s, item);
}
