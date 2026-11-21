/*
 * Projekt IFJ26 - black-box testy lexeru podle specifikace
 *
 * AI: tento soubor vygeneroval Claude (Anthropic).
 * Prompt: "Vytvor black-box testy lexeru, ktere pokryji celou
 *          specifikaci IFJ26. Pracuj jenom s rozhranim v hlavickovych
 *          souborech, ne s implementaci."
 *
 * Test pouziva jen verejne rozhrani ze scanner.h a buffer.h
 * (get_next_token, Token, TokenType, buffer_*). Ocekavane vysledky vychazi
 * pouze ze specifikace IFJ26 (sekce 1.1 Lexikalni jednotky, 1.2 Odsazeni,
 * 2 Struktura programu, 3 Vyrazy, 6 Chybove kody), ne z implementace.
 *
 * Skupiny:
 *   tokeny        lexikalni jednotky (sekce 1.1)
 *   odsazeni      EOL, INDENT, DEDENT, zavorky (sekce 1.2)
 *   programy      cele programy ze zadani
 *   lex_chyby     vstupy, ktere musi skoncit lexikalni chybou 1
 *   odsaz_chyby   chybne odsazeni: zadani pripousti kod 1 nebo 2
 *   buffer        rozhrani buffer.h
 *   doporucene    "vhodne" chovani, nebude testovano (nepocita se do vysledku)
 *
 * Spusteni:  ./test_lexer_spec              vsechny skupiny
 *            ./test_lexer_spec odsazeni     jen jedna skupina
 *            ./test_lexer_spec -v           vypise i uspesne testy
 *
 * Kazdy test bezi v samostatnem procesu (fork) s timeoutem.
 */
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include "../include/scanner.h"
#include "../include/buffer.h"

#define TMP_FILE "test_lexer_spec_input.tmp"
#define TEST_TIMEOUT_SEC 2
#define MAX_TOKENS 200

#define CHILD_PASS 0
#define CHILD_FAIL 3
#define CHILD_NO_ERROR 4

/* ---------------- popis ocekavanych tokenu ---------------- */

typedef struct {
    TokenType type;
    int ival;
    double dval;
    const char *sval;
} Expected;

typedef struct {
    const char *name;
    const char *input;
    Expected exp[MAX_TOKENS]; /* vzdy konci TOK_EOF */
} TestCase;

/* povolene navratove kody pro chybove testy (bitova maska) */
#define CODE1 (1 << 1)
#define CODE2 (1 << 2)

typedef struct {
    const char *name;
    const char *input;
    int allowed; /* CODE1, nebo CODE1 | CODE2 */
} ErrorCase;

#define T(t)   {t, 0, 0.0, NULL}
#define I(v)   {TOK_INT, v, 0.0, NULL}
#define D(v)   {TOK_DOUBLE, 0, v, NULL}
#define S(s)   {TOK_STRING, 0, 0.0, s}
#define ID(s)  {TOK_ID, 0, 0.0, s}
#define EOL    T(TOK_EOL)
#define IND    T(TOK_INDENT)
#define DED    T(TOK_DEDENT)
#define END    T(TOK_EOF)

#define NAME(x) case x: return #x
static const char *token_name(TokenType t)
{
    switch (t) {
        NAME(TOK_EOF);       NAME(TOK_EOL);       NAME(TOK_INDENT);
        NAME(TOK_DEDENT);    NAME(TOK_INT);       NAME(TOK_DOUBLE);
        NAME(TOK_STRING);    NAME(TOK_ID);        NAME(TOK_MAIN);
        NAME(TOK_KW_DEF);    NAME(TOK_KW_DO);     NAME(TOK_KW_DOUBLE);
        NAME(TOK_KW_ELSE);   NAME(TOK_KW_IF);     NAME(TOK_KW_IMPORT);
        NAME(TOK_KW_INT);    NAME(TOK_KW_RETURN); NAME(TOK_KW_STRING);
        NAME(TOK_KW_THEN);   NAME(TOK_KW_UNIT);   NAME(TOK_KW_VAL);
        NAME(TOK_KW_VAR);    NAME(TOK_KW_WHILE);
        NAME(TOK_PLUS);      NAME(TOK_MINUS);     NAME(TOK_MUL);
        NAME(TOK_DIV);       NAME(TOK_LT);        NAME(TOK_LE);
        NAME(TOK_GT);        NAME(TOK_GE);        NAME(TOK_EQ);
        NAME(TOK_NEQ);       NAME(TOK_ASSIGN);    NAME(TOK_LPAREN);
        NAME(TOK_RPAREN);    NAME(TOK_COMMA);     NAME(TOK_COLON);
        NAME(TOK_SEMICOLON); NAME(TOK_DOT);
        default: return "TOK_JINY";
    }
}

static int has_string(TokenType t)
{
    return t == TOK_STRING || t == TOK_ID;
}

static int near(double a, double b)
{
    double d = a - b;
    if (d < 0)
        d = -d;
    double scale = (b < 0 ? -b : b) + 1.0;
    return d <= 1e-9 * scale;
}

/* vypis retezce s viditelnymi ridicimi znaky */
static void print_escaped(const char *s)
{
    putchar('"');
    for (; *s; s++) {
        if (*s == '\n') fputs("\\n", stdout);
        else if (*s == '\t') fputs("\\t", stdout);
        else if (*s == '\r') fputs("\\r", stdout);
        else if (*s == '"') fputs("\\\"", stdout);
        else if (*s == '\\') fputs("\\\\", stdout);
        else putchar(*s);
    }
    putchar('"');
}

/* =================================================================
 *  Skupina: tokeny (sekce 1.1)
 * ================================================================= */
