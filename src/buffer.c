#include "../include/buffer.h"
#include <stdlib.h>
#include <string.h>

// TODO prepsat na stack (pouzivani co nejmin dynamicke pameti)

void buffer_init(Buffer* buff) {
    buff->data = malloc(16);
    if (buff->data == NULL) {
        exit(99);
    }    // TODO: error(99)
    buff->data[0] = '\0';
    buff->len     = 0;
    buff->cap     = 16;
}

void buffer_add_char(Buffer* buff, char c) {
    if (buff->len + 1 >= buff->cap) {
        int   new_cap = buff->cap * 2;
        char* tmp     = realloc(buff->data, new_cap);
        if (tmp == NULL) {
            exit(99);
        }    // TODO: error(99)
        buff->cap  = new_cap;
        buff->data = tmp;
    }
    buff->data[buff->len]     = c;
    buff->data[buff->len + 1] = '\0';
    buff->len++;
}

void buffer_reset(Buffer* buff) {
    buff->len     = 0;
    buff->data[0] = '\0';
}

// zkopiruje
char* buffer_copy(Buffer* buff) {
    char* dest = strdup(buff->data);
    if (dest == NULL) {
        exit(99);
    }    // TODO: error(99)
    return dest;
}

// uvolni pamet bufferu
void buffer_free(Buffer* buff) {
    free(buff->data);
    buff->data = NULL;
    buff->len  = 0;
    buff->cap  = 0;
}
