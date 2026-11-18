#ifndef SEMANTICS_H
#define SEMANTICS_H

#include "ast.h"
#include "symtable.h"

bool semantics_analyze(ASTProgram* program, Symtable* glob_symtable);

#endif
