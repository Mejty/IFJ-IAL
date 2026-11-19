/*
-- kod vygenerovany AI
Prompt: napis testy pro parser (rekurzivni sestup) vcetne vyrazu ktere jsou reseny pomoci PSA. vyuzij knihovnu
criterion. vetsinu testu pis jako blackbox.
*/

#ifndef TEST_HELPERS_H
#define TEST_HELPERS_H
#include "ast.h"
#include "parser.h"
// nastavi zdroj pro testovaci lexer
void lex_reset(const char* s);
// cely zdroj (vcetne prologu) -> Prog*; pri syntakticke chybe proces skonci s kodem 2
ASTProgram* parse_full_prog(const char* src);
// "import ifj26.*\n" + body -> Prog*
ASTProgram* parse_body_prog(const char* body);
// textovy vypis AST (kanonicky tvar, viz test_helpers.c), vraci malloc'ed retezec
char* dump_prog(ASTProgram* p);
char* parse_full(const char* src);     // parse + dump + uvolneni
char* parse_body(const char* body);    // s prologem
char* expr_str(const char* expr);      // "def f() = <expr>\n" -> vypis vyrazu
// vytvori Parser nad zdrojem bez prologu (pro testy parseru/PSA samotneho)
void   raw_parser(Parser* p, const char* src);
size_t func_count_of(ASTProgram* p);
int    func_line_of(ASTProgram* p, size_t i);
int    stmt_line_of(ASTProgram* p, size_t f, size_t s);
#endif
