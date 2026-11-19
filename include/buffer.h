#ifndef BUFFER_H
#define BUFFER_H

typedef struct{
    char* data;
    int len;
    int cap;
} buffer;

void buffer_init(buffer* buff);
void buffer_add_char(buffer* buff, char c);
void buffer_reset(buffer* buff);
char* buffer_copy(buffer* buff);
void buffer_free(buffer* buff);

#endif
