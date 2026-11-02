#ifndef CALC_AST_H
#define CALC_AST_H

#include <util/error.h>
#include <num/calcnum.h>
#include <calc/parser.h>

// OpFn is a function pointer type.
// it receive operands, arity and a out-err ptr.
typedef CalcNum *(*OpFn)(CalcNum **nums, int arity, CalcError *err);

typedef struct ASTNode {
    // as is a CalcNum* or a OpFn.
    // when type is ATOM,     as is a CalcNum *.
    // when type is OPERATOR, as is a OpFn.
    union {
        CalcNum *num;
        OpFn     op;
    } as;
    // arity is the operator number of the node.
    // when arity is 0,              this node is an atom.
    // when arity is greater than 0, this node is an operator with the given number of children.
    int arity;
    // the length of this ASTNode* array is arity.
    struct ASTNode **children;
    // the token's position.
    int pos;
} ASTNode;

ASTNode *buildAST(CSTNode *cstNode, CalcError *err);
CalcNum *evaluate(ASTNode *curr, CalcError *err);

void freeASTNode(ASTNode *node);

#endif // CALC_AST_H
