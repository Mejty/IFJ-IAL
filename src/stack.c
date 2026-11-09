#include "../include/stack.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

bool stack_init(Stack *s) {
    StackItem *tmp = (StackItem *) malloc(sizeof(StackItem) * STACK_INIT_CAP);
    if (tmp == NULL) {
        s->size = 0;
        s->cap = 0;
        s->items = NULL;
        //todo vypsat stderr
        return false;
    }
    s->size = 0;
    s->cap = STACK_INIT_CAP;
    s->items = tmp;
    return true;
}

void stack_free(Stack *s) {
    free(s->items);
    s->size = 0;
    s->cap = 0;
    s->items = NULL;
}

static bool stack_realloc_times_2(Stack *s) {
    if (s->size < s->cap) {
        return true;
    }
    size_t tmpcap = s->cap * 2;
    if (tmpcap == 0) {
        tmpcap = STACK_INIT_CAP;
    }

    StackItem *tmp = realloc(s->items, sizeof(StackItem) * tmpcap);

    if (tmp == NULL) {
        //todo vypsat stderr
        return false;
    }
    s->cap = tmpcap;
    s->items = tmp;
    return true;
}

bool stack_push(Stack *s, StackItem item) {
    if (!stack_realloc_times_2(s)) {
        return false;
    }

    s->items[s->size] = item;
    s->size++;
    return true;
}

bool stack_pop(Stack *s, StackItem *ret) {
    if (s->size == 0) {
        //todo vypsat stderr
        return false;
    }
    s->size--;
    if (ret != NULL) {
        *ret = s->items[s->size];
    }
    
    return true;
}

StackItem *stack_top(Stack *s) {
    if (s->size == 0) {
        //todo vypsat stderr
        return NULL;
    }
    return &s->items[s->size - 1];
}

StackItem *stack_top_terminal(Stack *s) {
    for (int i = (int) s->size - 1; i >= 0; i--) {
        if (s->items[i].sym < SYM_E) { // je to terminal
            return &s->items[i];
        }
    }
    // nemelo by nastat protoze je tam vzdy $
    return NULL;
}

bool stack_insert_after_top_terminal(Stack *s) {
    int index = -1;
    for (int i = (int) s->size - 1; i >= 0; i--) {
        if (s->items[i].sym < SYM_E) { // je to terminal
            index = i;
            break;
        }
    }
    if (index == -1) {
        //todo vypsat stderr
        return false;
    }
    

    if (!stack_realloc_times_2(s)) {
        return false;
    }

    memmove(&s->items[index + 2], &s->items[index + 1], (s->size - (size_t) (index + 1)) * sizeof(StackItem));

    s->items[index + 1].sym = SYM_STOP;
    s->items[index + 1].node = NULL;
    s->size++;
    return true;
}

