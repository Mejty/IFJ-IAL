#ifndef STACK_H
#define STACK_H

#include <stdbool.h>
#include <stddef.h>
#include "ast.h"

#define STACK_INIT_CAP 16

typedef enum { // serazeni podle priorit ze zadani
    SYM_UNARY_MINUS, 
    SYM_MUL, SYM_DIV, 
    SYM_PLUS, SYM_MINUS, 
    SYM_LT, SYM_LE, SYM_GT, SYM_GE, 
    SYM_EQ, SYM_NEQ, 
    SYM_END, SYM_ID, SYM_LPAREN, SYM_RPAREN, // $ id ( )
    SYM_E, SYM_STOP // neterminal E a zarazka < (> neni potreba protoze zpusobi okamzitou redukci)
} PSASymbol;

typedef struct {
    PSASymbol sym;
    Expr *node; // ukazatel na AST uzel vyrazu
    int line;
} StackItem;

typedef struct {
    StackItem *items;
    size_t size;
    size_t cap;
} Stack;

bool stack_init(Stack *s); // inicializuje stack
void stack_free(Stack *s); // uvolni stack z pameti
bool stack_push(Stack *s, StackItem item); // pushne na vrchol zasobniku
bool stack_pop(Stack *s, StackItem *ret); // popne vrchol a vrati prvek
StackItem *stack_top(Stack *s); // vrati vrchol zasobniku
StackItem *stack_top_terminal(Stack *s); // vrati nejvrchnejsi terminal
bool stack_insert_stop_after_top_terminal(Stack *s); // vlozi zarazku < za nejvrchnejsi terminal

#endif