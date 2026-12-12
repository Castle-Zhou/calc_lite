#ifndef CALC_PARSER_H
#define CALC_PARSER_H

#include <util/error.h>
#include <calc/lexer.h>
#include <calc/ast.h>

/**
 * Parse a token array into an abstract syntax tree.
 * @param tokens Tokens from lex; they stay owned by the caller and are only
 *     read, so they must outlive the call.
 * @param err Receives the error; may be NULL.
 * @return The root node, or NULL. A token left over after the root fails with
 *     ERR_SYNTAX.
 */
ASTNode *parse(LexerNode *tokens, CalcError *err);

#endif // CALC_PARSER_H
