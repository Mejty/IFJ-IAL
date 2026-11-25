#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdbool.h>
#include <string.h>
#include "../include/scanner.h"

#define INDENT_MAX 256              //max. hloubka vnoreni bloku (velikost zasobniku)
#define ERR_LEX 1                   //lexikalni chyba
#define ERR_SYNTAX 2                //syntakticka chyba (nesedici odsazeni)
#define ERR_INTERNAL 99             //interni chyba (napr. pretekl zasobnik)

static int indent_stack[INDENT_MAX] = {0};  //urovne odsazeni, dno je vzdy 0
static int indent_top = 0;                  //index vrcholu zasobniku

static int pending_dedents = 0;             //kolik dedentu jeste ceka na vraceni
static bool has_pending_token = false;      //je odlozeny token?
static Token pending_token;                 //token odlozeny za INDENT/DEDENT

static bool at_line_start = true;           //zacatek radku, zatim zadny token
static bool line_has_token = false;         //na aktualnim logickem radku uz byl token
static int line_indent = 0;                 //pocet mezer na zacatku aktualniho radku
static bool tab_seen = false;               //v odsazeni byl tab
static int logical_indent = 0;              //odsazeni zacatku aktualniho logickeho radku

static int paren_depth = 0;                 //hloubka kulatych zavorek
static bool cont_line_start = false;        //zacatek pokracovaciho radku uvnitr zavorek
static int cont_indent = 0;                 //pocet mezer na zacatku pokracovaciho radku

static int curr_line = 1;
static int curr_col = 1;
int c = EOF;

typedef struct{
    const char* name;
    TokenType type;
} Keyword;

//množina stavů KA
typedef enum
{
    Start,
    GT, LT, SLASH, EQUALS_S, EXCLAM_M, STRING, MULTILINE_STRING, DOT,
    LINE_COMMENT, BLOCK_COMMENT,
    NUM, DOUBLE, ID, KW,
    MAIN
        
} STATES;

static const Keyword Keywords[] =
{
    {"def", TOK_KW_DEF},
    {"do", TOK_KW_DO},
    {"Double", TOK_KW_DOUBLE},
    {"else", TOK_KW_ELSE},
    {"if", TOK_KW_IF},
    {"import", TOK_KW_IMPORT},
    {"Int", TOK_KW_INT},
    {"return", TOK_KW_RETURN},
    {"String", TOK_KW_STRING},
    {"then", TOK_KW_THEN},
    {"Unit", TOK_KW_UNIT},
    {"val", TOK_KW_VAL},
    {"var", TOK_KW_VAR},
    {"while", TOK_KW_WHILE}
};

void keyword_lookup(buffer* buff, Token* token)
{
    int keywords_len = sizeof(Keywords) / sizeof(Keyword);  //kdyby se přidávaly klíčová slova z rozšíření
    bool found = false;

    for(int i = 0; i < keywords_len; i++)
    {
        if(strcmp(buff->data, Keywords[i].name) == 0)
        {
            found = true;
            token->type = Keywords[i].type;
            break;
        }
    }

    if(!found)
    {
        token->type = TOK_ID;
        token->value.string_value = buffer_copy(buff);
    }
}

void token_coordinates(Token* token)
{
    token->line_num = curr_line;
    token->col_num = curr_col;
}

void token_double_ready(Token* token, buffer* buff)
{
    token->value.double_value = strtod(buff->data, NULL);
    buffer_reset(buff);
    token->type = TOK_DOUBLE;
    token_coordinates(token);
}

