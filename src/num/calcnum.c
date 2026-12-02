#include <stdlib.h>
#include <assert.h>

#include <util/error.h>
#include <num/rational.h>
#include <num/calcnum.h>
#include <util/debug.h>

// an operator needs at least one operand and every operand must be present.
static int checkOperands(CalcNum **nums, int arity, CalcError *err) {
    TRACE_IN();
    if (!nums || arity <= 0) {
        setError(err, ERR_INVALID_ARITY, ERR_POS_UNKNOWN);
        return 0;
    }

    for (int i = 0; i < arity; i++) {
        if (!nums[i]) {
            setError(err, ERR_NO_OPERAND, ERR_POS_NONE);
            return 0;
        }
    }

    return 1;
}

CalcNum *opAdd(CalcNum **nums, int arity, CalcError *err) {
    TRACE_IN();
    TRACE_VALUES("arity=%d", arity);
    if (!checkOperands(nums, arity, err)) return NULL;

    CalcNum *res = calcNumClone(nums[0], err);
    if (!res) return NULL;

    for (int i = 1; i < arity; i++) {
        CalcNum *t = rationalAdd(res, nums[i], err);
        calcNumFree(res);
        if (!t) return NULL;

        res = t;
    }

    return res;
}

CalcNum *opSub(CalcNum **nums, int arity, CalcError *err) {
    TRACE_IN();
    TRACE_VALUES("arity=%d", arity);
    if (!checkOperands(nums, arity, err)) return NULL;

    if (arity == 1) return rationalNeg(nums[0], err);

    CalcNum *res = calcNumClone(nums[0], err);
    if (!res) return NULL;

    for (int i = 1; i < arity; i++) {
        CalcNum *t = rationalSub(res, nums[i], err);
        calcNumFree(res);
        if (!t) return NULL;

        res = t;
    }

    return res;
}

CalcNum *opMul(CalcNum **nums, int arity, CalcError *err) {
    TRACE_IN();
    TRACE_VALUES("arity=%d", arity);
    if (!checkOperands(nums, arity, err)) return NULL;

    CalcNum *res = calcNumClone(nums[0], err);
    if (!res) return NULL;

    for (int i = 1; i < arity; i++) {
        CalcNum *t = rationalMul(res, nums[i], err);
        calcNumFree(res);
        if (!t) return NULL;

        res = t;
    }

    return res;
}

CalcNum *opDiv(CalcNum **nums, int arity, CalcError *err) {
    TRACE_IN();
    TRACE_VALUES("arity=%d", arity);
    if (!checkOperands(nums, arity, err)) return NULL;

    CalcNum *res = NULL;

    if (arity == 1) {
        // 1/x, rationalDiv reports the division by zero.
        CalcNum *one = rationalFromU32(1u, err);
        if (!one) return NULL;

        res = rationalDiv(one, nums[0], err);
        calcNumFree(one);
        return res;
    }

    res = calcNumClone(nums[0], err);
    if (!res) return NULL;

    for (int i = 1; i < arity; i++) {
        CalcNum *t = rationalDiv(res, nums[i], err);
        calcNumFree(res);
        if (!t) return NULL;

        res = t;
    }

    return res;
}

CalcNum *calcNumClone(const CalcNum *num, CalcError *err) {
    TRACE_IN();
    assert(num);
    return cloneRational(num, err);
}

void calcNumFree(CalcNum *num) {
    TRACE_IN();
    freeRational(num);
}

int calcNumIsZero(const CalcNum *num) {
    TRACE_IN();
    assert(num);
    return rationalIsZero(num);
}

CalcNum *parseFromStr(const char *s, CalcError *err) {
    TRACE_IN();
    return rationalFromStr(s, err);
}

char *format(const CalcNum *num, CalcError *err) {
    TRACE_IN();
    assert(num);
    return rationalToStr(num, err);
}
