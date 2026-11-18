#include "../include/scanner.h"
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// static ??
int curr_line = 1;
int curr_col  = 1;
int c         = EOF;

typedef struct {
    const char* name;
    TokenType   type;
} Keyword;

typedef enum {
    START,
    GT,
    LT,
    SLASH,
    EQUALS_S,
    EXCLAM_M,
    STRING,
    MULTILINE_STRING,
    DOT,
    LINE_COMMENT,
    BLOCK_COMMENT,
    NUM,
    DOUBLE,
    ID,
    KW,
    MAIN

} STATES;

static const Keyword keywords[] = {{"def", TOK_KW_DEF},   {"do", TOK_KW_DO},         {"Double", TOK_KW_DOUBLE},
                                   {"else", TOK_KW_ELSE}, {"if", TOK_KW_IF},         {"import", TOK_KW_IMPORT},
                                   {"Int", TOK_KW_INT},   {"return", TOK_KW_RETURN}, {"String", TOK_KW_STRING},
                                   {"then", TOK_KW_THEN}, {"Unit", TOK_KW_UNIT},     {"val", TOK_KW_VAL},
                                   {"var", TOK_KW_VAR},   {"while", TOK_KW_WHILE}};

void keyword_lookup(Buffer* buff, Token* token) {
    int  keywords_len = sizeof(keywords) / sizeof(Keyword);    // kdyby se přidávaly klíčová slova z rozšíření
    bool found        = false;

    for (int i = 0; i < keywords_len; i++) {
        if (strcmp(buff->data, keywords[i].name) == 0) {
            found       = true;
            token->type = keywords[i].type;
            break;
        }
    }

    if (!found) {
        token->type               = TOK_ID;
        token->value.string_value = buffer_copy(buff);
    }
}

void token_coordinates(Token* token) {
    token->line_num = curr_line;
    token->col_num  = curr_col;
}

void token_double_ready(Token* token, Buffer* buff) {
    token->value.double_value = strtod(buff->data, NULL);
    buffer_reset(buff);
    token->type = TOK_DOUBLE;
    token_coordinates(token);
}

