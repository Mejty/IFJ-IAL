#include "../include/psa.h"
#include "../include/ast.h"
#include "../include/stack.h"
#include "../include/token.h"
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

typedef enum { PSA_ERR, PSA_LT, PSA_EQ, PSA_GT } PSARel;

#define TABLE_SIZE (SYM_RPAREN + 1)    // posledni terminal v enum PSASymbol + 1

static const PSARel psa_table[TABLE_SIZE][TABLE_SIZE] = {
    // radek predstavuje symbol na stacku
    {PSA_LT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_LT, PSA_LT,
     PSA_GT},     // unarni -
    {PSA_LT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_LT, PSA_LT,
     PSA_GT},     // *
    {PSA_LT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_LT, PSA_LT,
     PSA_GT},     // /
    {PSA_LT, PSA_LT, PSA_LT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_LT, PSA_LT,
     PSA_GT},     // +
    {PSA_LT, PSA_LT, PSA_LT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_LT, PSA_LT,
     PSA_GT},     // -
    {PSA_LT, PSA_LT, PSA_LT, PSA_LT, PSA_LT, PSA_ERR, PSA_ERR, PSA_ERR, PSA_ERR, PSA_GT, PSA_GT, PSA_GT, PSA_LT, PSA_LT,
     PSA_GT},     // <
    {PSA_LT, PSA_LT, PSA_LT, PSA_LT, PSA_LT, PSA_ERR, PSA_ERR, PSA_ERR, PSA_ERR, PSA_GT, PSA_GT, PSA_GT, PSA_LT, PSA_LT,
     PSA_GT},     // <=
    {PSA_LT, PSA_LT, PSA_LT, PSA_LT, PSA_LT, PSA_ERR, PSA_ERR, PSA_ERR, PSA_ERR, PSA_GT, PSA_GT, PSA_GT, PSA_LT, PSA_LT,
     PSA_GT},     // >
    {PSA_LT, PSA_LT, PSA_LT, PSA_LT, PSA_LT, PSA_ERR, PSA_ERR, PSA_ERR, PSA_ERR, PSA_GT, PSA_GT, PSA_GT, PSA_LT, PSA_LT,
     PSA_GT},     // >=
    {PSA_LT, PSA_LT, PSA_LT, PSA_LT, PSA_LT, PSA_LT, PSA_LT, PSA_LT, PSA_LT, PSA_ERR, PSA_ERR, PSA_GT, PSA_LT, PSA_LT,
     PSA_GT},     // ==
    {PSA_LT, PSA_LT, PSA_LT, PSA_LT, PSA_LT, PSA_LT, PSA_LT, PSA_LT, PSA_LT, PSA_ERR, PSA_ERR, PSA_GT, PSA_LT, PSA_LT,
     PSA_GT},     // !=
    {PSA_LT, PSA_LT, PSA_LT, PSA_LT, PSA_LT, PSA_LT, PSA_LT, PSA_LT, PSA_LT, PSA_LT, PSA_LT, PSA_ERR, PSA_LT, PSA_LT,
     PSA_ERR},    // $
    {PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_ERR, PSA_ERR,
     PSA_GT},     // id
    {PSA_LT, PSA_LT, PSA_LT, PSA_LT, PSA_LT, PSA_LT, PSA_LT, PSA_LT, PSA_LT, PSA_LT, PSA_LT, PSA_ERR, PSA_LT, PSA_LT,
     PSA_EQ},     // (
    {PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_GT, PSA_ERR, PSA_ERR,
     PSA_GT},     // )
};