Token get_next_token(buffer* buff)
{
    Token token = {0};

    if(pending_dedents > 0)                 //dalsi DEDENT z vice uzavrenych bloku
    {
        pending_dedents--;
        token.type = TOK_DEDENT; token_coordinates(&token); return token;
    }
    if(has_pending_token)                   //token odlozeny za INDENT/DEDENT
    {
        has_pending_token = false;
        return pending_token;
    }

    Token t = scan_token(buff);

    if(t.type == TOK_EOL) return t;

    if(t.type == TOK_EOF)
    {
        if(line_has_token)                  //posledni radek bez \n -> nejdriv EOL
        {
            line_has_token = false;
            token.type = TOK_EOL; token_coordinates(&token); return token;
        }
        if(indent_top > 0)                  //uzavrit vsechny otevrene bloky
        {
            pending_dedents = indent_top - 1;
            indent_top = 0;
            pending_token = t; has_pending_token = true;
            token.type = TOK_DEDENT; token_coordinates(&token); return token;
        }
        return t;
    }

    line_has_token = true;
    if(cont_line_start)                     //prvni token pokracovaciho radku v zavorkach
    {
        cont_line_start = false;
        if(tab_seen) exit(1);               //TODO: error (tabulator v odsazeni)
        if(cont_indent <= logical_indent) exit(2);  //TODO: error (pokracovaci radek neni odsazen vic)
        return t;
    }
    if(!at_line_start) return t;            //neni prvni token na radku

    // prvni token na radku -> porovnat odsazeni s vrcholem zasobniku
    at_line_start = false;
    if(tab_seen) exit(1);                   //TODO: error (tabulator v odsazeni)
    logical_indent = line_indent;

    int top = indent_stack[indent_top];
    if(line_indent > top)                   //vetsi odsazeni -> zacina blok
    {
        if(indent_top + 1 >= INDENT_MAX) exit(99);
        indent_stack[++indent_top] = line_indent;
        pending_token = t; has_pending_token = true;
        token.type = TOK_INDENT; token_coordinates(&token); return token;
    }
    if(line_indent < top)                   //mensi odsazeni -> konci jeden nebo vic bloku
    {
        int closed = 0;
        while(indent_top > 0 && indent_stack[indent_top] > line_indent)
        {
            indent_top--;
            closed++;
        }
        if(indent_stack[indent_top] != line_indent) exit(2);   //TODO: error (odsazeni nesedi na zadnou uroven)

        pending_dedents = closed - 1;
        pending_token = t; has_pending_token = true;
        token.type = TOK_DEDENT; token_coordinates(&token); return token;
    }
    return t;                               //stejne odsazeni
}

