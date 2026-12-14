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

CalcNum *evaluate(const ASTNode *curr, CalcError *err) {
    assert(curr);

    switch (curr->kind) {
    case AST_KIND_NUMBER:
        return calcNumClone(curr->payload.number.num, err);

    case AST_KIND_OPERATOR: {
        int arity = curr->payload.op.arity;

        CalcNum **nums = malloc((size_t)arity * sizeof(CalcNum *));
        if (!nums) {
            setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
            return NULL;
        }

        for (int i = 0; i < arity; i++) {
            nums[i] = evaluate(curr->payload.op.children[i], err);
            if (!nums[i]) {
                for (int j = 0; j < i; j++) {
                    calcNumFree(nums[j]);
                }
                free(nums);
                return NULL;
            }
        }

        CalcNum *res = curr->payload.op.fn(nums, arity, err);
        if (!res && err) {
            setError(err, err->kind, curr->pos);
        }

        for (int i = 0; i < arity; i++) {
            calcNumFree(nums[i]);
        }
        free(nums);
        return res;
    }
    }

    return NULL;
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
