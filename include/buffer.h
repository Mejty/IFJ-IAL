#ifndef BUFFER_H
#define BUFFER_H

typedef struct {
    char* data;    // TODO: prepsat na stack (pouzivani co nejmin dynamicke pameti)
    int   len;
    int   cap;     // TODO: odstranit
} Buffer;

void  buffer_init(Buffer* buff);
void  buffer_add_char(Buffer* buff, char c);
void  buffer_reset(Buffer* buff);
char* buffer_copy(Buffer* buff);
void  buffer_free(Buffer* buff);

#endif