static const TestCase tokeny[] = {
    /* --- identifikatory --- */
    {"id_zakladni", "a Z x1 _a a_1 abc_DEF_123 __ _9\n",
     {ID("a"), ID("Z"), ID("x1"), ID("_a"), ID("a_1"), ID("abc_DEF_123"),
      ID("__"), ID("_9"), EOL, END}},

    {"id_dlouhy",
     "identifikator_ktery_je_opravdu_hodne_dlouhy_aby_se_buffer_zvetsil_1234567890\n",
     {ID("identifikator_ktery_je_opravdu_hodne_dlouhy_aby_se_buffer_zvetsil_1234567890"),
      EOL, END}},

    {"id_case_sensitive", "If iF IF if While DEF Val\n",
     {ID("If"), ID("iF"), ID("IF"), T(TOK_KW_IF), ID("While"), ID("DEF"),
      ID("Val"), EOL, END}},

    {"id_typy_malym_pismenem", "int double string unit\n",
     {ID("int"), ID("double"), ID("string"), ID("unit"), EOL, END}},

    {"id_neni_klicove_slovo", /* main a vestavene funkce jsou identifikatory */
     "main print readLine readInt readDouble toStr toInt strLength subStr ord chr\n",
     {ID("main"), ID("print"), ID("readLine"), ID("readInt"),
      ID("readDouble"), ID("toStr"), ID("toInt"), ID("strLength"),
      ID("subStr"), ID("ord"), ID("chr"), EOL, END}},

    {"id_predpona_klic_slova", "iff dox thenx val_ var1 _while returns Units\n",
     {ID("iff"), ID("dox"), ID("thenx"), ID("val_"), ID("var1"),
      ID("_while"), ID("returns"), ID("Units"), EOL, END}},

    /* --- klicova slova --- */
    {"klicova_slova",
     "def do Double else if import Int return String then Unit val var while\n",
     {T(TOK_KW_DEF), T(TOK_KW_DO), T(TOK_KW_DOUBLE), T(TOK_KW_ELSE),
      T(TOK_KW_IF), T(TOK_KW_IMPORT), T(TOK_KW_INT), T(TOK_KW_RETURN),
      T(TOK_KW_STRING), T(TOK_KW_THEN), T(TOK_KW_UNIT), T(TOK_KW_VAL),
      T(TOK_KW_VAR), T(TOK_KW_WHILE), EOL, END}},

    {"klicova_slova_bez_mezer", "(if)(while):Int,Double;String\n",
     {T(TOK_LPAREN), T(TOK_KW_IF), T(TOK_RPAREN), T(TOK_LPAREN),
      T(TOK_KW_WHILE), T(TOK_RPAREN), T(TOK_COLON), T(TOK_KW_INT),
      T(TOK_COMMA), T(TOK_KW_DOUBLE), T(TOK_SEMICOLON), T(TOK_KW_STRING),
      EOL, END}},

    /* --- @main --- */
    {"main_anotace", "@main\n@main def\n",
     {T(TOK_MAIN), EOL, T(TOK_MAIN), T(TOK_KW_DEF), EOL, END}},

    /* --- operatory a oddelovace (sekce 3) --- */
    {"operatory", "+ - * / < <= > >= == != = ( ) , : ; .\n",
     {T(TOK_PLUS), T(TOK_MINUS), T(TOK_MUL), T(TOK_DIV), T(TOK_LT),
      T(TOK_LE), T(TOK_GT), T(TOK_GE), T(TOK_EQ), T(TOK_NEQ),
      T(TOK_ASSIGN), T(TOK_LPAREN), T(TOK_RPAREN), T(TOK_COMMA),
      T(TOK_COLON), T(TOK_SEMICOLON), T(TOK_DOT), EOL, END}},

    {"operatory_nejdelsi_lexem", "<=< >=> === !== ==== <==\n",
     {T(TOK_LE), T(TOK_LT), T(TOK_GE), T(TOK_GT), T(TOK_EQ), T(TOK_ASSIGN),
      T(TOK_NEQ), T(TOK_ASSIGN), T(TOK_EQ), T(TOK_EQ), T(TOK_LE),
      T(TOK_ASSIGN), EOL, END}},

    {"operatory_bez_mezer", "a+b-c*d/e<f<=g>h>=i==j!=k=l\n",
     {ID("a"), T(TOK_PLUS), ID("b"), T(TOK_MINUS), ID("c"), T(TOK_MUL),
      ID("d"), T(TOK_DIV), ID("e"), T(TOK_LT), ID("f"), T(TOK_LE), ID("g"),
      T(TOK_GT), ID("h"), T(TOK_GE), ID("i"), T(TOK_EQ), ID("j"),
      T(TOK_NEQ), ID("k"), T(TOK_ASSIGN), ID("l"), EOL, END}},

    {"unit_literal", "()\nx = ()\n",
     {T(TOK_LPAREN), T(TOK_RPAREN), EOL, ID("x"), T(TOK_ASSIGN),
      T(TOK_LPAREN), T(TOK_RPAREN), EOL, END}},

    {"prolog", "import ifj26.*\n",
     {T(TOK_KW_IMPORT), ID("ifj26"), T(TOK_DOT), T(TOK_MUL), EOL, END}},

    {"tecka_clen", "\"abc\".length x.toString\n",
     {S("abc"), T(TOK_DOT), ID("length"), ID("x"), T(TOK_DOT),
      ID("toString"), EOL, END}},

    /* --- Int --- */
    {"int_zakladni", "0 7 42 123456789\n",
     {I(0), I(7), I(42), I(123456789), EOL, END}},

    {"int_podtrzitka", "1_000_000 1_2_3 2_1\n",
     {I(1000000), I(123), I(21), EOL, END}},

    {"int_zaporny", "-5 - 7 x-1\n",
     {T(TOK_MINUS), I(5), T(TOK_MINUS), I(7), ID("x"), T(TOK_MINUS), I(1),
      EOL, END}},

    {"int_vedle_znaku", "(1)+2*3,4;5:6<7\n",
     {T(TOK_LPAREN), I(1), T(TOK_RPAREN), T(TOK_PLUS), I(2), T(TOK_MUL),
      I(3), T(TOK_COMMA), I(4), T(TOK_SEMICOLON), I(5), T(TOK_COLON), I(6),
      T(TOK_LT), I(7), EOL, END}},

    {"int_max", "2147483647\n",
     {I(2147483647), EOL, END}},

    /* --- Double: [cela] . {desetinna} [exponent] --- */
    {"double_s_teckou", "1.5 0.5 12.25 100.001 0.0\n",
     {D(1.5), D(0.5), D(12.25), D(100.001), D(0.0), EOL, END}},

    {"double_bez_cele_casti", ".5 .25 .125\n",
     {D(0.5), D(0.25), D(0.125), EOL, END}},

    {"double_s_teckou_exponent", "1.5e3 1.5E3 1.5e+3 1.5e-3 .5e1 2.0E10\n",
     {D(1500.0), D(1500.0), D(1500.0), D(0.0015), D(5.0), D(2e10), EOL,
      END}},

    /* --- Double: {cela} {exponent} --- */
    {"double_cele_exponent", "1e3 1E3 1e+3 1e-3 0e0 5E-1\n",
     {D(1000.0), D(1000.0), D(1000.0), D(0.001), D(0.0), D(0.5), EOL, END}},

    {"double_podtrzitka", "1_0.2_5 1_0e1_0 1.5e1_0 1_000.000_1\n",
     {D(10.25), D(1e11), D(1.5e10), D(1000.0001), EOL, END}},

    {"double_pripona", "1.5d 1.5D 1e3d 1E3D .5d 1.5e-1D\n",
     {D(1.5), D(1.5), D(1000.0), D(1000.0), D(0.5), D(0.15), EOL, END}},

    {"double_vedle_znaku", "1.5+2e1*.5-(3.0d)/1E0\n",
     {D(1.5), T(TOK_PLUS), D(20.0), T(TOK_MUL), D(0.5), T(TOK_MINUS),
      T(TOK_LPAREN), D(3.0), T(TOK_RPAREN), T(TOK_DIV), D(1.0), EOL, END}},

    {"double_na_konci_vstupu", "2.5e-1d",
     {D(0.25), EOL, END}},

    /* --- retezce --- */
    {"retezec_zakladni", "\"\" \"a\" \"ahoj svete\" \"123\"\n",
     {S(""), S("a"), S("ahoj svete"), S("123"), EOL, END}},

    {"retezec_escape", "\"\\\\\" \"\\\"\" \"\\n\" \"\\r\" \"\\t\"\n",
     {S("\\"), S("\""), S("\n"), S("\r"), S("\t"), EOL, END}},

    {"retezec_escape_kombinace", "\"a\\tb\\nc\\\\d\\\"e\" \"\\\\n\" \"\\\\\\\\\"\n",
     {S("a\tb\nc\\d\"e"), S("\\n"), S("\\\\"), EOL, END}},

    {"retezec_ascii_znaky",
     "\"!#$%&'()*+,-./:;<=>?@[]^_`{|}~\"\n",
     {S("!#$%&'()*+,-./:;<=>?@[]^_`{|}~"), EOL, END}},

    {"retezec_skutecny_tabulator", "\"a\tb\"\n",
     {S("a\tb"), EOL, END}},

    {"retezec_komentare_a_klic_slova",
     "\"// ne\" \"/* ne */\" \"if while @main\"\n",
     {S("// ne"), S("/* ne */"), S("if while @main"), EOL, END}},

    {"retezce_vedle_sebe", "\"a\"\"b\" \"x\"+\"y\"\n",
     {S("a"), S("b"), S("x"), T(TOK_PLUS), S("y"), EOL, END}},

    {"retezec_dlouhy",
     "\"tenhle retezec je urcite delsi nez sestnact znaku a buffer se musi "
     "nekolikrat zvetsit\"\n",
     {S("tenhle retezec je urcite delsi nez sestnact znaku a buffer se musi "
        "nekolikrat zvetsit"), EOL, END}},

    /* --- viceradkove retezce --- */
    {"viceradkovy_priklad_ze_zadani",
     "val x = \"\"\"A\n   hoj s\\nvete\n    \"\"\"\n",
     {T(TOK_KW_VAL), ID("x"), T(TOK_ASSIGN), S("A\n   hoj s\\nvete\n    "),
      EOL, END}},

    {"viceradkovy_prazdny", "\"\"\"\"\"\"\n",
     {S(""), EOL, END}},

    {"viceradkovy_jeden_radek", "\"\"\"jeden radek\"\"\"\n",
     {S("jeden radek"), EOL, END}},

    {"viceradkovy_uvozovky_uvnitr", "\"\"\"a\"b\"\"c\"\"\"\n",
     {S("a\"b\"\"c"), EOL, END}},

    {"viceradkovy_bez_escape", "\"\"\"\\t\\\\\\\"x\"\"\"\n",
     {S("\\t\\\\\\\"x"), EOL, END}},

    {"viceradkovy_komentare_uvnitr", "\"\"\"// x\n/* y\"\"\"\n",
     {S("// x\n/* y"), EOL, END}},

    /* --- komentare --- */
    {"komentar_radkovy", "a // komentar if while \"\nb\n",
     {ID("a"), EOL, ID("b"), EOL, END}},

    {"komentar_radkovy_na_konci", "a // bez noveho radku",
     {ID("a"), EOL, END}},

    {"komentar_blokovy_jako_mezera", "a/**/b 1/* x */+2\n",
     {ID("a"), ID("b"), I(1), T(TOK_PLUS), I(2), EOL, END}},

    {"komentar_blokovy_hvezdy", "a /* * / ** */ b /***/ c\n",
     {ID("a"), ID("b"), ID("c"), EOL, END}},

    {"komentar_vnoreny", "a /* 1 /* 2 */ 3 */ b\n",
     {ID("a"), ID("b"), EOL, END}},

    {"komentar_vnoreny_hluboko", "a /* /* /* x */ */ */ b\n",
     {ID("a"), ID("b"), EOL, END}},

    {"komentar_vnoreny_vedle_sebe", "a /* /* */ /* */ */ b\n",
     {ID("a"), ID("b"), EOL, END}},

    {"deleni_neni_komentar", "a / b a/b\n",
     {ID("a"), T(TOK_DIV), ID("b"), ID("a"), T(TOK_DIV), ID("b"), EOL, END}},

    /* --- bile znaky --- */
    {"bile_znaky_uvnitr_radku", "a\tb   c \t d\n",
     {ID("a"), ID("b"), ID("c"), ID("d"), EOL, END}},

    {"prazdny_vstup", "",
     {END}},
};

