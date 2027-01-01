#ifndef CHINAR_PARSER_H
#define CHINAR_PARSER_H
#include "lexer.h"

typedef enum {
    VALUE, UNARY, BINARY, CALL, DECL, ASSIGN, PRINT, IF, LOOP, BREAK,
    CONTINUE, RETURN, FUNCTION, PARAM, DISCARD, ARRAY, INDEX, STORE_INDEX
} Form;

typedef struct Node Node;
struct Node {
    Form form;
    Token token;
    Kind type;
    Node *a, *b, *c, *next, *step;
};

typedef struct {
    Token at;
    const char *message;
} Error;

typedef struct {
    Node *first;
    struct Page *pages;
    Error error;
    const char *src;
} Tree;

Tree parse(const char *src, size_t size);
void free_tree(Tree *tree);
#endif
