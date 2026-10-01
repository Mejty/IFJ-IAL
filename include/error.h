#ifndef ERROR_H
#define ERROR_H

#include <stdio.h>

#define DEBUG_MSG(msg) printf("[DEBUG]:\n File: %s, (File: %s, Line: %d): %s\n", __FILE__, __func__, __LINE__, msg)

#endif