//stavovy automat
Token scan_token(buffer* buff)
{
    Token token = {0};
    c = getchar();
    
    STATES state = Start;
    
    while(true)
    {
        switch(state)
        {
            case Start:
                if(c == EOF) {token.type = TOK_EOF; token_coordinates(&token); return token;}

                else if(c == '\n')
                {
                    curr_col = 1; curr_line++;
                    if(paren_depth > 0)             //uvnitr zavorek je \n jen bily znak
                    {
                        cont_line_start = true; cont_indent = 0; tab_seen = false;
                    }
                    else
                    {
                        at_line_start = true; line_indent = 0; tab_seen = false;
                        if(line_has_token)          //prazdne radky EOL nevraci
                        {
                            line_has_token = false;
                            token.type = TOK_EOL; token_coordinates(&token); return token;
                        }
                    }
                    c = getchar();
                }

                else if(c == ' ' || c == '\t')
                {
                    if(at_line_start || cont_line_start)
                    {
                        if(c == '\t') tab_seen = true;
                        else if(at_line_start) line_indent++;
                        else cont_indent++;
                    }
                    curr_col++; c = getchar();
                }

                else if(isspace(c)) {curr_col++; c = getchar();}

                else if(c == '+') {token.type = TOK_PLUS; token_coordinates(&token); return token;}
                else if(c == '-') {token.type = TOK_MINUS; token_coordinates(&token); return token;}
                else if(c == '*') {token.type = TOK_MUL; token_coordinates(&token); return token;}
                else if(c == '/') {state = SLASH;}
                else if(c == ',') {token.type = TOK_COMMA; token_coordinates(&token); return token;}
                else if(c == ':') {token.type = TOK_COLON; token_coordinates(&token); return token;}
                else if(c == ';') {token.type = TOK_SEMICOLON; token_coordinates(&token); return token;}
                else if(c == '(') {paren_depth++; token.type = TOK_LPAREN; token_coordinates(&token); return token;}
                else if(c == ')') {if(paren_depth > 0) paren_depth--; token.type = TOK_RPAREN; token_coordinates(&token); return token;}

                else if(c == '<') {state = LT;}
                else if(c == '>') {state = GT;}
                else if(c == '=') {state = EQUALS_S;}
                else if(c == '!') {state = EXCLAM_M;}
                else if(c == '"') {state = STRING;}
                else if(c == '@') {state = MAIN;}
                else if(c == '.') {state = DOT;}

                else if(isdigit(c)) {state = NUM; buffer_add_char(buff, c);}
                else if(isalpha(c) || c == '_') {state = ID;}

                else {exit(1);}             //TODO: (neznamy znak)
                break;

            case MAIN:
            {
                int a = 0;
                while(isalpha(c = getchar()) && a < 4)
                {
                    a++;
                    curr_col++;
                    buffer_add_char(buff, c);
                }

                if(!isalnum(c) && c != '_')         //kontrola ze za @main je platny znak
                {
                    ungetc(c, stdin);

                    if(strcmp(buff->data, "main") == 0)
                    {
                        buffer_reset(buff);
                        token.type = TOK_MAIN;
                        token_coordinates(&token);
                        return token;
                    }
                    else
                    {
                        buffer_reset(buff);
                        exit(1);                //TODO: error
                    }
                }
                else exit(1);           //TODO: error
                break;
            }

            case DOT:
                c = getchar();
                if(isdigit(c))
                {
                    curr_col++;
                    buffer_add_char(buff, '.');
                    buffer_add_char(buff, c);
                    state = DOUBLE;
                }
                else {ungetc(c, stdin); token.type = TOK_DOT; token_coordinates(&token); return token;}
                break;

            case LT:
                c = getchar(); curr_col++;
                if(c == '=') {token.type = TOK_LE; token_coordinates(&token); return token;}
                else {ungetc(c, stdin); curr_col--; token.type = TOK_LT; token_coordinates(&token); return token;}
                break;

            case GT:
                c = getchar(); curr_col++;
                if(c == '=') {token.type = TOK_GE; token_coordinates(&token); return token;}
                else {ungetc(c, stdin); curr_col--; token.type = TOK_GT; token_coordinates(&token); return token;}
                break;
            
            case SLASH:
                c = getchar(); curr_col++;
                if(c != '/' && c != '*')
                {
                    ungetc(c, stdin); curr_col--;
                    token.type = TOK_DIV;
                    token_coordinates(&token);
                    return token;
                }
                else if(c == '/') state = LINE_COMMENT;
                else if(c == '*') state = BLOCK_COMMENT;
                break;

            case LINE_COMMENT:
                while((c = getchar()) != '\n' && c != EOF) {curr_col++;}
                state = Start;
                break;
            
            case BLOCK_COMMENT:
            {
                int depth = 1;              // hloubka vnoreni komentaru
                bool had_newline = false;   // v komentari byl \n

                while(depth > 0)
                {
                    c = getchar();
                    if(c == EOF) exit(1);   //TODO: error (neukonceny blokovy komentar)
                    if(c == '\n') {curr_line++; curr_col = 1; had_newline = true; continue;}
                    curr_col++;

                    if(c == '*')
                    {
                        c = getchar();
                        if(c == '/') {depth--; curr_col++;}
                        else ungetc(c, stdin);
                    }
                    else if(c == '/')
                    {
                        c = getchar();
                        if(c == '*') {depth++; curr_col++;}
                        else ungetc(c, stdin);
                    }
                }
                c = getchar();
                state = Start;

                // komentar s koncem radku se chova jako konec radku
                if(had_newline && paren_depth == 0)
                {
                    at_line_start = true; line_indent = 0; tab_seen = false;
                    if(line_has_token)
                    {
                        line_has_token = false;
                        ungetc(c, stdin);
                        token.type = TOK_EOL; token_coordinates(&token); return token;
                    }
                }
                break;
            }

            case EQUALS_S:
                c = getchar(); curr_col++;
                if(c == '=') {token.type = TOK_EQ; token_coordinates(&token); return token;}
                else {ungetc(c, stdin); curr_col--; token.type = TOK_ASSIGN; token_coordinates(&token); return token;}
                break;

            case EXCLAM_M:                  //TODO: kdyby bylo rozsireni pro boolthen pak doplnit unarni negaci
                c = getchar(); curr_col++;
                if(c == '=') {token.type = TOK_NEQ; token_coordinates(&token); return token;}
                else {exit(1);}             //todo: error
                break;

            case STRING:
            {
                bool in_string = false;
                while((c = getchar()) != '"' && c != '\n' && c != EOF)
                {
                    in_string = true;
                    curr_col++;
                    if(c == '\\')
                    {
                        c = getchar(); curr_col++;
                        switch(c)
                        {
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
                                exit(1);        //TODO: error (neplatna ukoncovaci sekvence)
                                break;

                        }
                    }
                    else buffer_add_char(buff, c);

                }

                curr_col++;
                if(c == '"')
                {
                    c = getchar();
                    if(c == '"' && in_string == false) {curr_col++; state = MULTILINE_STRING; break;}

                    ungetc(c, stdin);
                    token.value.string_value = buffer_copy(buff);
                    buffer_reset(buff);
                    token.type = TOK_STRING;
                    token_coordinates(&token);
                    return token;
                }
                else if(c == '\n' || c == EOF) {exit(1);}   //TODO: error
                break;
            }
            
            case MULTILINE_STRING:
                while((c = getchar()) != EOF)
                {
                    curr_col++;
                    if(c == '"')
                    {
                        curr_col++;
                        c = getchar();
                        if(c == EOF) exit(1);       //TODO: error
                        if(c == '"')
                        {

                            curr_col++;
                            c = getchar();
                            if(c == EOF) exit(1);       //TODO: error
                            if(c == '"')
                            {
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
                    buffer_add_char(buff, c);
                    if(c == '\n') {curr_line++; curr_col = 1;}
                }

                exit(1);        //TODO: error (string konci EOF)
                break;

            case NUM:
                if(c == '0')
                {
                    c = getchar();
                    if(isdigit(c) || c == '_') {exit(1);}    //TODO: error (nenulovy int nesmi zacinat 0)
                    ungetc(c, stdin);
                }    

                while(isdigit(c = getchar()) || c == '_')
                {
                    if(isdigit(c)) buffer_add_char(buff, c);
                    else
                    {
                        c = getchar();
                        if(!isdigit(c)) {exit(1);}      //TODO: error (vic '_' za sebou)
                        ungetc(c, stdin);
                    }
                    curr_col++;
                }

                if(c == 'e' || c == 'E') {ungetc(c, stdin); state = DOUBLE; break;}

                if(c == '.')      //mozny prechod na double
                {
                    c = getchar();
                    if(!isdigit(c)) {exit(1);}  //TODO: error (desetinna cast je povinna)
                    ungetc(c, stdin);

                    buffer_add_char(buff, '.');
                    state = DOUBLE;
                    curr_col++;
                    break;
                }
                

                ungetc(c, stdin);

                token.value.int_value = strtol(buff->data, NULL, 10);
                buffer_reset(buff);
                token.type = TOK_INT;
                token_coordinates(&token);
                return token;

                break;

            case DOUBLE:
                while(isdigit(c = getchar()) || c == '_')
                {
                    if(isdigit(c)) buffer_add_char(buff, c);
                    else
                    {
                        c = getchar();
                        if(!isdigit(c)) {exit(1);}      //TODO: error (vic '_' za sebou)
                        ungetc(c, stdin);
                    }
                    curr_col++;
                }
                curr_col++;

                if(c == 'e' || c == 'E')
                {
                    buffer_add_char(buff, c);

                    c = getchar();
                    if(c == '+' || c == '-' || isdigit(c))
                    {
                        curr_col++;
                        buffer_add_char(buff, c);
                        if(c == '+' || c == '-')
                        {
                            c = getchar();
                            if(!isdigit(c)) {exit(1);}  //TODO: error (za +/- musi byt cislice)
                            ungetc(c, stdin);
                        }
                        
                        while(isdigit(c = getchar()) || c == '_')
                        {
                            if(isdigit(c)) buffer_add_char(buff, c);
                            else
                            {
                                c = getchar();
                                if(!isdigit(c)) {exit(1);}      //TODO: error (vic '_' za sebou)
                                ungetc(c, stdin);
                            }
                            curr_col++;
                        }

                        if(c == 'd' || c == 'D')
                        {
                            curr_col++;
                            token_double_ready(&token, buff);
                            return token;
                        }
                        else
                        {
                            ungetc(c, stdin);
                            token_double_ready(&token, buff);
                            return token;
                        }
                        
                    }
                    else {exit(1);}     //TODO: error (za exponentem musi byt +/- nebo cislo)

                }
                else if(c == 'd' || c == 'D')
                {
                    curr_col++;
                    token_double_ready(&token, buff);
                    return token;
                }
                else
                {
                    ungetc(c, stdin);
                    token_double_ready(&token, buff);
                    return token;
                }

                break;

            case ID:
                do
                {
                    buffer_add_char(buff, c);
                    curr_col++;
                }while((isalnum(c = getchar()) || c == '_') && (!isspace(c)) && c != EOF);
                ungetc(c, stdin);

                if(strcmp(buff->data, "_") == 0) exit(1);   //TODO: error (samotne '_' neni platny identifikator)
                
                keyword_lookup(buff, &token);
                buffer_reset(buff);
                token_coordinates(&token);
                return token;
                break;

            default:
                exit(1);        //TODO: chyba
                break;
        }
    }
}