Token get_next_token(Buffer* buff)    // NOLINT(readability-function-cognitive-complexity)
{
    Token token = {0};
    c           = getchar();

    STATES state = START;

    while (true) {
        switch (state) {
        case START:
            if (c == EOF) {
                token.type = TOK_EOF;
                token_coordinates(&token);
                return token;
            }
            if (c == '\n') {
                curr_col = 1;
                curr_line++;
                c = getchar();
            }    // TODO: mozna pripad ('\n')
            // NOLINTNEXTLINE(clang-analyzer-security.ArrayBound)
            else if (isspace(c)) {
                curr_col++;
                c = getchar();
            }

            else if (c == '+') {
                token.type = TOK_PLUS;
                token_coordinates(&token);
                return token;
            } else if (c == '-') {
                token.type = TOK_MINUS;
                token_coordinates(&token);
                return token;
            } else if (c == '*') {
                token.type = TOK_MUL;
                token_coordinates(&token);
                return token;
            } else if (c == '/') {
                state = SLASH;
            } else if (c == '(') {
                token.type = TOK_LPAREN;
                token_coordinates(&token);
                return token;
            } else if (c == ')') {
                token.type = TOK_RPAREN;
                token_coordinates(&token);
                return token;
            } else if (c == ',') {
                token.type = TOK_COMMA;
                token_coordinates(&token);
                return token;
            } else if (c == ':') {
                token.type = TOK_COLON;
                token_coordinates(&token);
                return token;
            } else if (c == ';') {
                token.type = TOK_SEMICOLON;
                token_coordinates(&token);
                return token;
            }

            else if (c == '<') {
                state = LT;
            } else if (c == '>') {
                state = GT;
            } else if (c == '=') {
                state = EQUALS_S;
            } else if (c == '!') {
                state = EXCLAM_M;
            } else if (c == '"') {
                state = STRING;
            } else if (c == '@') {
                state = MAIN;
            } else if (c == '.') {
                state = DOT;
            }

            // NOLINTNEXTLINE(clang-analyzer-security.ArrayBound)
            else if (isdigit(c)) {
                state = NUM;
                buffer_add_char(buff, (char)c);
            }
            // NOLINTNEXTLINE(clang-analyzer-security.ArrayBound)
            else if (isalpha(c) || c == '_') {
                state = ID;
            }

            else {
                exit(1);
            }    // TODO: (neznamy znak)
            break;

        case MAIN: {
            int a = 0;
            // NOLINTNEXTLINE(clang-analyzer-security.ArrayBound)
            while (isalpha(c = getchar()) && a < 4) {
                a++;
                curr_col++;
                buffer_add_char(buff, (char)c);
            }

            // NOLINTNEXTLINE(clang-analyzer-security.ArrayBound)
            if (!isalnum(c) && c != '_')    // kontrola ze za @main je platny znak
            {
                (void)ungetc(c, stdin);     // FIX: ungetc() vraci EOF pri chybe

                if (strcmp(buff->data, "main") == 0) {
                    buffer_reset(buff);
                    token.type = TOK_MAIN;
                    token_coordinates(&token);
                    return token;
                }

                buffer_reset(buff);
                exit(1);    // TODO: error
            }

            // ERROR
            exit(1);    // TODO: error
        }

        case DOT:
            c = getchar();
            if (isdigit(c)) {
                curr_col++;
                buffer_add_char(buff, '.');
                buffer_add_char(buff, (char)c);
                state = DOUBLE;
            } else {
                (void)ungetc(c, stdin);
                token.type = TOK_DOT;
                token_coordinates(&token);
                return token;
            }
            break;

        case LT:
            c = getchar();
            curr_col++;
            if (c == '=') {
                token.type = TOK_LE;
                token_coordinates(&token);
                return token;
            }

            (void)ungetc(c, stdin);
            curr_col--;
            token.type = TOK_LT;
            token_coordinates(&token);
            return token;

        case GT:
            c = getchar();
            curr_col++;
            if (c == '=') {
                token.type = TOK_GE;
                token_coordinates(&token);
                return token;
            }

            (void)ungetc(c, stdin);
            curr_col--;
            token.type = TOK_GT;
            token_coordinates(&token);
            return token;

        case SLASH:
            c = getchar();
            curr_col++;
            if (c != '/' && c != '*') {
                (void)ungetc(c, stdin);
                curr_col--;
                token.type = TOK_DIV;
                token_coordinates(&token);
                return token;
            }

            if (c == '/') {
                state = LINE_COMMENT;
            }

            else if (c == '*') {
                state = BLOCK_COMMENT;
            }

            break;

        case LINE_COMMENT:
            while ((c = getchar()) != '\n' && c != EOF) {
                curr_col++;
            }
            state = START;
            break;

        case BLOCK_COMMENT:
            while ((c = getchar()) != EOF) {
                curr_col++;
                if (c == '*') {
                    c = getchar();
                    if (c == EOF) {
                        exit(1);
                    }    // TODO: chyba ze blokovy komentar by nemel koncit neuzavreny

                    if (c == '/') {
                        c = getchar();         // načtení nového znaku před návratem do počátečního stavu
                        curr_col += 2;
                        state = START;
                        break;
                    }

                    (void)ungetc(c, stdin);    // nemelo by tu byt --curr_col ?? // proc tady vubec je??
                }

                if (c == '\n') {
                    curr_line++;
                    curr_col = 1;
                }
            }
            if (c == EOF) {
                exit(1);
            }    // TODO: chyba ze blokovy komentar by nemel koncit neuzavreny

            break;

        case EQUALS_S:
            c = getchar();
            curr_col++;
            if (c == '=') {
                token.type = TOK_EQ;
                token_coordinates(&token);
                return token;
            }

            (void)ungetc(c, stdin);
            curr_col--;
            token.type = TOK_ASSIGN;
            token_coordinates(&token);

            return token;

        case EXCLAM_M:    // TODO: kdyby bylo rozsireni pro boolthen pak doplnit unarni negaci
            c = getchar();
            curr_col++;
            if (c == '=') {
                token.type = TOK_NEQ;
                token_coordinates(&token);
                return token;
            }

            exit(1);    // todo: error

        case STRING: {
            bool in_string = false;
            while ((c = getchar()) != '"' && c != '\n' && c != EOF) {
                in_string = true;
                curr_col++;
                if (c == '\\') {
                    c = getchar();
                    curr_col++;
                    switch (c) {
                    case '\\':
                        buffer_add_char(buff, '\\');
                        break;

                    case '"':
                        buffer_add_char(buff, '"');
                        break;

                    case 'n':
                        buffer_add_char(buff, '\n');
                        break;

                    case 'r':
                        buffer_add_char(buff, '\r');
                        break;

                    case 't':
                        buffer_add_char(buff, '\t');
                        break;

                    default:
                        exit(1);    // TODO: error (neplatna ukoncovaci sekvence)
                        break;
                    }
                }

                buffer_add_char(buff, (char)c);
            }

            curr_col++;
            if (c == '"') {
                c = getchar();
                if (c == '"' && in_string == false) {
                    curr_col++;
                    state = MULTILINE_STRING;
                    break;
                }

                (void)ungetc(c, stdin);
                token.value.string_value = buffer_copy(buff);
                buffer_reset(buff);
                token.type = TOK_STRING;
                token_coordinates(&token);

                return token;
            }

            if (c == '\n' || c == EOF) {
                exit(1);
            }    // TODO: error

            break;
        }

        case MULTILINE_STRING:
            while ((c = getchar()) != EOF) {
                curr_col++;
                if (c == '"') {
                    curr_col++;

                    c = getchar();
                    if (c == EOF) {
                        exit(1);
                    }    // TODO: error

                    if (c == '"') {
                        curr_col++;
                        c = getchar();
                        if (c == EOF) {
                            exit(1);
                        }    // TODO: error

                        if (c == '"') {
                            token.value.string_value = buffer_copy(buff);
                            buffer_reset(buff);
                            token.type = TOK_STRING;
                            token_coordinates(&token);
                            return token;
                        }
                        buffer_add_char(buff, '"');
                    }
                    buffer_add_char(buff, '"');
                }
                buffer_add_char(buff, (char)c);
                if (c == '\n') {
                    curr_line++;
                    curr_col = 1;
                }
            }

            exit(1);    // TODO: error (string konci EOF)
            break;

        case NUM:
            if (c == '0') {
                c = getchar();

                if (isdigit(c)) {
                    exit(1);
                }    // TODO: error (nenulovy int nesmi zacinat 0)

                (void)ungetc(c, stdin);
            }

            while (isdigit(c = getchar()) || c == '_') {
                if (isdigit(c)) {
                    buffer_add_char(buff, (char)c);
                } else {
                    c = getchar();
                    if (!isdigit(c)) {
                        exit(1);
                    }    // TODO: error (vic '_' za sebou)
                    (void)ungetc(c, stdin);
                }
                curr_col++;
            }
            if (c == '.')    // mozny prechod na double
            {
                c = getchar();
                if (!isdigit(c)) {
                    exit(1);
                }    // TODO: error (desetinna cast je povinna)
                (void)ungetc(c, stdin);

                buffer_add_char(buff, '.');
                state = DOUBLE;
                curr_col++;
                break;
            }

            (void)ungetc(c, stdin);

            token.value.int_value = (int)strtol(buff->data, NULL, 10);

            buffer_reset(buff);
            token.type = TOK_INT;
            token_coordinates(&token);

            return token;

        case DOUBLE:
            while (isdigit(c = getchar()) || c == '_') {
                if (isdigit(c)) {
                    buffer_add_char(buff, (char)c);
                } else {
                    c = getchar();
                    if (!isdigit(c)) {
                        exit(1);
                    }    // TODO: error (vic '_' za sebou)

                    (void)ungetc(c, stdin);
                }
                curr_col++;
            }
            curr_col++;

            if (c == 'e' || c == 'E') {
                buffer_add_char(buff, (char)c);

                c = getchar();
                if (c == '+' || c == '-' || isdigit(c)) {
                    curr_col++;
                    buffer_add_char(buff, (char)c);

                    if (c == '+' || c == '-') {
                        c = getchar();
                        if (!isdigit(c)) {
                            exit(1);
                        }    // TODO: error (za +/- musi byt cislice)
                        (void)ungetc(c, stdin);
                    }

                    while (isdigit(c = getchar()) || c == '_') {
                        if (isdigit(c)) {
                            buffer_add_char(buff, (char)c);
                        } else {
                            c = getchar();
                            if (!isdigit(c)) {
                                exit(1);
                            }    // TODO: error (vic '_' za sebou)
                            (void)ungetc(c, stdin);
                        }
                        curr_col++;
                    }

                    if (c == 'd' || c == 'D') {
                        curr_col++;
                        token_double_ready(&token, buff);
                        return token;
                    }

                    (void)ungetc(c, stdin);
                    token_double_ready(&token, buff);
                    return token;
                }

                // ERROR
                exit(1);    // TODO: error (za exponentem musi byt +/- nebo cislo)
            }

            if (c == 'd' || c == 'D') {
                curr_col++;
                token_double_ready(&token, buff);
                return token;
            }

            (void)ungetc(c, stdin);
            token_double_ready(&token, buff);
            return token;

        case ID:    // TODO: '_' samotne mozna neni platny identifikator
            do {
                buffer_add_char(buff, (char)c);
                curr_col++;
            } while ((isalnum(c = getchar()) || c == '_') && (!isspace(c)) && c != EOF);

            (void)ungetc(c, stdin);

            keyword_lookup(buff, &token);
            buffer_reset(buff);
            token_coordinates(&token);

            return token;

        default:
            exit(1);    // TODO: chyba
        }
    }
}
