#ifndef TOKEN_H
#define TOKEN_H

// typy tokenů podle obsahu
typedef enum {
    // specialni znaky
    TOK_EOF,
    TOK_EOL,
    TOK_INDENT,
    TOK_DEDENT,

    // id a datove typy
    TOK_ID,
    TOK_INT,
    TOK_DOUBLE,
    TOK_STRING,

    // klicova slova
    TOK_KW_DEF,
    TOK_KW_DO,
    TOK_KW_DOUBLE,
    TOK_KW_ELSE,
    TOK_KW_IF,
    TOK_KW_IMPORT,
    TOK_KW_INT,
    TOK_KW_RETURN,
    TOK_KW_STRING,
    TOK_KW_THEN,
    TOK_KW_UNIT,
    TOK_KW_VAL,
    TOK_KW_VAR,
    TOK_KW_WHILE,

    // main
    TOK_MAIN,

    // operatory
    TOK_PLUS,
    TOK_MINUS,
    TOK_MUL,
    TOK_DIV,
    TOK_LT,
    TOK_LE,
    TOK_GT,
    TOK_GE,
    TOK_EQ,
    TOK_NEQ,
    TOK_ASSIGN,

    // zavorky, oddelovace
    TOK_LPAREN,
    TOK_RPAREN,
    TOK_COMMA,
    TOK_COLON,
    TOK_SEMICOLON,
    TOK_DOT
} TokenType;

typedef struct {
    TokenType type;
    union {          // datovy typ tokenu
        int    int_value;
        double double_value;
        char*  string_value;
    } value;
    int line_num;    // cislo radku a sloupce pro chybove hlaseni
    int col_num;
} Token;

#endif
