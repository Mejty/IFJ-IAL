#ifndef SCANNER_H
#define SCANNER_H

#include "buffer.h"
#include "token.h"

Token get_next_token(buffer* buff);
Token scan_token(buffer* buff);
void token_coordinates(Token* token);
//void token_free(Token* token);
void keyword_lookup(buffer* buff, Token* token);
void token_double_ready(Token* token, buffer* buff);

#endif
