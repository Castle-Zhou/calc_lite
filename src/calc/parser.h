#ifndef CALC_PARSER_H
#define CALC_PARSER_H

#include <util/error.h>
#include <calc/lexer.h>

typedef struct CSTNode {
    char *raw;
    int pos;
    int arity;
    struct CSTNode **children;
} CSTNode;

void freeCSTNode(CSTNode *node);
CSTNode *parse(LexerNode *tokens, CalcError *err);

#endif // CALC_PARSER_H
