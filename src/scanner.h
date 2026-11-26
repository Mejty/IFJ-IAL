#ifndef SCANNER_H
#define SCANNER_H

#include "buffer.h"
#include "token.h"

Token get_next_token(Buffer* buff);
Token scan_token(Buffer* buff);
void token_coordinates(Token* token);
//void token_free(Token* token);
void keyword_lookup(Buffer* buff, Token* token);
void token_double_ready(Token* token, Buffer* buff);

#endif
