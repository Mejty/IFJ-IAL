#include "../include/buffer.h"
#include "../include/code_generator.h"
#include "../include/ll.h"
#include "../include/semantics.h"
#include "../include/symtable.h"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char** argv) {
    if (argc != 1) {
        (void)fprintf(stderr, "USAGE: ./ifj26 < path/to/file.scala\n");
        return 99;
    }
    (void)argv;

    Buffer buffer;
    buffer_init(&buffer);
    Parser parser;
    parser_init(&parser, &buffer);
    Symtable* table = symtable_init();

    ASTProgram* prog = parse_program(&parser);

    bool ok = semantics_analyze(prog, table);
    if (!ok) {
        prog_free(prog);
        symtable_free(table);
        parser_free(&parser);
        buffer_free(&buffer);
        return 99;
    }

    char* code = generate_code(prog);
    printf("%s", code);

    free(code);
    prog_free(prog);
    symtable_free(table);
    parser_free(&parser);
    buffer_free(&buffer);
    return 0;
}
