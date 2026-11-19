#include "../include/buffer.h"
#include "../include/code_generator.h"
#include "../include/ll.h"
#include "../include/semantics.h"
#include <stdio.h>

int main(int argc, char** argv) {
    if (argc != 1) {
        (void)fprintf(stderr, "USAGE: ./ifj26 < path/to/file.scala\n");
        return 0;
    }
    (void)argv;

    Buffer* buffer = NULL;
    buffer_init(buffer);
    Parser* parser = NULL;
    parser_init(parser, buffer);
    Symtable* table = symtable_init();

    ASTProgram* prog = parse_program(parser);

    bool ok = semantics_analyze(prog, table);
    if (!ok) {
        prog_free(prog);
        symtable_free(table);
        parser_free(parser);
        buffer_free(buffer);
    }

    generate_code(prog);

    prog_free(prog);
    symtable_free(table);
    parser_free(parser);
    buffer_free(buffer);
    return 0;
}
