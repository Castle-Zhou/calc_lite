#include <assert.h>
#include <stdlib.h>

#include <util/error.h>
#include <num/calcnum.h>
#include <calc/ast.h>
#include <calc/eval.h>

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
