#include <assert.h>

#include <util/error.h>
#include <num/calcnum.h>
#include <calc/lexer.h>
#include <calc/ops.h>
#include <calc/ast.h>
#include <calc/parser.h>

typedef struct Parser {
    LexerNode *tokens;
    int index;
    uint32_t floatPrec;
} Parser;

/** Return the current token. */
static LexerNode *parserPeek(Parser *parser);
/** Consume the current token unless it is EOF; return it. */
static LexerNode *parserConsume(Parser *parser);
/** Report whether the parser is at EOF. */
static int parserEof(const Parser *parser);
/** Report whether the current token has the given type. */
static int parserAt(const Parser *parser, TokenType type);
/** Record a syntax error at the current token. */
static void parserError(Parser *parser, CalcError *err);
/** Consume a token of the expected type or record a syntax error. */
static LexerNode *parserExpect(Parser *parser, TokenType type, CalcError *err);
/** Left binding power of an infix operator. */
static int infixLeftPower(const OpDef *def);
/** Right binding power of an infix operator. */
static int infixRightPower(const OpDef *def);
/** Parse an exact number literal. */
static ASTNode *parseNumber(Parser *parser, CalcError *err);
/** Parse a float literal. */
static ASTNode *parseFloat(Parser *parser, CalcError *err);
/** Parse a parenthesized expression. */
static ASTNode *parseParenthesized(Parser *parser, CalcError *err);
/** Parse a prefix operator and its operand. */
static ASTNode *parsePrefixOperator(Parser *parser, const OpDef *def,
                                    CalcError *err);
/** Parse a literal, prefix operator, or parenthesized expression. */
static ASTNode *parsePrefix(Parser *parser, CalcError *err);
/** Parse an expression with the given minimum binding power. */
static ASTNode *parseExpression(Parser *parser, int minPower, CalcError *err);

static LexerNode *parserPeek(Parser *parser) {
    return &parser->tokens[parser->index];
}

static LexerNode *parserConsume(Parser *parser) {
    LexerNode *token = parserPeek(parser);
    if (token->type != TK_NULL) {
        parser->index++;
    }
    return token;
}

static int parserEof(const Parser *parser) {
    return parser->tokens[parser->index].type == TK_NULL;
}

static int parserAt(const Parser *parser, TokenType type) {
    return parser->tokens[parser->index].type == type;
}

static void parserError(Parser *parser, CalcError *err) {
    setError(err, ERR_SYNTAX, parserPeek(parser)->pos);
}

static LexerNode *parserExpect(Parser *parser, TokenType type, CalcError *err) {
    if (!parserAt(parser, type)) {
        parserError(parser, err);
        return NULL;
    }
    return parserConsume(parser);
}

// The infix priority from ops.h is the left binding power. A left-associative
// operator allows the same priority on the right, so its right binding power is
// one larger; a right-associative one keeps the same power.
static int infixLeftPower(const OpDef *def) {
    return def->priority;
}

static int infixRightPower(const OpDef *def) {
    return def->priority + (def->assoc == OP_ASSOC_LEFT ? 1 : 0);
}

//   expr    := prefix (infix expr)*, the binding powers decide where the right
//              operand stops
//   prefix  := number | prefix-operator expr | '(' expr ')'

ASTNode *parse(LexerNode *tokens, CalcError *err) {
    return parseWithPrec(tokens, BIGFLOAT_DEFAULT_PREC, err);
}

ASTNode *parseWithPrec(LexerNode *tokens, uint32_t floatPrec, CalcError *err) {
    assert(tokens);

    if (floatPrec < BIGFLOAT_MIN_PREC || floatPrec > BIGFLOAT_MAX_PREC) {
        setError(err, floatPrec < BIGFLOAT_MIN_PREC ? ERR_UNDEFINED
                                                    : ERR_OVERFLOW,
                 ERR_POS_UNKNOWN);
        return NULL;
    }

    Parser parser = {
        .tokens    = tokens,
        .index     = 0,
        .floatPrec = floatPrec,
    };

    ASTNode *root = parseExpression(&parser, 0, err);
    if (!root) {
        return NULL;
    }

    if (!parserEof(&parser)) {
        parserError(&parser, err);
        freeASTNode(root);
        return NULL;
    }

    return root;
}

