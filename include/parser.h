#ifndef PARSER_H
#define PARSER_H

#include "token.h"
#include <stdbool.h>
#include "scanner.h"

typedef struct {
    Token cur;
    Token next;
    bool has_next; // je hodnota v next?
    buffer *buff;
} Parser;

void parser_init(Parser *p, buffer *buff);
void parser_advance(Parser *p);
Token *parser_peek(Parser *p);
void parser_free(Parser *p);

#endif
