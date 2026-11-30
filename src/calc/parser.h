#ifndef CALC_PARSER_H
#define CALC_PARSER_H

#include <util/error.h>
#include <calc/lexer.h>
#include <calc/ops.h>

typedef struct CSTNode {
    /** Literal text of an atom; NULL for an operator node. */
    char *raw;
    int pos;
    /** Symbol table entry of an operator; NULL for an atom. */
    const OpDef *op;
    int arity;
    struct CSTNode **children;
} CSTNode;

/**
 * Free a CST subtree.
 * @param node Root of the subtree; NULL is ignored.
 */
void freeCSTNode(CSTNode *node);

/**
 * Parse a token array into a concrete syntax tree.
 * @param tokens Tokens from lex; they stay owned by the caller and are only
 *     read, so they must outlive the call.
 * @param err Receives the error; may be NULL.
 * @return The root node, or NULL. A token left over after the root fails with
 *     ERR_SYNTAX.
 */
CSTNode *parse(LexerNode *tokens, CalcError *err);

#endif // CALC_PARSER_H
