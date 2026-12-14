#ifndef CALC_LEXER_H
#define CALC_LEXER_H

#include <util/error.h>

typedef enum TokenType {
    TK_NULL,
    TK_NUMBER,   /**< Exact decimal literal: (\d+(\.\d*)?|\.\d+) */
    TK_FLOAT,    /**< Floating literal: decimal form followed by 'd', with an
                      optional e/E exponent before the suffix */
    TK_OPERATOR, /**< one of +, -, *, / */
    TK_LBRACKET, /**< "(" */
    TK_RBRACKET, /**< ")" */
} TokenType;

typedef struct LexerNode {
    char *lexeme;
    int pos;
    TokenType type;
} LexerNode;

/**
 * Tokenize an expression.
 * @param expr NUL-terminated expression; whitespace is skipped.
 * @param err Receives the error; may be NULL.
 * @return A heap-allocated token array terminated by a TK_NULL node, or NULL.
 *     An unknown character fails with ERR_INVALID_CHARACTER, a lone '.' with
 *     ERR_SYNTAX and exceeding the token limit with ERR_TOO_LONG. A float
 *     token's lexeme excludes the trailing 'd' and is suitable for
 *     bigFloatFromStr.
 */
LexerNode *lex(const char *expr, CalcError *err);

/**
 * Free a token array returned by lex.
 * @param nodes Token array; NULL is ignored.
 */
void freeLexerNode(LexerNode *nodes);

#endif // CALC_LEXER_H
