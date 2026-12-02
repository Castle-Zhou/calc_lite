#include <assert.h>
#include <stdlib.h>
#include <string.h>

#include <util/error.h>
#include <util/str.h>
#include <calc/lexer.h>
#include <calc/ops.h>
#include <calc/parser.h>
#include <util/debug.h>

typedef struct Parser {
    LexerNode *tokens;
    int index;
} Parser;

static CSTNode *newCSTNode(const LexerNode *token, const OpDef *op, int arity, CalcError *err) {
    TRACE_IN();
    CSTNode *node = malloc(sizeof(CSTNode));
    if (!node) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        return NULL;
    }

    node->raw = NULL;
    if (!op) {
        node->raw = strSliceDup(token->raw, token->raw + strlen(token->raw));
        if (!node->raw) {
            setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
            free(node);
            return NULL;
        }
    }

    node->pos = token->pos;
    node->op = op;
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
    TRACE_IN();
    return &parser->tokens[parser->index];
}

static void consumeToken(Parser *parser) {
    TRACE_IN();
    if (peekToken(parser)->type != TK_NULL) {
        parser->index++;
    }
}

// Precedence climbing over the symbol table in ops.h:
//   expr    := unary (infix expr)*, the infix priority and associativity
//              decide where the right operand stops
//   unary   := prefix expr | primary
//   primary := number | '(' expr ')'
static CSTNode *parseExpr(Parser *parser, int minPriority, CalcError *err);
static CSTNode *parseUnary(Parser *parser, CalcError *err);
static CSTNode *parsePrimary(Parser *parser, CalcError *err);

void freeCSTNode(CSTNode *node) {
    TRACE_IN();
    if (!node) return;
    for (int i = 0; i < node->arity; i++) {
        freeCSTNode(node->children[i]);
    }

    free(node->children);
    free(node->raw);
    free(node);
}

CSTNode *parse(LexerNode *tokens, CalcError *err) {
    TRACE_IN();
    assert(tokens);

    Parser parser = {
        .tokens = tokens,
        .index  = 0,
    };

    CSTNode *root = parseExpr(&parser, 0, err);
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

static CSTNode *parseExpr(Parser *parser, int minPriority, CalcError *err) {
    TRACE_IN();
    CSTNode *acc = parseUnary(parser, err);
    if (!acc) return NULL;

    for (;;) {
        LexerNode *opToken = peekToken(parser);
        if (opToken->type != TK_OPERATOR) break;

        const OpDef *def = opsFind(opToken->raw, OP_FIXITY_INFIX);
        if (!def || def->priority < minPriority) break;
        assert(def->arity == 2);

        consumeToken(parser);

        // a left-associative operator requires a strictly tighter right side,
        // a right-associative one allows the same priority.
        int         nextMin = def->assoc == OP_ASSOC_LEFT ? def->priority + 1 : def->priority;
        CSTNode    *rhs     = parseExpr(parser, nextMin, err);
        if (!rhs) {
            freeCSTNode(acc);
            return NULL;
        }

        CSTNode *node = newCSTNode(opToken, def, def->arity, err);
        if (!node) {
            freeCSTNode(acc);
            freeCSTNode(rhs);
            return NULL;
        }

        node->children[0] = acc;
        node->children[1] = rhs;
        acc = node;
    }

    return acc;
}

static CSTNode *parseUnary(Parser *parser, CalcError *err) {
    TRACE_IN();
    LexerNode *token = peekToken(parser);
    if (token->type != TK_OPERATOR) {
        return parsePrimary(parser, err);
    }

    const OpDef *def = opsFind(token->raw, OP_FIXITY_PREFIX);
    if (!def) {
        return parsePrimary(parser, err);
    }
    assert(def->arity == 1);

    consumeToken(parser);

    CSTNode *operand = parseExpr(parser, def->priority, err);
    if (!operand) return NULL;

    CSTNode *node = newCSTNode(token, def, def->arity, err);
    if (!node) {
        freeCSTNode(operand);
        return NULL;
    }

    node->children[0] = operand;
    return node;
}

static CSTNode *parsePrimary(Parser *parser, CalcError *err) {
    TRACE_IN();
    LexerNode *token = peekToken(parser);

    if (token->type == TK_NUMBER) {
        CSTNode *node = newCSTNode(token, NULL, 0, err);
        if (!node) {
            return NULL;
        }

        consumeToken(parser);
        return node;
    } else if (token->type == TK_LBRACKET) {
        consumeToken(parser);

        CSTNode *exprNode = parseExpr(parser, 0, err);
        if (!exprNode) {
            return NULL;
        }

        if (peekToken(parser)->type != TK_RBRACKET) {
            setError(err, ERR_SYNTAX, peekToken(parser)->pos);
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