/* =================================================================
 *  Skupina: odsazeni (sekce 1.2)
 * ================================================================= */
static const TestCase odsazeni[] = {
    /* --- EOL --- */
    {"eol_zakladni", "val a = 1\nval b = 2\n",
     {T(TOK_KW_VAL), ID("a"), T(TOK_ASSIGN), I(1), EOL,
      T(TOK_KW_VAL), ID("b"), T(TOK_ASSIGN), I(2), EOL, END}},

    {"eol_bez_noveho_radku_na_konci", "a\nb",
     {ID("a"), EOL, ID("b"), EOL, END}},

    {"eol_strednik", "a = 1; b = 2\n",
     {ID("a"), T(TOK_ASSIGN), I(1), T(TOK_SEMICOLON), ID("b"),
      T(TOK_ASSIGN), I(2), EOL, END}},

    {"eol_prazdne_radky", "a\n\n\n\nb\n",
     {ID("a"), EOL, ID("b"), EOL, END}},

    {"eol_radky_jen_s_mezerami", "a\n   \n \t \nb\n",
     {ID("a"), EOL, ID("b"), EOL, END}},

    {"eol_radky_jen_s_komentarem", "a\n// x\n    // y\n/* z */\nb\n",
     {ID("a"), EOL, ID("b"), EOL, END}},

    {"eol_prazdne_radky_na_zacatku", "\n\n  \n// x\na\n",
     {ID("a"), EOL, END}},

    {"eol_jen_komentare", "// a\n/* b\nc */\n   // d\n",
     {END}},

    {"eol_blokovy_komentar_s_nl_za_tokenem", "a /* x\ny */\nb\n",
     {ID("a"), EOL, ID("b"), EOL, END}},

    {"eol_blokovy_komentar_s_nl_samostatne", "a\n/* x\ny */\nb\n",
     {ID("a"), EOL, ID("b"), EOL, END}},

    {"eol_viceradkovy_retezec", "a = \"\"\"x\ny\nz\"\"\"\nb\n",
     {ID("a"), T(TOK_ASSIGN), S("x\ny\nz"), EOL, ID("b"), EOL, END}},

    /* --- INDENT / DEDENT --- */
    {"blok_jeden",
     "while a do\n  b\nc\n",
     {T(TOK_KW_WHILE), ID("a"), T(TOK_KW_DO), EOL,
      IND, ID("b"), EOL,
      DED, ID("c"), EOL, END}},

    {"blok_vice_prikazu",
     "def f(): Unit =\n  a\n  b\n  c\n",
     {T(TOK_KW_DEF), ID("f"), T(TOK_LPAREN), T(TOK_RPAREN), T(TOK_COLON),
      T(TOK_KW_UNIT), T(TOK_ASSIGN), EOL,
      IND, ID("a"), EOL, ID("b"), EOL, ID("c"), EOL,
      DED, END}},

    {"blok_vnoreny_navrat_o_jednu",
     "a\n  b\n    c\n  d\ne\n",
     {ID("a"), EOL, IND, ID("b"), EOL, IND, ID("c"), EOL,
      DED, ID("d"), EOL, DED, ID("e"), EOL, END}},

    {"blok_navrat_o_vic_urovni",
     "a\n  b\n    c\n      d\ne\n",
     {ID("a"), EOL, IND, ID("b"), EOL, IND, ID("c"), EOL, IND, ID("d"), EOL,
      DED, DED, DED, ID("e"), EOL, END}},

    {"blok_navrat_na_stredni_uroven",
     "a\n  b\n    c\n      d\n  e\n",
     {ID("a"), EOL, IND, ID("b"), EOL, IND, ID("c"), EOL, IND, ID("d"), EOL,
      DED, DED, ID("e"), EOL, DED, END}},

    {"blok_ruzne_sirky",
     "a\n b\n     c\n b2\na2\n",
     {ID("a"), EOL, IND, ID("b"), EOL, IND, ID("c"), EOL,
      DED, ID("b2"), EOL, DED, ID("a2"), EOL, END}},

    {"blok_eof_uvnitr",
     "a\n  b\n    c\n",
     {ID("a"), EOL, IND, ID("b"), EOL, IND, ID("c"), EOL, DED, DED, END}},

    {"blok_eof_bez_noveho_radku",
     "a\n  b\n    c",
     {ID("a"), EOL, IND, ID("b"), EOL, IND, ID("c"), EOL, DED, DED, END}},

    {"blok_dva_bloky_za_sebou",
     "a\n  b\nc\n  d\n",
     {ID("a"), EOL, IND, ID("b"), EOL, DED, ID("c"), EOL, IND, ID("d"),
      EOL, DED, END}},

    {"blok_prazdne_radky_uvnitr",
     "a\n  b\n\n  c\n\n\n  d\ne\n",
     {ID("a"), EOL, IND, ID("b"), EOL, ID("c"), EOL, ID("d"), EOL,
      DED, ID("e"), EOL, END}},

    {"blok_radky_s_mezerami_uvnitr", /* ruzne dlouhe "prazdne" radky */
     "a\n  b\n        \n \n  c\nd\n",
     {ID("a"), EOL, IND, ID("b"), EOL, ID("c"), EOL, DED, ID("d"), EOL,
      END}},

    {"blok_komentare_jinak_odsazene",
     "a\n  b\n// x\n        // y\n      /* z */\n  c\ne\n",
     {ID("a"), EOL, IND, ID("b"), EOL, ID("c"), EOL, DED, ID("e"), EOL, END}},

    {"blok_tabulator_na_prazdnem_radku",
     "a\n  b\n\t\n  \t  \n  c\n",
     {ID("a"), EOL, IND, ID("b"), EOL, ID("c"), EOL, DED, END}},

    {"blok_viceradkovy_retezec_neovlivni_odsazeni",
     "a\n  s = \"\"\"x\ny\n        z\"\"\"\n  b\nc\n",
     {ID("a"), EOL, IND, ID("s"), T(TOK_ASSIGN), S("x\ny\n        z"), EOL,
      ID("b"), EOL, DED, ID("c"), EOL, END}},

    {"blok_blokovy_komentar_neovlivni_odsazeni",
     "a\n  b\n/* x\n        y */\n  c\n",
     {ID("a"), EOL, IND, ID("b"), EOL, ID("c"), EOL, DED, END}},

    /* --- zavorky --- */
    {"zavorky_nl_je_bily_znak",
     "f(a,\n  b)\nc\n",
     {ID("f"), T(TOK_LPAREN), ID("a"), T(TOK_COMMA), ID("b"),
      T(TOK_RPAREN), EOL, ID("c"), EOL, END}},

    {"zavorky_vice_radku",
     "x = (1 +\n     2 +\n         3)\n",
     {ID("x"), T(TOK_ASSIGN), T(TOK_LPAREN), I(1), T(TOK_PLUS), I(2),
      T(TOK_PLUS), I(3), T(TOK_RPAREN), EOL, END}},

    {"zavorky_vnorene_vice_radku",
     "f(g(1,\n  2),\n    3)\nb\n",
     {ID("f"), T(TOK_LPAREN), ID("g"), T(TOK_LPAREN), I(1), T(TOK_COMMA),
      I(2), T(TOK_RPAREN), T(TOK_COMMA), I(3), T(TOK_RPAREN), EOL,
      ID("b"), EOL, END}},

    {"zavorky_prazdne_radky_a_komentare",
     "f(a, // x\n\n   /* y */\n  b)\n",
     {ID("f"), T(TOK_LPAREN), ID("a"), T(TOK_COMMA), ID("b"),
      T(TOK_RPAREN), EOL, END}},

    {"zavorky_blokovy_komentar_s_nl",
     "f(a /* x\n y */, b)\n",
     {ID("f"), T(TOK_LPAREN), ID("a"), T(TOK_COMMA), ID("b"),
      T(TOK_RPAREN), EOL, END}},

    {"zavorky_koncova_carka",
     "f(\n  a,\n  b,\n  )\n",
     {ID("f"), T(TOK_LPAREN), ID("a"), T(TOK_COMMA), ID("b"), T(TOK_COMMA),
      T(TOK_RPAREN), EOL, END}},

    {"zavorky_v_bloku",
     "a\n  f(x,\n     y)\n  g\n",
     {ID("a"), EOL, IND, ID("f"), T(TOK_LPAREN), ID("x"), T(TOK_COMMA),
      ID("y"), T(TOK_RPAREN), EOL, ID("g"), EOL, DED, END}},

    {"zavorky_definice_funkce",
     "def f(\n    a: Int,\n    b: Int,\n  ): Int = a\n",
     {T(TOK_KW_DEF), ID("f"), T(TOK_LPAREN), ID("a"), T(TOK_COLON),
      T(TOK_KW_INT), T(TOK_COMMA), ID("b"), T(TOK_COLON), T(TOK_KW_INT),
      T(TOK_COMMA), T(TOK_RPAREN), T(TOK_COLON), T(TOK_KW_INT),
      T(TOK_ASSIGN), ID("a"), EOL, END}},
};

