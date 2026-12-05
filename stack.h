#ifndef STACK_H
#define STACK_H

#include <stdbool.h>

#define MAX_STACK 100

typedef struct {
    int row;
    int col;
} Cell;

typedef struct {
    Cell data[MAX_STACK];
    int top;
} Stack;

void initStack(Stack *s);
bool isEmpty(Stack *s);
bool isFull(Stack *s);
void push(Stack *s, Cell c);
Cell pop(Stack *s);
Cell peek(Stack *s);

#endif