static ASTNode *parseNumber(Parser *parser, CalcError *err) {
    LexerNode *token = parserConsume(parser);

    CalcNum *num = parseFromStr(token->lexeme, err);
    if (!num) {
        if (err) {
            setError(err, err->kind, token->pos);
        }
        return NULL;
    }

    ASTNode *node = newNumberNode(num, token->pos, err);
    if (!node) {
        calcNumFree(num);
        return NULL;
    }

    return node;
}

static ASTNode *parseFloat(Parser *parser, CalcError *err) {
    LexerNode *token = parserConsume(parser);

    CalcNum *num = parseFloatFromStr(token->lexeme, parser->floatPrec, err);
    if (!num) {
        if (err) {
            setError(err, err->kind, token->pos);
        }
        return NULL;
    }

    ASTNode *node = newNumberNode(num, token->pos, err);
    if (!node) {
        calcNumFree(num);
        return NULL;
    }

    return node;
}

static ASTNode *parseParenthesized(Parser *parser, CalcError *err) {
    parserConsume(parser); // '('

    ASTNode *node = parseExpression(parser, 0, err);
    if (!node) {
        return NULL;
    }

    if (!parserExpect(parser, TK_RBRACKET, err)) {
        freeASTNode(node);
        return NULL;
    }

    // the parentheses are gone from the tree.
    return node;
}

static ASTNode *parsePrefixOperator(Parser *parser, const OpDef *def, CalcError *err) {
    assert(def->arity == 1);

    LexerNode *token = parserConsume(parser);

    ASTNode *operand = parseExpression(parser, def->priority, err);
    if (!operand) {
        return NULL;
    }

    ASTNode *node = newOpNode(def->fn, def->arity, token->pos, err);
    if (!node) {
        freeASTNode(operand);
        return NULL;
    }

    node->payload.op.children[0] = operand;
    return node;
}

static ASTNode *parsePrefix(Parser *parser, CalcError *err) {
    LexerNode *token = parserPeek(parser);

    switch (token->type) {
    case TK_NUMBER:
        return parseNumber(parser, err);

    case TK_FLOAT:
        return parseFloat(parser, err);

    case TK_LBRACKET:
        return parseParenthesized(parser, err);

    case TK_OPERATOR: {
        const OpDef *def = opsFind(token->lexeme, OP_FIXITY_PREFIX);
        if (def) {
            return parsePrefixOperator(parser, def, err);
        }
        break;
    }

    case TK_RBRACKET:
    case TK_NULL:
    default:
        break;
    }

    parserError(parser, err);
    return NULL;
}

static ASTNode *parseExpression(Parser *parser, int minPower, CalcError *err) {
    ASTNode *left = parsePrefix(parser, err);
    if (!left) return NULL;

    for (;;) {
        LexerNode *opToken = parserPeek(parser);
        if (opToken->type != TK_OPERATOR) break;

        const OpDef *def = opsFind(opToken->lexeme, OP_FIXITY_INFIX);
        if (!def || infixLeftPower(def) < minPower) break;
        assert(def->arity == 2);

        parserConsume(parser);

        ASTNode *right = parseExpression(parser, infixRightPower(def), err);
        if (!right) {
            freeASTNode(left);
            return NULL;
        }

        ASTNode *node = newOpNode(def->fn, def->arity, opToken->pos, err);
        if (!node) {
            freeASTNode(left);
            freeASTNode(right);
            return NULL;
        }

        node->payload.op.children[0] = left;
        node->payload.op.children[1] = right;
        left = node;
    }

    return left;
}
