#ifndef CALC_AST_H
#define CALC_AST_H

#include <util/error.h>
#include <util/tree.h>
#include <num/calcnum.h>
#include <calc/ops.h>

/**
 * Payload of an abstract syntax tree node.
 */
typedef struct ASTData {
    /** Atom value; non-NULL when the node has no children. */
    CalcNum *num;
    /** Operator function; non-NULL when the node has children. */
    OpFn op;
    /** Source position of the node. */
    int pos;
} ASTData;

/**
 * Convert a CST into an AST.
 * @param cst Root of the CST; it stays owned by the caller.
 * @param err Receives the error; may be NULL.
 * @return The root tree, or NULL.
 */
Tree *buildAST(const Tree *cst, CalcError *err);

/**
 * Evaluate an AST subtree.
 * @param ast Root of the subtree.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL.
 */
CalcNum *evaluate(const Tree *ast, CalcError *err);

/**
 * Free an AST and the values it holds.
 * @param tree Root of the AST; NULL is ignored.
 */
void freeAST(Tree *tree);

#endif // CALC_AST_H