static PSASymbol token_to_sym(Token* t, PSASymbol prev, int l_paren_count) {
    switch (t->type) {
    // operatory
    case TOK_MUL:
        return SYM_MUL;
    case TOK_DIV:
        return SYM_DIV;
    case TOK_PLUS:
        return SYM_PLUS;
    case TOK_MINUS:
        // pokud je - za operandem nebo za ) je to binarni -
        if (prev == SYM_ID || prev == SYM_RPAREN) {
            return SYM_MINUS;
        }
        return SYM_UNARY_MINUS;
    case TOK_LT:
        return SYM_LT;
    case TOK_LE:
        return SYM_LE;
    case TOK_GT:
        return SYM_GT;
    case TOK_GE:
        return SYM_GE;
    case TOK_EQ:
        return SYM_EQ;
    case TOK_NEQ:
        return SYM_NEQ;
    // operandy
    case TOK_ID:
    case TOK_INT:
    case TOK_DOUBLE:
    case TOK_STRING:
        return SYM_ID;
    // zavorky
    case TOK_LPAREN:
        return SYM_LPAREN;
    case TOK_RPAREN:
        if (l_paren_count > 0) {
            return SYM_RPAREN;
        }
        return SYM_END;
    default:
        return SYM_END;
    }
}

static bool is_operator(PSASymbol s) {
    return s >= SYM_MUL && s <= SYM_NEQ;
}

static Op symbol_to_op(PSASymbol sym) {
    switch (sym) {
    case SYM_MUL:
        return OP_MUL;
    case SYM_DIV:
        return OP_DIV;
    case SYM_PLUS:
        return OP_PLUS;
    case SYM_MINUS:
        return OP_MINUS;
    case SYM_LT:
        return OP_LT;
    case SYM_LE:
        return OP_LE;
    case SYM_GT:
        return OP_GT;
    case SYM_GE:
        return OP_GE;
    case SYM_EQ:
        return OP_EQ;
    case SYM_NEQ:
        return OP_NEQ;
    default:
        break;
    }
    return OP_NEG;    // nemelo by nastat
}

static bool reduce(Stack* s) {
    int end = (int)s->size - 1;
    while (end >= 0 && s->items[end].sym != SYM_STOP) {
        end--;
    }
    if (end < 0) {
        return false;
    }

    StackItem* handle = &s->items[end + 1];
    int        count  = (int)s->size - 1 - end;
    Expr*      e      = NULL;

    if (count == 1 && handle[0].sym == SYM_ID) {                                              // E :: id
        e = handle[0].node;
    } else if (count == 2 && handle[0].sym == SYM_UNARY_MINUS && handle[1].sym == SYM_E) {    // E :: -E
        e = expr_new_unary(OP_NEG, handle[1].node, handle[0].line);
    } else if (count == 3 && handle[0].sym == SYM_E && is_operator(handle[1].sym) &&
               handle[2].sym == SYM_E) {                                                      // E :: E op E
        e = expr_new_binary(handle[0].node, symbol_to_op(handle[1].sym), handle[2].node, handle[1].line);
    } else if (count == 3 && handle[0].sym == SYM_LPAREN && handle[1].sym == SYM_E &&
               handle[2].sym == SYM_RPAREN) {                                                 // E :: (E)
        e = handle[1].node;
    } else {
        return false;
    }
    if (e == NULL) {
        exit(99);
    }

    s->size        = (size_t)end;
    StackItem item = {SYM_E, e, e->line};
    return stack_push(s, item);
}

static Expr* make_ast_leaf(Parser* p) {
    switch (p->cur.type) {
    case TOK_INT:
        return expr_new_int((long long)p->cur.value.int_value, p->cur.line_num);
    case TOK_DOUBLE:
        return expr_new_double(p->cur.value.double_value, p->cur.line_num);
    case TOK_STRING:
        return expr_new_string(p->cur.value.string_value, p->cur.line_num);
    case TOK_ID:
        return expr_new_id(p->cur.value.string_value, p->cur.line_num);
    default:
        return NULL;
    }
}

static void free_func_stuff(Expr** args, size_t argc, char* name) {
    for (size_t i = 0; i < argc; i++) {
        expr_free(args[i]);
    }
    free(name);
    free(args);
}

