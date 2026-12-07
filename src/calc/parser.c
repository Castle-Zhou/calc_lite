#include <assert.h>
#include <stdlib.h>
#include <string.h>

#include <util/error.h>
#include <util/str.h>
#include <util/tree.h>
#include <calc/lexer.h>
#include <calc/ops.h>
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
static Tree *parseExpr(Parser *parser, int minPriority, CalcError *err);
static Tree *parseUnary(Parser *parser, CalcError *err);
static Tree *parsePrimary(Parser *parser, CalcError *err);

static Tree *newCSTTree(const LexerNode *token, const OpDef *op, int arity, CalcError *err) {
    CSTData *data = malloc(sizeof(CSTData));
    if (!data) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        return NULL;
    }

    data->raw = NULL;
    data->op = op;
    data->pos = token->pos;
    if (!op) {
        data->raw = strSliceDup(token->raw, token->raw + strlen(token->raw));
        if (!data->raw) {
            free(data);
            setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
            return NULL;
        }
    }

    Tree *tree = treeCreate(data, arity, err);
    if (!tree) {
        free(data->raw);
        free(data);
        return NULL;
    }

    return tree;
}

static void freeCSTData(void *payload) {
    CSTData *data = payload;
    free(data->raw);
    free(data);
}

void freeCST(Tree *tree) {
    treeDestroy(tree, freeCSTData);
}

Tree *parse(LexerNode *tokens, CalcError *err) {
    assert(tokens);

    Parser parser = {
        .tokens = tokens,
        .index  = 0,
    };

    Tree *root = parseExpr(&parser, 0, err);
    if (!root) {
        return NULL;
    }

    if (peekToken(&parser)->type != TK_NULL) {
        setError(err, ERR_SYNTAX, peekToken(&parser)->pos);
        freeCST(root);
        return NULL;
    }

    return root;
}

static Tree *parseExpr(Parser *parser, int minPriority, CalcError *err) {
    Tree *acc = parseUnary(parser, err);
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
        Tree       *rhs     = parseExpr(parser, nextMin, err);
        if (!rhs) {
            freeCST(acc);
            return NULL;
        }

        Tree *node = newCSTTree(opToken, def, def->arity, err);
        if (!node) {
            freeCST(acc);
            freeCST(rhs);
            return NULL;
        }

        treeSetChild(node, 0, acc);
        treeSetChild(node, 1, rhs);
        acc = node;
    }

    return acc;
}

static Tree *parseUnary(Parser *parser, CalcError *err) {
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

    Tree *operand = parseExpr(parser, def->priority, err);
    if (!operand) return NULL;

    Tree *node = newCSTTree(token, def, def->arity, err);
    if (!node) {
        freeCST(operand);
        return NULL;
    }

    treeSetChild(node, 0, operand);
    return node;
}

static Tree *parsePrimary(Parser *parser, CalcError *err) {
    LexerNode *token = peekToken(parser);

    if (token->type == TK_NUMBER) {
        Tree *node = newCSTTree(token, NULL, 0, err);
        if (!node) {
            return NULL;
        }

        consumeToken(parser);
        return node;
    } else if (token->type == TK_LBRACKET) {
        consumeToken(parser);

        Tree *exprNode = parseExpr(parser, 0, err);
        if (!exprNode) {
            return NULL;
        }

        if (peekToken(parser)->type != TK_RBRACKET) {
            setError(err, ERR_SYNTAX, peekToken(parser)->pos);
            freeCST(exprNode);
            return NULL;
        }

        // bracket ends here, take off the brackets.
        consumeToken(parser);
        return exprNode;
    }

    setError(err, ERR_SYNTAX, token->pos);
    return NULL;
}
