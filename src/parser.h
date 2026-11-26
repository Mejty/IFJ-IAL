#ifndef PARSER_H
#define PARSER_H

#include "scanner.h"
#include "token.h"
#include <stdbool.h>

typedef struct {
    Token   cur;
    Token   next;
    bool    has_next;    // je hodnota v next?
    Buffer* buff;
} Parser;

void   parser_init(Parser* p, Buffer* buff);
void   parser_advance(Parser* p);
Token* parser_peek(Parser* p);
void   parser_free(Parser* p);

#endif
