#ifndef LL_INTERNAL_H
#define LL_INTERNAL_H

#include "../include/ast.h"
#include <stddef.h>

typedef struct {
    Stmt** items;
    size_t count;
    size_t cap;
} StmtList;

#endif
