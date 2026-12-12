#ifndef CALC_AST_H
#define CALC_AST_H

#include <util/error.h>
#include <num/calcnum.h>
#include <calc/ops.h>

/**
 * Kind of an abstract syntax tree node.
 */
typedef enum ASTKind {
    AST_KIND_NUMBER,
    AST_KIND_OPERATOR,
} ASTKind;

/**
 * Node of an abstract syntax tree.
 *
 * A number node is a leaf holding a value; an operator node holds an operator
 * function and its operands.
 */
typedef struct ASTNode {
    ASTKind kind;
    /** Position of the token in the source expression. */
    int pos;
    union {
        /** Value of an AST_KIND_NUMBER node. */
        CalcNum *num;
        struct {
            /** Function that evaluates the operator. */
            OpFn fn;
            /** Number of operands; always greater than zero. */
            int arity;
            /** Operand nodes; the array has arity elements. */
            struct ASTNode **children;
        } op;
    } as;
} ASTNode;

/**
 * Create a number node.
 * @param num Value the node takes ownership of; must not be NULL.
 * @param pos Position of the literal in the source expression.
 * @param err Receives the error; may be NULL.
 * @return The new node, or NULL with ERR_OUT_OF_MEMORY. On failure the caller
 *     still owns num.
 */
ASTNode *newNumberNode(CalcNum *num, int pos, CalcError *err);

/**
 * Create an operator node with empty operand slots.
 * @param fn Function that evaluates the operator.
 * @param arity Number of operands; must be greater than zero.
 * @param pos Position of the operator in the source expression.
 * @param err Receives the error; may be NULL.
 * @return The new node, or NULL with ERR_OUT_OF_MEMORY.
 */
ASTNode *newOpNode(OpFn fn, int arity, int pos, CalcError *err);

/**
 * Evaluate an AST subtree.
 * @param node Root of the subtree; must not be NULL.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL.
 */
CalcNum *evaluate(const ASTNode *node, CalcError *err);

/**
 * Free an AST and the values it holds.
 * @param node Root of the AST; NULL is ignored.
 */
void freeASTNode(ASTNode *node);

#endif // CALC_AST_H
