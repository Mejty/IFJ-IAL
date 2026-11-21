#include "../include/parser.h"
#include <stdlib.h>

void parser_init(Parser* p, Buffer* buff) {
    p->buff     = buff;
    p->has_next = false;
    p->cur.type = TOK_EOF;    // 0
    parser_advance(p);
}

void parser_advance(Parser* p) {
    if (p->cur.type == TOK_ID || p->cur.type == TOK_STRING) {
        free(p->cur.value.string_value);
    }
    if (p->has_next) {
        p->cur      = p->next;
        p->has_next = false;
    } else {
        p->cur = get_next_token(p->buff);
    }
}

Token* parser_peek(Parser* p) {
    if (!p->has_next) {
        p->next     = get_next_token(p->buff);
        p->has_next = true;
    }
    return &p->next;
}

void parser_free(Parser* p) {
    if (p->cur.type == TOK_ID || p->cur.type == TOK_STRING) {
        free(p->cur.value.string_value);
        p->cur.value.string_value = NULL;
    }
    if (p->has_next) {
        if (p->next.type == TOK_ID || p->next.type == TOK_STRING) {
            free(p->next.value.string_value);
            p->cur.value.string_value = NULL;
        }
        p->has_next = false;
    }
}
