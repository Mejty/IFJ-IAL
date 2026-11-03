#ifndef SCANNER_H
#define SCANNER_H

#include "buffer.h"
#include "token.h"

//množina stavů KA
typedef enum{
    Start,
    GT, LT, SLASH, EQUALS_S, EXCLAM_M, STRING, MULTILINE_STRING, DOT,
    LINE_COMMENT, BLOCK_COMMENT,
    NUM, DOUBLE, ID, KW,
    MAIN
        
} STATES;

Token get_next_token(buffer* buff);
void token_coordinates(Token* token);
//void token_free(Token* token);
void keyword_lookup(buffer* buff, Token* token);
void token_double_ready(Token* token, buffer* buff);

#endif