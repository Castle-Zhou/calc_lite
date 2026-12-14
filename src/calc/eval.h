#ifndef CALC_EVAL_H
#define CALC_EVAL_H

#include <util/error.h>
#include <num/calcnum.h>
#include <calc/ast.h>

/**
 * Evaluate an AST subtree.
 * @param node Root of the subtree; must not be NULL.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL.
 */
CalcNum *evaluate(const ASTNode *node, CalcError *err);

#endif // CALC_EVAL_H
