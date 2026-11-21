/*
-- kod vygenerovany AI
Prompt: napis testy pro parser (rekurzivni sestup) vcetne vyrazu ktere jsou reseny pomoci PSA. vyuzij knihovnu
criterion. vetsinu testu pis jako blackbox.
*/

#include <stdio.h>
// Testovaci nahrada scanneru: get_next_token cte zdroj nastaveny pres lex_reset().
// Vyrabi EOL / INDENT / DEDENT podle odsazeni (2 mezery). Uvnitr zavorek odsazeni
// ani konce radku neresi. Slinkujte MISTO scanner.c.
#include "buffer.h"
#include "test_helpers.h"
#include "token.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

static const char* src;
static size_t      pos;
static int         line, ind_top, pending_dedents, paren, at_line_start, last_was_eol;
static int         indents[64];

void lex_reset(const char* s) {
    src             = s;
    pos             = 0;
    line            = 1;
    ind_top         = 0;
    pending_dedents = 0;
    paren           = 0;
    at_line_start   = 1;
    last_was_eol    = 1;
}
static Token mk(TokenType t) {
    Token k;
    memset(&k, 0, sizeof k);
    k.type     = t;
    k.line_num = line;
    return k;
}
static const struct {
    const char* s;
    TokenType   t;
} kw[] = {{"def", TOK_KW_DEF},   {"do", TOK_KW_DO},         {"Double", TOK_KW_DOUBLE},
          {"else", TOK_KW_ELSE}, {"if", TOK_KW_IF},         {"import", TOK_KW_IMPORT},
          {"Int", TOK_KW_INT},   {"return", TOK_KW_RETURN}, {"String", TOK_KW_STRING},
          {"then", TOK_KW_THEN}, {"Unit", TOK_KW_UNIT},     {"val", TOK_KW_VAL},
          {"var", TOK_KW_VAR},   {"while", TOK_KW_WHILE},   {0, 0}};

Token get_next_token(Buffer* b) {
    (void)b;
    if (pending_dedents > 0) {
        pending_dedents--;
        return mk(TOK_DEDENT);
    }
    for (;;) {
        if (at_line_start && paren == 0) {
            size_t p   = pos;
            int    col = 0;
            while (src[p] == ' ') {
                col++;
                p++;
            }
            if (src[p] == '\n') {
                pos = p + 1;
                line++;
                continue;
            }
            if (src[p] == '\0') {
                pos           = p;
                at_line_start = 0;
                continue;
            }
            pos           = p;
            at_line_start = 0;
            int cur       = ind_top ? indents[ind_top - 1] : 0;
            if (col > cur) {
                indents[ind_top++] = col;
                return mk(TOK_INDENT);
            }
            if (col < cur) {
                while (ind_top && indents[ind_top - 1] > col) {
                    ind_top--;
                    pending_dedents++;
                }
                pending_dedents--;
                return mk(TOK_DEDENT);
            }
        }
        char c = src[pos];
        if (c == '\0') {
            if (!last_was_eol) {
                last_was_eol = 1;
                return mk(TOK_EOL);
            }
            if (ind_top > 0) {
                ind_top--;
                return mk(TOK_DEDENT);
            }
            return mk(TOK_EOF);
        }
        if (c == ' ' || c == '\t' || c == '\r') {
            pos++;
            continue;
        }
        if (c == '\n') {
            pos++;
            int l = line;
            line++;
            if (paren > 0)
                continue;
            at_line_start = 1;
            if (last_was_eol)
                continue;
            Token t      = mk(TOK_EOL);
            t.line_num   = l;
            last_was_eol = 1;
            return t;
        }
        last_was_eol = 0;
        if (isdigit((unsigned char)c)) {
            size_t s   = pos;
            int    dbl = 0;
            while (isdigit((unsigned char)src[pos]))
                pos++;
            if (src[pos] == '.' && isdigit((unsigned char)src[pos + 1])) {
                dbl = 1;
                pos++;
                while (isdigit((unsigned char)src[pos]))
                    pos++;
            }
            Token t = mk(dbl ? TOK_DOUBLE : TOK_INT);
            char  tmp[64];
            snprintf(tmp, sizeof tmp, "%.*s", (int)(pos - s), src + s);
            if (dbl)
                t.value.double_value = atof(tmp);
            else
                t.value.int_value = atoi(tmp);
            return t;
        }
        if (isalpha((unsigned char)c) || c == '_') {
            size_t s = pos;
            while (isalnum((unsigned char)src[pos]) || src[pos] == '_')
                pos++;
            char* w = strndup(src + s, pos - s);
            for (int i = 0; kw[i].s; i++)
                if (!strcmp(w, kw[i].s)) {
                    free(w);
                    return mk(kw[i].t);
                }
            Token t              = mk(TOK_ID);
            t.value.string_value = w;
            return t;
        }
        if (c == '"') {
            size_t s = ++pos;
            while (src[pos] && src[pos] != '"')
                pos++;
            Token t              = mk(TOK_STRING);
            t.value.string_value = strndup(src + s, pos - s);
            pos++;
            return t;
        }
        if (c == '@') {
            pos += 5;
            return mk(TOK_MAIN);
        }
        pos++;
        switch (c) {
        case '+':
            return mk(TOK_PLUS);
        case '-':
            return mk(TOK_MINUS);
        case '*':
            return mk(TOK_MUL);
        case '/':
            return mk(TOK_DIV);
        case '<':
            if (src[pos] == '=') {
                pos++;
                return mk(TOK_LE);
            }
            return mk(TOK_LT);
        case '>':
            if (src[pos] == '=') {
                pos++;
                return mk(TOK_GE);
            }
            return mk(TOK_GT);
        case '=':
            if (src[pos] == '=') {
                pos++;
                return mk(TOK_EQ);
            }
            return mk(TOK_ASSIGN);
        case '!':
            if (src[pos] == '=') {
                pos++;
                return mk(TOK_NEQ);
            }
            break;
        case '(':
            paren++;
            return mk(TOK_LPAREN);
        case ')':
            paren--;
            return mk(TOK_RPAREN);
        case ',':
            return mk(TOK_COMMA);
        case ':':
            return mk(TOK_COLON);
        case ';':
            return mk(TOK_SEMICOLON);
        case '.':
            return mk(TOK_DOT);
        }
        fprintf(stderr, "test lexer: neznamy znak '%c'\n", c);
        exit(1);
    }
}
