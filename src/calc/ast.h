#ifndef CALC_AST_H
#define CALC_AST_H

#include <util/error.h>
#include <num/calcnum.h>
#include <calc/ops.h>
#include <calc/parser.h>

typedef struct ASTNode {
    /**
     * Payload of the node: a value for an atom, an operator function for an
     * operator.
     */
    union {
        CalcNum *num;
        OpFn     op;
    } as;
    /**
     * Number of children; 0 marks an atom, greater than 0 an operator.
     */
    int arity;
    /** Child nodes; the array has arity elements. */
    struct ASTNode **children;
    /** Position of the token in the source expression. */
    int pos;
} ASTNode;

/**
 * Convert a CST into an AST, parsing every atom into a value.
 * @param cstNode Root of the CST; it stays owned by the caller.
 * @param err Receives the error; may be NULL.
 * @return The root node, or NULL.
 */
ASTNode *buildAST(CSTNode *cstNode, CalcError *err);

/**
 * Evaluate an AST subtree.
 * @param curr Root of the subtree.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL.
 */
CalcNum *evaluate(ASTNode *curr, CalcError *err);

/**
 * Free an AST subtree and the values it holds.
 * @param node Root of the subtree; NULL is ignored.
 */
void freeASTNode(ASTNode *node);

#endif // CALC_AST_H
