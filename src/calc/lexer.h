#ifndef CALC_LEXER_H
#define CALC_LEXER_H

#include <util/error.h>

typedef enum TokenType {
    TK_NULL,
    TK_NUMBER,   // (\d+(\.\d*)?|\.\d+)
    TK_OPERATOR, // +-\*/
    TK_LBRACKET, // \(
    TK_RBRACKET, // \)
} TokenType;

typedef struct LexerNode {
    char *raw;
    int pos;
    TokenType type;
} LexerNode;

LexerNode *lex(const char *expr, CalcError *err);
void freeLexerNode(LexerNode *nodes);

#endif // CALC_LEXER_H