/* =================================================================
 *  Skupina: programy ze zadani
 * ================================================================= */
static const TestCase programy[] = {
    {"program_factorial",
     "import ifj26.*\n"
     "\n"
     "def factorial(n: Int): Int =\n"
     "  var result = 1\n"
     "  var i: Int = n // uvedeni typu je nepovinne\n"
     "  while i > 1 do\n"
     "    result = result * i\n"
     "    i = i - 1\n"
     "  result // posledni vyraz v tele funkce\n"
     "\n"
     "@main def runFoo(): Unit =\n"
     "  val n = readInt()\n"
     "  val result = factorial(n)\n"
     "  print(result)\n"
     "  print(\"\\n\")\n",
     {T(TOK_KW_IMPORT), ID("ifj26"), T(TOK_DOT), T(TOK_MUL), EOL,
      T(TOK_KW_DEF), ID("factorial"), T(TOK_LPAREN), ID("n"), T(TOK_COLON),
      T(TOK_KW_INT), T(TOK_RPAREN), T(TOK_COLON), T(TOK_KW_INT),
      T(TOK_ASSIGN), EOL,
      IND, T(TOK_KW_VAR), ID("result"), T(TOK_ASSIGN), I(1), EOL,
      T(TOK_KW_VAR), ID("i"), T(TOK_COLON), T(TOK_KW_INT), T(TOK_ASSIGN),
      ID("n"), EOL,
      T(TOK_KW_WHILE), ID("i"), T(TOK_GT), I(1), T(TOK_KW_DO), EOL,
      IND, ID("result"), T(TOK_ASSIGN), ID("result"), T(TOK_MUL), ID("i"),
      EOL,
      ID("i"), T(TOK_ASSIGN), ID("i"), T(TOK_MINUS), I(1), EOL,
      DED, ID("result"), EOL,
      DED, T(TOK_MAIN), T(TOK_KW_DEF), ID("runFoo"), T(TOK_LPAREN),
      T(TOK_RPAREN), T(TOK_COLON), T(TOK_KW_UNIT), T(TOK_ASSIGN), EOL,
      IND, T(TOK_KW_VAL), ID("n"), T(TOK_ASSIGN), ID("readInt"),
      T(TOK_LPAREN), T(TOK_RPAREN), EOL,
      T(TOK_KW_VAL), ID("result"), T(TOK_ASSIGN), ID("factorial"),
      T(TOK_LPAREN), ID("n"), T(TOK_RPAREN), EOL,
      ID("print"), T(TOK_LPAREN), ID("result"), T(TOK_RPAREN), EOL,
      ID("print"), T(TOK_LPAREN), S("\n"), T(TOK_RPAREN), EOL,
      DED, END}},

    {"program_if_else",
     "import ifj26.*\n"
     "@main\n"
     "def main(): Unit =\n"
     "  val x = 3\n"
     "  if x < 5 then\n"
     "    print(\"prilis malo\")\n"
     "  else\n"
     "    ()\n",
     {T(TOK_KW_IMPORT), ID("ifj26"), T(TOK_DOT), T(TOK_MUL), EOL,
      T(TOK_MAIN), EOL,
      T(TOK_KW_DEF), ID("main"), T(TOK_LPAREN), T(TOK_RPAREN), T(TOK_COLON),
      T(TOK_KW_UNIT), T(TOK_ASSIGN), EOL,
      IND, T(TOK_KW_VAL), ID("x"), T(TOK_ASSIGN), I(3), EOL,
      T(TOK_KW_IF), ID("x"), T(TOK_LT), I(5), T(TOK_KW_THEN), EOL,
      IND, ID("print"), T(TOK_LPAREN), S("prilis malo"), T(TOK_RPAREN), EOL,
      DED, T(TOK_KW_ELSE), EOL,
      IND, T(TOK_LPAREN), T(TOK_RPAREN), EOL,
      DED, DED, END}},

    {"program_jednoradkova_funkce_a_return",
     "def inc(a: Int): Int = a + 1\n"
     "def g(x: Double): Double =\n"
     "  return x * 2.5e0 / -1\n",
     {T(TOK_KW_DEF), ID("inc"), T(TOK_LPAREN), ID("a"), T(TOK_COLON),
      T(TOK_KW_INT), T(TOK_RPAREN), T(TOK_COLON), T(TOK_KW_INT),
      T(TOK_ASSIGN), ID("a"), T(TOK_PLUS), I(1), EOL,
      T(TOK_KW_DEF), ID("g"), T(TOK_LPAREN), ID("x"), T(TOK_COLON),
      T(TOK_KW_DOUBLE), T(TOK_RPAREN), T(TOK_COLON), T(TOK_KW_DOUBLE),
      T(TOK_ASSIGN), EOL,
      IND, T(TOK_KW_RETURN), ID("x"), T(TOK_MUL), D(2.5), T(TOK_DIV),
      T(TOK_MINUS), I(1), EOL,
      DED, END}},

    {"program_vse_dohromady",
     "/* hlavicka /* vnorena */\n   konec */\n"
     "import ifj26.*\n"
     "\n"
     "@main def main(): Unit =\n"
     "  var s: String = \"a\\tb\"\n"
     "  var t = \"\"\"radek 1\nradek 2\"\"\" // viceradkovy\n"
     "  var d: Double = 1_0.5e-1d; var n = 1_000\n"
     "  while n != 0 do\n"
     "    if (n + 1) * 2 >= .5 then\n"
     "      n = n - 1\n"
     "    else\n"
     "      print(s,\n"
     "        t)\n"
     "  print(toStr(d))\n",
     {T(TOK_KW_IMPORT), ID("ifj26"), T(TOK_DOT), T(TOK_MUL), EOL,
      T(TOK_MAIN), T(TOK_KW_DEF), ID("main"), T(TOK_LPAREN), T(TOK_RPAREN),
      T(TOK_COLON), T(TOK_KW_UNIT), T(TOK_ASSIGN), EOL,
      IND, T(TOK_KW_VAR), ID("s"), T(TOK_COLON), T(TOK_KW_STRING),
      T(TOK_ASSIGN), S("a\tb"), EOL,
      T(TOK_KW_VAR), ID("t"), T(TOK_ASSIGN), S("radek 1\nradek 2"), EOL,
      T(TOK_KW_VAR), ID("d"), T(TOK_COLON), T(TOK_KW_DOUBLE), T(TOK_ASSIGN),
      D(1.05), T(TOK_SEMICOLON), T(TOK_KW_VAR), ID("n"), T(TOK_ASSIGN),
      I(1000), EOL,
      T(TOK_KW_WHILE), ID("n"), T(TOK_NEQ), I(0), T(TOK_KW_DO), EOL,
      IND, T(TOK_KW_IF), T(TOK_LPAREN), ID("n"), T(TOK_PLUS), I(1),
      T(TOK_RPAREN), T(TOK_MUL), I(2), T(TOK_GE), D(0.5), T(TOK_KW_THEN),
      EOL,
      IND, ID("n"), T(TOK_ASSIGN), ID("n"), T(TOK_MINUS), I(1), EOL,
      DED, T(TOK_KW_ELSE), EOL,
      IND, ID("print"), T(TOK_LPAREN), ID("s"), T(TOK_COMMA), ID("t"),
      T(TOK_RPAREN), EOL,
      DED, DED, ID("print"), T(TOK_LPAREN), ID("toStr"), T(TOK_LPAREN),
      ID("d"), T(TOK_RPAREN), T(TOK_RPAREN), EOL,
      DED, END}},
};

