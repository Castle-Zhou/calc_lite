#ifndef CALC_PARSER_H
#define CALC_PARSER_H

#include <util/error.h>
#include <util/tree.h>
#include <calc/lexer.h>
#include <calc/ops.h>

/**
 * Payload of a concrete syntax tree node.
 */
typedef struct CSTData {
    /** Literal text of an atom; NULL for an operator node. */
    char *raw;
    /** Symbol table entry of an operator; NULL for an atom. */
    const OpDef *op;
    /** Source position of the node. */
    int pos;
} CSTData;

/**
 * Free a CST built by parse.
 * @param tree Root of the CST; NULL is ignored.
 */
void freeCST(Tree *tree);

/**
 * Parse a token array into a concrete syntax tree.
 * @param tokens Tokens from lex; they stay owned by the caller and are only
 *     read, so they must outlive the call.
 * @param err Receives the error; may be NULL.
 * @return The root tree, or NULL. A token left over after the root fails with
 *     ERR_SYNTAX.
 */
Tree *parse(LexerNode *tokens, CalcError *err);

#endif // CALC_PARSER_H
