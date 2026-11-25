#ifndef CALC_PARSER_H
#define CALC_PARSER_H

#include <util/error.h>
#include <calc/lexer.h>
#include <calc/ops.h>

typedef struct CSTNode {
    // raw is the literal text of an atom, NULL for an operator node.
    char *raw;
    int pos;
    // op is the symbol table entry of an operator, NULL for an atom.
    const OpDef *op;
    int arity;
    struct CSTNode **children;
} CSTNode;

void freeCSTNode(CSTNode *node);
CSTNode *parse(LexerNode *tokens, CalcError *err);

#endif // CALC_PARSER_H
