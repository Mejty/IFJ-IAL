#ifndef CODE_GENERATOR_H
#define CODE_GENERATOR_H

#include "ast.h"

typedef struct {
    char*  code;
    size_t length;
    size_t size;
} StringBuffer;

char* generate_code(Prog* prog);

#endif
