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

typedef struct ASTNode ASTNode;

/**
 * Payload of an AST_KIND_NUMBER node.
 */
typedef struct ASTNumberData {
    /** Literal value; non-NULL and owned by the node. */
    CalcNum *num;
} ASTNumberData;

/**
 * Payload of an AST_KIND_OPERATOR node.
 */
typedef struct ASTOperatorData {
    /** Function that evaluates the operator. */
    OpFn fn;
    /** Number of operands; always greater than zero. */
    int arity;
    /** Operand nodes; the array has arity elements. */
    ASTNode **children;
} ASTOperatorData;

/**
 * Payload of an AST node.
 *
 * ASTNode.kind selects the active union member: AST_KIND_NUMBER uses number,
 * AST_KIND_OPERATOR uses op.
 */
typedef union ASTPayload {
    ASTNumberData number;
    ASTOperatorData op;
} ASTPayload;

/**
 * Node of an abstract syntax tree.
 */
struct ASTNode {
    ASTKind kind;
    /** Position of the token in the source expression. */
    int pos;
    /** Payload selected by kind. */
    ASTPayload payload;
};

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