/* =================================================================
 *  Skupina: lexikalni chyby - musi skoncit kodem 1
 * ================================================================= */
static const ErrorCase lex_chyby[] = {
    /* neznamy znak */
    {"znak_hash", "a # b\n", CODE1},
    {"znak_dolar", "$\n", CODE1},
    {"znak_procento", "a % b\n", CODE1},
    {"znak_ampersand", "a & b\n", CODE1},
    {"znak_svislitko", "a | b\n", CODE1},
    {"znak_otaznik", "a ? b\n", CODE1},
    {"znak_apostrof", "'a'\n", CODE1},
    {"znak_backtick", "`a`\n", CODE1},
    {"znak_vlnovka", "~a\n", CODE1},
    {"znak_strizka", "a ^ b\n", CODE1},
    {"znak_hranate_zavorky", "a[1]\n", CODE1},
    {"znak_slozene_zavorky", "{ a }\n", CODE1},
    {"znak_zpetne_lomitko", "a \\ b\n", CODE1},
    {"znak_vykricnik_samotny", "a ! b\n", CODE1},       /* bez BOOLTHEN */
    {"znak_vykricnik_na_konci", "!", CODE1},
    {"chyba_po_validnich_tokenech", "val x = 1\nval y = x + 2 # z\n", CODE1},
    {"chyba_v_bloku", "def f(): Unit =\n  a\n  b $\n", CODE1},

    /* identifikator */
    {"samotne_podtrzitko", "_\n", CODE1},
    {"samotne_podtrzitko_ve_vyrazu", "a = _ + 1\n", CODE1},

    /* @main */
    {"zavinac_samotny", "@\n", CODE1},
    {"zavinac_mezera", "@ main\n", CODE1},
    {"zavinac_kratky", "@mai\n", CODE1},
    {"zavinac_dlouhy", "@mainx\n", CODE1},
    {"zavinac_s_cislem", "@main1\n", CODE1},
    {"zavinac_jine_slovo", "@foo\n", CODE1},
    {"zavinac_velka_pismena", "@Main\n", CODE1},

    /* Int */
    {"int_vedouci_nula", "01\n", CODE1},
    {"int_vedouci_nuly", "007\n", CODE1},
    {"int_nula_podtrzitko", "0_1\n", CODE1},
    {"int_podtrzitko_na_konci", "1_\n", CODE1},
    {"int_podtrzitko_pred_mezerou", "10_ + 1\n", CODE1},
    {"int_podtrzitko_na_konci_vstupu", "10_", CODE1},

    /* Double */
    {"double_exponent_bez_cislic", "1.5e\n", CODE1},
    {"double_exponent_jen_plus", "1.5e+\n", CODE1},
    {"double_exponent_jen_minus", "1.5e- 2\n", CODE1},
    {"double_int_exponent_bez_cislic", "1e\n", CODE1},
    {"double_int_exponent_jen_znamenko", "1E-\n", CODE1},
    {"double_exponent_podtrzitko_hned", "1e_5\n", CODE1},
    {"double_podtrzitko_na_konci", "1.5_\n", CODE1},
    {"double_exponent_podtrzitko_na_konci", "1.5e1_\n", CODE1},
    {"double_exponent_na_konci_vstupu", "2.0e", CODE1},

    /* retezce */
    {"retezec_neukonceny_radkem", "\"abc\nx\"\n", CODE1},
    {"retezec_neukonceny_eof", "\"abc", CODE1},
    {"retezec_jen_uvozovka", "\"", CODE1},
    {"retezec_escape_q", "\"a\\qb\"\n", CODE1},
    {"retezec_escape_x", "\"\\x41\"\n", CODE1},
    {"retezec_escape_u", "\"\\u0041\"\n", CODE1},
    {"retezec_escape_nula", "\"\\0\"\n", CODE1},
    {"retezec_escape_apostrof", "\"\\'\"\n", CODE1},
    {"retezec_lomitko_pred_koncem_radku", "\"abc\\\n\"\n", CODE1},
    {"retezec_lomitko_pred_eof", "\"abc\\", CODE1},
    {"viceradkovy_neukonceny", "\"\"\"abc\ndef\n", CODE1},
    {"viceradkovy_neukonceny_jedna_uvoz", "\"\"\"abc\"", CODE1},
    {"viceradkovy_neukonceny_dve_uvoz", "\"\"\"abc\"\"", CODE1},
    {"viceradkovy_jen_otevreni", "\"\"\"", CODE1},

    /* komentare */
    {"komentar_neukonceny", "a /* abc\n", CODE1},
    {"komentar_neukonceny_hvezda", "a /* abc *", CODE1},
    {"komentar_neukonceny_jen_otevreni", "/*", CODE1},
    {"komentar_vnoreny_neukonceny", "a /* x /* y */ z\n", CODE1},
    {"komentar_vnoreny_neukonceny_2", "/* /* /* */ */\n", CODE1},

    /* tabulator na zacatku neprazdneho radku (sekce 1.2: chyba 1) */
    {"tab_na_zacatku", "a\n\tb\n", CODE1},
    {"tab_po_mezerach", "a\n  \tb\n", CODE1},
    {"tab_pred_mezerami", "a\n\t  b\n", CODE1},
    {"tab_prvni_radek", "\ta\n", CODE1},
    {"tab_v_bloku", "def f(): Unit =\n  a\n\tb\n", CODE1},
    {"tab_pokracovaci_radek_v_zavorce", "f(a,\n\tb)\n", CODE1},
};

