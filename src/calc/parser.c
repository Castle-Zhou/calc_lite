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
} Parser;

static LexerNode *peekToken(Parser *parser) {
    return &parser->tokens[parser->index];
}

static void consumeToken(Parser *parser) {
    if (peekToken(parser)->type != TK_NULL) {
        parser->index++;
    }
}

// Precedence climbing over the symbol table in ops.h:
//   expr    := unary (infix expr)*, the infix priority and associativity
//              decide where the right operand stops
//   unary   := prefix expr | primary
//   primary := number | '(' expr ')'
static ASTNode *parseExpr(Parser *parser, int minPriority, CalcError *err);
static ASTNode *parseUnary(Parser *parser, CalcError *err);
static ASTNode *parsePrimary(Parser *parser, CalcError *err);

ASTNode *parse(LexerNode *tokens, CalcError *err) {
    assert(tokens);

    Parser parser = {
        .tokens = tokens,
        .index  = 0,
    };

    ASTNode *root = parseExpr(&parser, 0, err);
    if (!root) {
        return NULL;
    }

    if (peekToken(&parser)->type != TK_NULL) {
        setError(err, ERR_SYNTAX, peekToken(&parser)->pos);
        freeASTNode(root);
        return NULL;
    }

    return root;
}

static ASTNode *parseExpr(Parser *parser, int minPriority, CalcError *err) {
    ASTNode *acc = parseUnary(parser, err);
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
        int      nextMin = def->assoc == OP_ASSOC_LEFT ? def->priority + 1 : def->priority;
        ASTNode *rhs     = parseExpr(parser, nextMin, err);
        if (!rhs) {
            freeASTNode(acc);
            return NULL;
        }

        ASTNode *node = newOperatorNode(def->fn, def->arity, opToken->pos, err);
        if (!node) {
            freeASTNode(acc);
            freeASTNode(rhs);
            return NULL;
        }

        node->as.op.children[0] = acc;
        node->as.op.children[1] = rhs;
        acc = node;
    }

    return acc;
}

static ASTNode *parseUnary(Parser *parser, CalcError *err) {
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

    ASTNode *operand = parseExpr(parser, def->priority, err);
    if (!operand) return NULL;

    ASTNode *node = newOperatorNode(def->fn, def->arity, token->pos, err);
    if (!node) {
        freeASTNode(operand);
        return NULL;
    }

    node->as.op.children[0] = operand;
    return node;
}

static ASTNode *parsePrimary(Parser *parser, CalcError *err) {
    LexerNode *token = peekToken(parser);

    if (token->type == TK_NUMBER) {
        CalcNum *num = parseFromStr(token->raw, err);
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

        consumeToken(parser);
        return node;
    } else if (token->type == TK_LBRACKET) {
        consumeToken(parser);

        ASTNode *exprNode = parseExpr(parser, 0, err);
        if (!exprNode) {
            return NULL;
        }

        if (peekToken(parser)->type != TK_RBRACKET) {
            setError(err, ERR_SYNTAX, peekToken(parser)->pos);
            freeASTNode(exprNode);
            return NULL;
        }

        // bracket ends here, take off the brackets.
        consumeToken(parser);
        return exprNode;
    }

    setError(err, ERR_SYNTAX, token->pos);
    return NULL;
}
