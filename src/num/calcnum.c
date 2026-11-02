#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <util/error.h>
#include <num/calcnum.h>

CalcNum *opAdd(CalcNum **nums, int arity, CalcError *err) {
    assert(nums && arity > 0);

    CalcNum *res = malloc(sizeof(CalcNum));
    if (!res) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        return NULL;
    }

    *res = 0;
    for (int i = 0; i < arity; i++) {
        *res += *nums[i];
    }
    return res;
}

CalcNum *opSub(CalcNum **nums, int arity, CalcError *err) {
    assert(nums && arity > 0);

    CalcNum *res = malloc(sizeof(CalcNum));
    if (!res) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        return NULL;
    }

    if (arity == 1) {
        *res = -*nums[0];
        return res;
    }

    *res = *nums[0];
    for (int i = 1; i < arity; i++) {
        *res -= *nums[i];
    }

    return res;
}

CalcNum *opMul(CalcNum **nums, int arity, CalcError *err) {
    assert(nums && arity > 0);

    CalcNum *res = malloc(sizeof(CalcNum));
    if (!res) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        return NULL;
    }

    *res = 1;
    for (int i = 0; i < arity; i++) {
        *res *= *nums[i];
    }
    return res;
}

CalcNum *opDiv(CalcNum **nums, int arity, CalcError *err) {
    assert(nums && arity > 0);

    CalcNum *res = malloc(sizeof(CalcNum));
    if (!res) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        return NULL;
    }

    if (arity == 1) {
        if (isZero(nums[0])) {
            setError(err, ERR_DIV_BY_ZERO, ERR_POS_UNKNOWN);
            goto fail;
        }
        
        *res = 1.0 / *nums[0];
        return res;
    }

    *res = *nums[0];
    for (int i = 1; i < arity; i++) {
        if (isZero(nums[i])) {
            setError(err, ERR_DIV_BY_ZERO, ERR_POS_UNKNOWN);
            goto fail;
        }

        *res /= *nums[i];
    }

    return res;

fail:
    free(res);
    return NULL;
}

CalcNum *clone(CalcNum *num, CalcError *err) {
    assert(num);

    CalcNum *res = malloc(sizeof(CalcNum));
    if (!res) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        return NULL;
    }

    *res = *num;
    return res;
}

int isZero(const CalcNum *num) {
    assert(num);

    return fabs(*num) < 1e-12;
}

CalcNum *parseFromStr(const char *s, CalcError *err) {
    CalcNum *num = malloc(sizeof(CalcNum));
    if (!num) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        return NULL;
    }

    char *end = NULL;
    *num = strtod(s, &end);
    if (end == s || *end != '\0') {
        free(num);
        setError(err, ERR_SYNTAX, ERR_POS_UNKNOWN);
        return NULL;
    }

    return num;
}

char *format(CalcNum *num, CalcError *err) {
    assert(num);

    char buf[128];
    snprintf(buf, sizeof(buf), "%.15g", *num);

    int n = strlen(buf);
    char *s = malloc(n + 1);
    if (!s) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        return NULL;
    }

    memcpy(s, buf, n + 1);
    return s;
}
