#include "stack.h"

void initStack(Stack *s) {
    s->top = -1;
}

bool isEmpty(Stack *s) {
    return s->top == -1;
}

bool isFull(Stack *s) {
    return s->top == MAX_STACK - 1;
}

void push(Stack *s, Cell c) {
    if (!isFull(s)) {
        s->data[++(s->top)] = c;
    }
}

Cell pop(Stack *s) {
    Cell empty = {-1, -1};
    if (!isEmpty(s)) {
        return s->data[(s->top)--];
    }
    return empty;
}

Cell peek(Stack *s) {
    Cell empty = {-1, -1};
    if (!isEmpty(s)) {
        return s->data[s->top];
    }
    return empty;
}