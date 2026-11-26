#ifndef BUFFER_H
#define BUFFER_H

#define BUFFER_CAP 1024           // 1024 znaku bez znaku '\0'

typedef struct {
    char data[BUFFER_CAP + 1];    // buffer bude mit 1024 B velky buffer, pri preteceni vyhodi chybu 99
    int  len;
} Buffer;

void  buffer_init(Buffer* buff);
void  buffer_add_char(Buffer* buff, char c);
void  buffer_reset(Buffer* buff);
char* buffer_copy(const Buffer* buff);
void  buffer_free(Buffer* buff);

#endif