static Expr* parse_func(Parser* p) {
    char* name = strdup(p->cur.value.string_value);    // ulozeni protoze parser_advance zahodi posledni token
    if (!name) {
        parser_free(p);
        exit(99);         // TODO: udelat custom exit funkci pro vraceni do mainu a postupne uvolneni vseho
    }

    int line = p->cur.line_num;

    parser_advance(p);
    parser_advance(p);    // presun za (

    Expr** args = NULL;
    size_t argc = 0;
    size_t cap  = 0;

    if (p->cur.type != TOK_RPAREN) {
        while (true) {
            Expr* arg = psa_parse_expr(p);
            if (argc == cap) {
                size_t new_cap = (cap == 0) ? 4 : cap * 2;
                Expr** tmp     = realloc(args, sizeof(Expr*) * new_cap);
                if (tmp == NULL) {
                    free(arg);
                    free_func_stuff(args, argc, name);
                    parser_free(p);
                    exit(99);
                }
                args = tmp;
                cap  = new_cap;
            }
            args[argc] = arg;
            argc++;

            if (p->cur.type != TOK_COMMA) {
                break;
            }
            parser_advance(p);
        }
    }

    if (p->cur.type != TOK_RPAREN) {
        free_func_stuff(args, argc, name);
        parser_free(p);
        exit(2);
    }
    parser_advance(p);

    Expr* ret = expr_new_func(name, args, argc, line);
    free(name);
    if (ret == NULL) {
        free_func_stuff(args, argc, NULL);
        exit(99);
    }
    return ret;
}

static StackItem read_input(Parser* p, PSASymbol prev, int* l_paren_count) {
    StackItem ret;
    ret.line = p->cur.line_num;
    ret.sym  = SYM_END;
    ret.node = NULL;

    if (p->cur.type == TOK_ID && parser_peek(p)->type == TOK_LPAREN) {
        Expr* e = parse_func(p);
        if (e == NULL) {
            parser_free(p);
            exit(99);
        }
        ret.sym  = SYM_ID;
        ret.node = e;
        ret.line = e->line;
        return ret;
    }

    if (p->cur.type == TOK_LPAREN && parser_peek(p)->type == TOK_RPAREN) {
        int   line = p->cur.line_num;
        Expr* e    = expr_new_unit(line);
        if (e == NULL) {
            parser_free(p);
            exit(99);
        }
        ret.sym  = SYM_ID;
        ret.node = e;
        ret.line = e->line;
        parser_advance(p);
        parser_advance(p);
        return ret;
    }

    PSASymbol symbol = token_to_sym(&p->cur, prev, *l_paren_count);
    ret.sym          = symbol;
    if (symbol == SYM_END) {
        return ret;
    }
    if (symbol == SYM_ID) {
        Expr* e = make_ast_leaf(p);
        if (e == NULL) {
            parser_free(p);
            exit(99);
        }
        ret.node = e;
    }
    if (symbol == SYM_LPAREN) {
        *l_paren_count = *l_paren_count + 1;
    }
    if (symbol == SYM_RPAREN) {
        *l_paren_count = *l_paren_count - 1;
    }

    parser_advance(p);
    return ret;
}

static void psa_parse_free(Stack* s, StackItem* item, Parser* p) {
    for (size_t i = 0; i < s->size; i++) {
        expr_free(s->items[i].node);
    }

    expr_free(item->node);
    parser_free(p);
    stack_free(s);
    exit(2);
}

Expr* psa_parse_expr(Parser* p) {
    Stack s;
    stack_init(&s);
    stack_push(&s, (StackItem){.sym = SYM_END, .node = NULL, .line = 0});

    PSASymbol prev          = SYM_END;
    int       l_paren_count = 0;
    StackItem input         = read_input(p, prev, &l_paren_count);

    while (true) {
        PSASymbol top_t_sym = stack_top_terminal(&s)->sym;
        if (top_t_sym == SYM_END && input.sym == SYM_END) {
            break;
        }

        switch (psa_table[top_t_sym][input.sym]) {
        case PSA_LT:    // <
            stack_insert_stop_after_top_terminal(&s);
            // fall through

        case PSA_EQ:    // =
            stack_push(&s, input);
            prev  = input.sym;
            input = read_input(p, prev, &l_paren_count);
            break;

        case PSA_GT:    // >
            if (!reduce(&s)) {
                psa_parse_free(&s, &input, p);
            }
            break;

        default:
            psa_parse_free(&s, &input, p);
        }
    }

    if (s.size != 2 || s.items[1].sym != SYM_E) {
        psa_parse_free(&s, &input, p);
    }
    Expr* e = s.items[1].node;
    stack_free(&s);
    return e;
}