/* =================================================================
 *  Skupina: chyby odsazeni - zadani pripousti kod 1 (struktura
 *  odsazeni) i 2 (porušeni struktury odsazenych bloku), viz sekce 6
 * ================================================================= */
static const ErrorCase odsaz_chyby[] = {
    {"dedent_na_neexistujici_uroven", "a\n    b\n  c\n", CODE1 | CODE2},
    {"dedent_mezi_urovne", "a\n  b\n      c\n    d\n", CODE1 | CODE2},
    {"zavorka_pokracovani_stejne_odsazene", "  f(a,\n  b)\n", CODE1 | CODE2},
    {"zavorka_pokracovani_mene_odsazene", "  f(a,\n b)\n", CODE1 | CODE2},
    {"zavorka_pokracovani_bez_odsazeni", "f(a,\nb)\n", CODE1 | CODE2},
    {"zavorka_v_bloku_stejne_jako_blok",
     "def f(): Unit =\n  g(a,\n  b)\n", CODE1 | CODE2},
    {"zavorka_koncova_bez_odsazeni", "f(\n  a,\n)\n", CODE1 | CODE2},
};

/* =================================================================
 *  Spousteni testu
 * ================================================================= */

static int verbose = 0;

static void feed_input(const char *input)
{
    FILE *f = fopen(TMP_FILE, "w");
    if (f == NULL) {
        perror("fopen");
        _exit(2);
    }
    fputs(input, f);
    fclose(f);
    if (freopen(TMP_FILE, "r", stdin) == NULL) {
        perror("freopen");
        _exit(2);
    }
}

