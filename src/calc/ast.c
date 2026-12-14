#include <assert.h>
#include <stdlib.h>

#include <util/error.h>
#include <num/calcnum.h>
#include <calc/ast.h>

ASTNode *newNumberNode(CalcNum *num, int pos, CalcError *err) {
    assert(num);

    ASTNode *node = malloc(sizeof(ASTNode));
    if (!node) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        return NULL;
    }

    node->kind = AST_KIND_NUMBER;
    node->pos = pos;
    node->payload.number.num = num;
    return node;
}

ASTNode *newOpNode(OpFn fn, int arity, int pos, CalcError *err) {
    assert(fn);
    assert(arity > 0);

    ASTNode *node = malloc(sizeof(ASTNode));
    if (!node) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        return NULL;
    }

    ASTNode **children = calloc((size_t)arity, sizeof(ASTNode *));
    if (!children) {
        free(node);
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        return NULL;
    }

    node->kind = AST_KIND_OPERATOR;
    node->pos = pos;
    node->payload.op.fn = fn;
    node->payload.op.arity = arity;
    node->payload.op.children = children;
    return node;
}

void freeASTNode(ASTNode *node) {
    if (!node) return;

    switch (node->kind) {
    case AST_KIND_NUMBER:
        calcNumFree(node->payload.number.num);
        break;

    case AST_KIND_OPERATOR:
        for (int i = 0; i < node->payload.op.arity; i++) {
            freeASTNode(node->payload.op.children[i]);
        }
        free(node->payload.op.children);
        break;
    }

    free(node);
}
