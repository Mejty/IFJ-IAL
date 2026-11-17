#include "code_generator_internal.h"
#include "ast.h"
#include <stdlib.h>
#include <string.h>

CodeBuffer* cb_create(size_t initial_capacity) {
    CodeBuffer* cb = malloc(sizeof(CodeBuffer));
    if (!cb)
        return NULL;

    cb->code = malloc(initial_capacity);
    if (!cb->code) {
        free(cb);
        return NULL;
    }

    cb->code[0] = '\0';
    cb->length  = 0;
    cb->size    = initial_capacity;
    return cb;
}
char* cb_to_string_and_free(CodeBuffer* cb) {
    if (cb == NULL)
        return NULL;
    char* code = cb->code;

    free(cb);

    return code;
}
void cb_add_line(CodeBuffer* cb, const char* line) {
    size_t line_length = strlen(line);
    if (cb->length + line_length + 2 > cb->size) {
        while (cb->length + line_length + 2 > cb->size) {
            cb->size *= 2;
        }
        char* new_code = realloc(cb->code, cb->size);
        if (!new_code)
            return;    // MEM ALOC FAIL
        cb->code = new_code;
    }

    strlcat(cb->code, line, cb->size);
    strlcat(cb->code, "\n", cb->size);
    cb->length += line_length + 1;
}

char* generate_code(Prog* prog) {
    CodeBuffer* cb = cb_create(1024);
    if (!cb)
        return NULL;

    cb_add_line(cb, "# Generated IFJcode26 code");
    cb_add_line(cb, "# Generated IFJcode26 code");
    cb_add_line(cb, "# Generated IFJcode26 code");

    return cb_to_string_and_free(cb);
}
