#include <assert.h>
#include <stdlib.h>

#include <util/error.h>
#include <util/tree.h>
#include <num/calcnum.h>
#include <calc/parser.h>
#include <calc/ast.h>

static Tree *newAtomTree(CalcNum *num, int pos, CalcError *err) {
    ASTData *data = malloc(sizeof(ASTData));
    if (!data) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        return NULL;
    }

    data->num = num;
    data->op  = NULL;
    data->pos = pos;

    Tree *tree = treeCreate(data, 0, err);
    if (!tree) {
        free(data);
        return NULL;
    }

    return tree;
}

static Tree *newOpTree(OpFn fn, int arity, int pos, CalcError *err) {
    assert(arity > 0);

    ASTData *data = malloc(sizeof(ASTData));
    if (!data) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        return NULL;
    }

    data->num = NULL;
    data->op  = fn;
    data->pos = pos;

    Tree *tree = treeCreate(data, arity, err);
    if (!tree) {
        free(data);
        return NULL;
    }

    return tree;
}

static void freeASTData(void *payload) {
    ASTData *data = payload;
    calcNumFree(data->num);
    free(data);
}

void freeAST(Tree *tree) {
    treeDestroy(tree, freeASTData);
}

Tree *buildAST(const Tree *cst, CalcError *err) {
    assert(cst);

    CSTData *data  = treePayload(cst);
    int      arity = treeArity(cst);
    int      pos   = data->pos;

    if (arity == 0) {
        CalcNum *num = parseFromStr(data->raw, err);
        if (!num) {
            setError(err, err->kind, pos);
            return NULL;
        }

        Tree *node = newAtomTree(num, pos, err);
        if (!node) {
            calcNumFree(num);
            setError(err, ERR_SYNTAX, pos);
            return NULL;
        }

        return node;
    }

    assert(data->op);
    Tree *node = newOpTree(data->op->fn, arity, pos, err);
    if (!node) {
        return NULL;
    }

    for (int i = 0; i < arity; i++) {
        Tree *child = buildAST(treeChild(cst, i), err);
        if (!child) {
            freeAST(node);
            return NULL;
        }
        treeSetChild(node, i, child);
    }

    return node;
}

CalcNum *evaluate(const Tree *curr, CalcError *err) {
    assert(curr);

    ASTData *data  = treePayload(curr);
    int      arity = treeArity(curr);

    if (arity == 0) {
        return calcNumClone(data->num, err);
    }

    CalcNum **nums = malloc((size_t)arity * sizeof(CalcNum *));
    if (!nums) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        return NULL;
    }

    for (int i = 0; i < arity; i++) {
        nums[i] = evaluate(treeChild(curr, i), err);
        if (!nums[i]) {
            for (int j = 0; j < i; j++) {
                calcNumFree(nums[j]);
            }
            free(nums);
            return NULL;
        }
    }

    CalcNum *res = data->op(nums, arity, err);
    if (!res) {
        setError(err, err->kind, data->pos);
    }

    for (int i = 0; i < arity; i++) {
        calcNumFree(nums[i]);
    }
    free(nums);
    return res;
}
