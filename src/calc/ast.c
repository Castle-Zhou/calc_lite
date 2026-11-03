#include <assert.h>
#include <stdlib.h>

#include <util/error.h>
#include <num/calcnum.h>
#include <calc/parser.h>
#include <calc/ast.h>

static ASTNode *newAtomNode(CalcNum *num, int pos, CalcError *err);
static ASTNode *newOpNode(OpFn fn, int arity, int pos, CalcError *err);

static OpFn opFromRaw(const char *raw) {
    if (!raw || raw[1] != '\0') {
        return NULL;
    }
    
    switch (raw[0]) {
    case '+': return opAdd;
    case '-': return opSub;
    case '*': return opMul;
    case '/': return opDiv;
    default:  return NULL;
    }
}

ASTNode *buildAST(CSTNode *cstNode, CalcError *err) {
    assert(cstNode);

    if (cstNode->arity == 0) {
        CalcNum *num = parseFromStr(cstNode->raw, err);
        if (!num) {
            setError(err, err->kind, cstNode->pos);
            return NULL;
        }

        ASTNode *node = newAtomNode(num, cstNode->pos, err);
        if (!node) {
            calcNumFree(num);
            setError(err, ERR_SYNTAX, cstNode->pos);
            return NULL;
        }

        return node;
    } else {
        OpFn fn = opFromRaw(cstNode->raw);
        if (!fn) {
            setError(err, ERR_SYNTAX, cstNode->pos);
            return NULL;
        }

        ASTNode *node = newOpNode(fn, cstNode->arity, cstNode->pos, err);
        if (!node) {
            return NULL;
        }

        for (int i = 0; i < cstNode->arity; i++) {
            node->children[i] = buildAST(cstNode->children[i], err);
            if (!node->children[i]) {
                freeASTNode(node);
                return NULL;
            }
        }

        return node;
    }
}

CalcNum *evaluate(ASTNode *curr, CalcError *err) {
    assert(curr);

    if (curr->arity == 0) {
        return calcNumClone(curr->as.num, err);
    } else {
        CalcNum **nums = malloc(curr->arity * sizeof(CalcNum *));
        if (!nums) {
            setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
            return NULL;
        }

        for (int i = 0; i < curr->arity; i++) {
            nums[i] = evaluate(curr->children[i], err);
            if (!nums[i]) {
                for (int j = 0; j < i; j++) {
                    calcNumFree(nums[j]);
                }
                free(nums);
                return NULL;
            }
        }

        CalcNum *res = curr->as.op(nums, curr->arity, err);
        if (!res) {
            setError(err, err->kind, curr->pos);
        }

        for (int i = 0; i < curr->arity; i++) {
            calcNumFree(nums[i]);
        }
        free(nums);
        return res;
    }
}

static ASTNode *newAtomNode(CalcNum *num, int pos, CalcError *err) {
    ASTNode *n = malloc(sizeof(ASTNode));
    if (!n) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        return NULL;
    }

    n->arity = 0;
    n->as.num = num;
    n->children = NULL;
    n->pos = pos;
    return n;
}

static ASTNode *newOpNode(OpFn fn, int arity, int pos, CalcError *err) {
    assert(arity > 0);

    ASTNode *n = malloc(sizeof(ASTNode));
    if (!n) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        return NULL;
    }

    n->children = calloc(arity, sizeof(ASTNode *));
    if (!n->children) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        free(n);
        return NULL;
    }

    n->arity = arity;
    n->as.op = fn;
    n->pos = pos;
    return n;
}

void freeASTNode(ASTNode *node) {
    if (!node) return;

    for (int i = 0; i < node->arity; i++) {
        freeASTNode(node->children[i]);
    }
    free(node->children);

    if (node->arity == 0) {
        calcNumFree(node->as.num);
    }

    free(node);
}