static void print_token(const Token *t)
{
    printf("%s", token_name(t->type));
    if (t->type == TOK_INT)
        printf("(%d)", t->value.int_value);
    else if (t->type == TOK_DOUBLE)
        printf("(%g)", t->value.double_value);
    else if (has_string(t->type) && t->value.string_value != NULL) {
        putchar('(');
        print_escaped(t->value.string_value);
        putchar(')');
    }
}

static void print_expected(const Expected *e)
{
    printf("%s", token_name(e->type));
    if (e->type == TOK_INT)
        printf("(%d)", e->ival);
    else if (e->type == TOK_DOUBLE)
        printf("(%g)", e->dval);
    else if (has_string(e->type)) {
        putchar('(');
        print_escaped(e->sval);
        putchar(')');
    }
}

/* potomek: porovna vystup lexeru s ocekavanymi tokeny */
static int run_tokens(const TestCase *tc)
{
    buffer b;
    buffer_init(&b);
    feed_input(tc->input);

    for (int i = 0; i < MAX_TOKENS; i++) {
        Token t = get_next_token(&b);
        const Expected *e = &tc->exp[i];

        int ok = (t.type == e->type);
        if (ok && t.type == TOK_INT)
            ok = (t.value.int_value == e->ival);
        if (ok && t.type == TOK_DOUBLE)
            ok = near(t.value.double_value, e->dval);
        if (ok && has_string(t.type))
            ok = (t.value.string_value != NULL &&
                  strcmp(t.value.string_value, e->sval) == 0);

        if (!ok) {
            printf("FAIL  %s: token #%d: dostal ", tc->name, i);
            print_token(&t);
            printf(", cekal ");
            print_expected(e);
            printf("\n      ocekavane tokeny od #%d:", i > 2 ? i - 2 : 0);
            for (int j = (i > 2 ? i - 2 : 0); j < i + 4; j++) {
                putchar(' ');
                print_expected(&tc->exp[j]);
                if (tc->exp[j].type == TOK_EOF)
                    break;
            }
            printf("\n");
            return 0;
        }
        if (has_string(t.type))
            free(t.value.string_value);
        if (t.type == TOK_EOF)
            return 1;
    }
    printf("FAIL  %s: prilis mnoho tokenu\n", tc->name);
    return 0;
}

/* potomek: cte tokeny do EOF, lexer mel skoncit chybou drive */
static void run_until_eof(const char *input)
{
    buffer b;
    buffer_init(&b);
    feed_input(input);
    for (int i = 0; i < MAX_TOKENS * 4; i++) {
        Token t = get_next_token(&b);
        if (has_string(t.type))
            free(t.value.string_value);
        if (t.type == TOK_EOF)
            break;
    }
    _exit(CHILD_NO_ERROR);
}

static pid_t start_child(void)
{
    fflush(stdout);
    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        exit(2);
    }
    if (pid == 0) {
        setvbuf(stdout, NULL, _IONBF, 0);
        alarm(TEST_TIMEOUT_SEC);
    }
    return pid;
}

/* vraci kod potomka, nebo -signal */
static int wait_child(pid_t pid)
{
    int status;
    waitpid(pid, &status, 0);
    if (WIFEXITED(status))
        return WEXITSTATUS(status);
    if (WIFSIGNALED(status))
        return -WTERMSIG(status);
    return -1000;
}

static void report_signal(const char *name, int code)
{
    if (-code == SIGALRM)
        printf("FAIL  %s: zasekl se (timeout %d s)\n", name, TEST_TIMEOUT_SEC);
    else
        printf("FAIL  %s: spadl, signal %d\n", name, -code);
}

static void pass(const char *name)
{
    if (verbose)
        printf("PASS  %s\n", name);
}

static int run_token_group(const TestCase *g, int n)
{
    int failed = 0;
    for (int i = 0; i < n; i++) {
        pid_t pid = start_child();
        if (pid == 0)
            _exit(run_tokens(&g[i]) ? CHILD_PASS : CHILD_FAIL);
        int code = wait_child(pid);
        if (code == CHILD_PASS) {
            pass(g[i].name);
            continue;
        }
        failed++;
        if (code < 0)
            report_signal(g[i].name, code);
        else if (code != CHILD_FAIL)
            printf("FAIL  %s: lexer ukoncil program s kodem %d\n", g[i].name,
                   code);
    }
    return failed;
}

static int run_error_group(const ErrorCase *g, int n)
{
    int failed = 0;
    for (int i = 0; i < n; i++) {
        pid_t pid = start_child();
        if (pid == 0) {
            if (freopen("/dev/null", "w", stderr) == NULL)
                _exit(2);
            run_until_eof(g[i].input);
        }
        int code = wait_child(pid);
        if (code > 0 && code < 31 && (g[i].allowed & (1 << code))) {
            pass(g[i].name);
            continue;
        }
        failed++;
        if (code < 0)
            report_signal(g[i].name, code);
        else if (code == CHILD_NO_ERROR)
            printf("FAIL  %s: lexer chybu nenahlasil\n", g[i].name);
        else
            printf("FAIL  %s: skoncil s kodem %d, cekal %s\n", g[i].name, code,
                   g[i].allowed == CODE1 ? "1" : "1 nebo 2");
    }
    return failed;
}

/* =================================================================
 *  Skupina: buffer (buffer.h)
 * ================================================================= */
static int buffer_tests(void)
{
    int failed = 0;
    buffer b;

    buffer_init(&b);
    if (b.data == NULL || b.len != 0 || strcmp(b.data, "") != 0) {
        printf("FAIL  buffer_init: buffer neni prazdny retezec\n");
        failed++;
    } else
        pass("buffer_init");

    for (int i = 0; i < 1000; i++)
        buffer_add_char(&b, (char)('a' + i % 26));
    int ok = (b.len == 1000 && (int)strlen(b.data) == 1000);
    for (int i = 0; ok && i < 1000; i++)
        ok = (b.data[i] == (char)('a' + i % 26));
    if (!ok) {
        printf("FAIL  buffer_add_char_1000: spatna delka nebo obsah\n");
        failed++;
    } else
        pass("buffer_add_char_1000");

    char *copy = buffer_copy(&b);
    buffer_reset(&b);
    buffer_add_char(&b, 'X');
    if (copy == NULL || strlen(copy) != 1000 || copy[0] != 'a' ||
        copy[999] != (char)('a' + 999 % 26)) {
        printf("FAIL  buffer_copy: kopie neni nezavisla na bufferu\n");
        failed++;
    } else
        pass("buffer_copy");
    free(copy);

    if (b.len != 1 || strcmp(b.data, "X") != 0) {
        printf("FAIL  buffer_reset: po resetu a pridani 'X' je obsah \"%s\"\n",
               b.data ? b.data : "(null)");
        failed++;
    } else
        pass("buffer_reset");

    buffer_reset(&b);
    char *empty = buffer_copy(&b);
    if (empty == NULL || strcmp(empty, "") != 0) {
        printf("FAIL  buffer_copy_prazdny: kopie prazdneho bufferu neni \"\"\n");
        failed++;
    } else
        pass("buffer_copy_prazdny");
    free(empty);

    buffer_free(&b);
    if (b.data != NULL || b.len != 0) {
        printf("FAIL  buffer_free: data nejsou NULL nebo len neni 0\n");
        failed++;
    } else
        pass("buffer_free");

    return failed;
}

