#include <assert.h>
#include <stdlib.h>
#include <string.h>

#include <util/error.h>
#include <util/str.h>
#include <calc/lexer.h>
#include <calc/parser.h>

typedef struct Parser {
    LexerNode *tokens;
    int index;
} Parser;


static CSTNode *newCSTNode(const LexerNode *token, int arity, CalcError *err) {
    CSTNode *node = malloc(sizeof(CSTNode));
    if (!node) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        return NULL;
    }

    node->raw = strSliceDup(token->raw, token->raw + strlen(token->raw));
    if (!node->raw) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        free(node);
        return NULL;
    }

    node->pos = token->pos;
    node->arity = arity;
    node->children = arity ? calloc(arity, sizeof(CSTNode *)) : NULL;
    if (arity && !node->children) {
        free(node->raw);
        free(node);
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        return NULL;
    }

    return node;
}

static LexerNode *peekToken(Parser *parser) {
    return &parser->tokens[parser->index];
}

static void consumeToken(Parser *parser) {
    if (peekToken(parser)->type != TK_NULL) {
        parser->index++;
    }
}

static int isMatchOperator(LexerNode *token, const char *ops) {
    return token->type == TK_OPERATOR && token->raw && strchr(ops, token->raw[0]);
}

// expr    := term  (('+'|'-') term ))*
static CSTNode *parseExpr(Parser *parser, CalcError *err);
// term    := unary (('*'|'/') unary))*
static CSTNode *parseTerm(Parser *parser, CalcError *err);
// unary   := ('+'|'-') unary | primary
static CSTNode *parseUnary(Parser *parser, CalcError *err);
// primary := number | '(' expr ')'
static CSTNode *parsePrimary(Parser *parser, CalcError *err);

void freeCSTNode(CSTNode *node) {
    if (!node) return;
    for (int i = 0; i < node->arity; i++) {
        freeCSTNode(node->children[i]);
    }

    free(node->children);
    free(node->raw);
    free(node);
}

CSTNode *parse(LexerNode *tokens, CalcError *err) {
    assert(tokens);

    Parser parser = {
        .tokens = tokens,
        .index  = 0,
    };

    CSTNode *root = parseExpr(&parser, err);
    if (!root) {
        return NULL;
    }

    if (peekToken(&parser)->type != TK_NULL) {
        setError(err, ERR_SYNTAX, peekToken(&parser)->pos);
        freeCSTNode(root);
        return NULL;
    }

    return root;
}

static CSTNode *parseExpr(Parser *parser, CalcError *err) {
    CSTNode *acc = parseTerm(parser, err);
    if (!acc) return NULL;

    while (isMatchOperator(peekToken(parser), "+-")) {
        LexerNode *opToken = peekToken(parser);
        consumeToken(parser);

        CSTNode *rhs = parseTerm(parser, err);
        if (!rhs) {
            freeCSTNode(acc);
            return NULL;
        }

        CSTNode *node = newCSTNode(opToken, 2, err);
        if (!node) {
            freeCSTNode(acc);
            freeCSTNode(rhs);
            return NULL;
        }

        // left associate
        node->children[0] = acc;
        node->children[1] = rhs;
        acc = node;
    }

    return acc;
}

static CSTNode *parseTerm(Parser *parser, CalcError *err) {
    CSTNode *acc = parseUnary(parser, err);
    if (!acc) return NULL;

    while (isMatchOperator(peekToken(parser), "*/")) {
        LexerNode *opToken = peekToken(parser);
        consumeToken(parser);

        CSTNode *rhs = parseUnary(parser, err);
        if (!rhs) {
            freeCSTNode(acc);
            return NULL;
        }

        CSTNode *node = newCSTNode(opToken, 2, err);
        if (!node) {
            freeCSTNode(acc);
            freeCSTNode(rhs);
            return NULL;
        }

        // left associate
        node->children[0] = acc;
        node->children[1] = rhs;
        acc = node;
    }

    return acc;
}

static CSTNode *parseUnary(Parser *parser, CalcError *err) {
    LexerNode *token = peekToken(parser);

    if (!isMatchOperator(token, "+-")) {
        // not prefix + or -.
        return parsePrimary(parser, err);
    }

    consumeToken(parser);

    CSTNode *operand = parseUnary(parser, err);
    if (!operand) return NULL;

    if (token->raw[0] == '+') {
        return operand;
    }

    CSTNode *node = newCSTNode(token, 1, err);
    if (!node) {
        freeCSTNode(operand);
        return NULL;
    }

    node->children[0] = operand;
    return node;
}

static CSTNode *parsePrimary(Parser *parser, CalcError *err) {
    LexerNode *token = peekToken(parser);

    if (token->type == TK_NUMBER) {
        CSTNode *node = newCSTNode(token, 0, err);
        if (!node) {
            return NULL;
        }

        consumeToken(parser);
        return node;
    } else if (token->type == TK_LBRACKET) {
        int start = token->pos;
        consumeToken(parser);

        CSTNode *exprNode = parseExpr(parser, err);
        if (!exprNode) {
            return NULL;
        }

        if (peekToken(parser)->type != TK_RBRACKET) {
            setError(err, ERR_SYNTAX, start);
            freeCSTNode(exprNode);
            return NULL;
        }

        // bracket ends here, take off the brackets.
        consumeToken(parser);
        return exprNode;
    }

    setError(err, ERR_SYNTAX, token->pos);
    return NULL;
}
