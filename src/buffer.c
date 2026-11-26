#include "../include/buffer.h"
#include <stdlib.h>
#include <string.h>

void buffer_init(Buffer* buff) {
    buff->data[0] = '\0';
    buff->len     = 0;
}

void buffer_add_char(Buffer* buff, char c) {
    if (buff->len + 1 > BUFFER_CAP) {
        exit(99);
    }

    buff->data[buff->len++] = c;
    buff->data[buff->len]   = '\0';
}

void buffer_reset(Buffer* buff) {
    buff->len     = 0;
    buff->data[0] = '\0';
}

// zkopiruje
char* buffer_copy(const Buffer* buff) {
    char* dest = malloc(buff->len + 1);
    if (dest == NULL) {
        exit(99);
    }    // TODO: error(99)

    memcpy(dest, buff->data, buff->len + 1);
    return dest;
}