/* =================================================================
 *  Skupina: doporucene (zadani: "vhodne", ale nebude testovano)
 * ================================================================= */

/* klicova slova z rozsireni nemaji byt prijata jako identifikator */
static const char *ext_keywords[] = {
    "Boolean", "case", "class", "extension", "for", "List", "match", "type",
};

static int child_not_id(const char *word)
{
    buffer b;
    buffer_init(&b);
    feed_input(word);
    Token t = get_next_token(&b);
    if (t.type == TOK_ID) {
        printf("WARN  rezervovane_%s: vraceno jako TOK_ID\n", word);
        return 0;
    }
    return 1;
}

/* cislo radku prvniho tokenu na kazdem neprazdnem radku */
typedef struct {
    const char *name;
    const char *input;
    int lines[16];          /* ocekavane line_num tokenu ID, 0 = konec */
} LineCase;

static const LineCase line_cases[] = {
    {"radky_zakladni", "a\nb\n\nc\n", {1, 2, 4, 0}},
    {"radky_komentare", "a\n// x\n/* y\nz */\nb\n", {1, 5, 0}},
    {"radky_viceradkovy_retezec", "a\nx = \"\"\"1\n2\n3\"\"\"\nb\n",
     {1, 2, 5, 0}},
    {"radky_zavorky", "f(a,\n  b,\n  c)\nd\n", {1, 1, 2, 3, 4, 0}},
};

static int child_lines(const LineCase *lc)
{
    buffer b;
    buffer_init(&b);
    feed_input(lc->input);
    int k = 0;
    for (int i = 0; i < MAX_TOKENS; i++) {
        Token t = get_next_token(&b);
        if (t.type == TOK_EOF)
            break;
        if (t.type != TOK_ID)
            continue;
        if (lc->lines[k] == 0)
            break;
        if (t.line_num != lc->lines[k]) {
            printf("WARN  %s: ID \"%s\" ma line_num %d, cekal %d\n", lc->name,
                   t.value.string_value, t.line_num, lc->lines[k]);
            return 0;
        }
        free(t.value.string_value);
        k++;
    }
    if (lc->lines[k] != 0) {
        printf("WARN  %s: chybi tokeny\n", lc->name);
        return 0;
    }
    return 1;
}

static int recommended_tests(void)
{
    int failed = 0;
    int n_kw = (int)(sizeof(ext_keywords) / sizeof(ext_keywords[0]));
    for (int i = 0; i < n_kw; i++) {
        pid_t pid = start_child();
        if (pid == 0) {
            if (freopen("/dev/null", "w", stderr) == NULL)
                _exit(2);
            _exit(child_not_id(ext_keywords[i]) ? CHILD_PASS : CHILD_FAIL);
        }
        int code = wait_child(pid);
        if (code != CHILD_PASS)
            failed++;
        if (code < 0)
            report_signal(ext_keywords[i], code);
    }

    int n_lines = (int)(sizeof(line_cases) / sizeof(line_cases[0]));
    for (int i = 0; i < n_lines; i++) {
        pid_t pid = start_child();
        if (pid == 0)
            _exit(child_lines(&line_cases[i]) ? CHILD_PASS : CHILD_FAIL);
        int code = wait_child(pid);
        if (code == CHILD_PASS)
            pass(line_cases[i].name);
        else
            failed++;
        if (code < 0)
            report_signal(line_cases[i].name, code);
        else if (code != CHILD_PASS && code != CHILD_FAIL)
            printf("WARN  %s: lexer skoncil s kodem %d\n", line_cases[i].name,
                   code);
    }
    return failed;
}

/* =================================================================
 *  main
 * ================================================================= */
#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))

typedef struct {
    const char *name;
    const char *desc;
    int total;
    int failed;
    int counts; /* pocita se do celkoveho vysledku */
} GroupResult;

static int wants(const char *filter, const char *name)
{
    return filter == NULL || strcmp(filter, name) == 0;
}

int main(int argc, char **argv)
{
    const char *filter = NULL;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-v") == 0)
            verbose = 1;
        else
            filter = argv[i];
    }

    GroupResult r[7];
    int nr = 0;

#define GROUP(NM, DESC, EXPR, TOT, CNT)                                       \
    if (wants(filter, NM)) {                                                  \
        printf("=== %s: %s ===\n", NM, DESC);                                 \
        r[nr].name = NM; r[nr].desc = DESC; r[nr].total = TOT;                \
        r[nr].counts = CNT; r[nr].failed = EXPR; nr++;                        \
    }

    GROUP("tokeny", "lexikalni jednotky (1.1)",
          run_token_group(tokeny, COUNT(tokeny)), COUNT(tokeny), 1);
    GROUP("odsazeni", "EOL, INDENT, DEDENT, zavorky (1.2)",
          run_token_group(odsazeni, COUNT(odsazeni)), COUNT(odsazeni), 1);
    GROUP("programy", "cele programy",
          run_token_group(programy, COUNT(programy)), COUNT(programy), 1);
    GROUP("lex_chyby", "musi skoncit kodem 1",
          run_error_group(lex_chyby, COUNT(lex_chyby)), COUNT(lex_chyby), 1);
    GROUP("odsaz_chyby", "chybne odsazeni, kod 1 nebo 2",
          run_error_group(odsaz_chyby, COUNT(odsaz_chyby)),
          COUNT(odsaz_chyby), 1);
    GROUP("buffer", "rozhrani buffer.h", buffer_tests(), 6, 1);
    GROUP("doporucene", "nebude testovano, nepocita se",
          recommended_tests(), COUNT(ext_keywords) + COUNT(line_cases), 0);

    remove(TMP_FILE);

    if (nr == 0) {
        printf("neznama skupina: %s\n", filter);
        return 2;
    }

    int total = 0, failed = 0;
    printf("\n%-12s %8s %8s\n", "skupina", "prošlo", "celkem");
    for (int i = 0; i < nr; i++) {
        printf("%-12s %8d %8d%s\n", r[i].name, r[i].total - r[i].failed,
               r[i].total, r[i].counts ? "" : "   (nepocita se)");
        if (r[i].counts) {
            total += r[i].total;
            failed += r[i].failed;
        }
    }
    printf("---\nprošlo: %d, selhalo: %d\n", total - failed, failed);
    return failed ? 1 : 0;
}