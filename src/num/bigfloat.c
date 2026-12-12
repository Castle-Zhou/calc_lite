#include <assert.h>
#include <stdint.h>
#include <stdlib.h>

#include <util/error.h>
#include <num/bigint.h>
#include <num/bigfloat.h>

static int validatePrec(uint32_t prec, CalcError *err) {
    if (prec < BIGFLOAT_MIN_PREC) {
        setError(err, ERR_UNDEFINED, ERR_POS_UNKNOWN);
        return 0;
    }
    if (prec > BIGFLOAT_MAX_PREC) {
        setError(err, ERR_OVERFLOW, ERR_POS_UNKNOWN);
        return 0;
    }
    return 1;
}

static CompareResult reverseCmpRes(CompareResult res) {
    switch (res) {
    case CMP_LT: return CMP_GT;
    case CMP_GT: return CMP_LT;
    default:     return CMP_EQ;
    }
}

// Round x in place to prec significant bits. x->mantissa is non-negative and
// x->prec is not used as the source precision: the bit length of the mantissa
// is the source of truth.
static int roundInPlace(BigFloat *x, uint32_t prec, RoundDirection dir, CalcError *err) {
    assert(x && x->mantissa);

    if (bigIntIsZero(x->mantissa)) {
        x->sign = 0;
        x->prec = prec;
        x->exp = 0;
        return 1;
    }

    assert(x->sign != 0);
    size_t bits = bigIntBitLen(x->mantissa);
    assert(bits > 0);

    if (bits > prec) {
        size_t shift   = bits - prec;
        int    roundBit = bigIntTestBit(x->mantissa, shift - 1);
        int    sticky   = bigIntTestAnyBitBelow(x->mantissa, shift - 1);
        int    increment = 0;

        switch (dir) {
        case RD_NEAREST_EVEN:
            increment = roundBit && (sticky || bigIntTestBit(x->mantissa, shift));
            break;
        case RD_TOWARD_ZERO:
            increment = 0;
            break;
        case RD_DOWN:
            increment = x->sign < 0 && (roundBit || sticky);
            break;
        case RD_UP:
            increment = x->sign > 0 && (roundBit || sticky);
            break;
        default:
            assert(0);
        }

        if (x->exp > INT64_MAX - (int64_t)shift) {
            setError(err, ERR_OVERFLOW, ERR_POS_UNKNOWN);
            return 0;
        }

        BigInt *q = bigIntShiftRight(x->mantissa, shift, err);
        if (!q) return 0;

        if (increment) {
            BigInt *one = bigIntFromU32(1, err);
            BigInt *t   = one ? bigIntAdd(q, one, err) : NULL;
            freeBigInt(one);
            freeBigInt(q);
            if (!t) return 0;
            q = t;
        }

        freeBigInt(x->mantissa);
        x->mantissa = q;
        x->exp += (int64_t)shift;

        if (bigIntBitLen(x->mantissa) > prec) {
            if (x->exp == INT64_MAX) {
                setError(err, ERR_OVERFLOW, ERR_POS_UNKNOWN);
                return 0;
            }

            BigInt *t = bigIntShiftRight(x->mantissa, 1, err);
            if (!t) return 0;
            freeBigInt(x->mantissa);
            x->mantissa = t;
            x->exp += 1;
        }

        if (bigIntIsZero(x->mantissa)) {
            x->sign = 0;
            x->exp = 0;
        }

        x->prec = prec;
        return 1;
    }

    if (bits < prec) {
        size_t shift = prec - bits;

        if (x->exp < INT64_MIN + (int64_t)shift) {
            setError(err, ERR_OVERFLOW, ERR_POS_UNKNOWN);
            return 0;
        }

        BigInt *t = bigIntShiftLeft(x->mantissa, shift, err);
        if (!t) return 0;

        freeBigInt(x->mantissa);
        x->mantissa = t;
        x->exp -= (int64_t)shift;
        x->prec = prec;
        return 1;
    }

    x->prec = prec;
    return 1;
}

// Take ownership of mantissa, also when construction fails.
static BigFloat *newBigFloat(BigInt *mantissa, int sign, int64_t exp, uint32_t prec,
                           RoundDirection dir, CalcError *err) {
    BigFloat *res = malloc(sizeof(BigFloat));
    if (!res) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        freeBigInt(mantissa);
        return NULL;
    }

    res->sign     = sign;
    res->prec     = prec;
    res->exp      = exp;
    res->mantissa = mantissa;

    if (!roundInPlace(res, prec, dir, err)) {
        freeBigFloat(res);
        return NULL;
    }

    return res;
}

BigFloat *bigFloatFromI32(int32_t x, uint32_t prec, CalcError *err) {
    if (!validatePrec(prec, err)) return NULL;

    BigInt *mantissa = bigIntFromI32(x, err);
    if (!mantissa) return NULL;

    int sign = mantissa->sign;
    if (sign) mantissa->sign = 1;

    return newBigFloat(mantissa, sign, 0, prec, RD_NEAREST_EVEN, err);
}

BigFloat *bigFloatFromBigInt(const BigInt *x, uint32_t prec, CalcError *err) {
    assert(x);
    if (!validatePrec(prec, err)) return NULL;

    BigInt *mantissa = bigIntAbs(x, err);
    if (!mantissa) return NULL;

    return newBigFloat(mantissa, x->sign, 0, prec, RD_NEAREST_EVEN, err);
}

BigFloat *cloneBigFloat(const BigFloat *x, CalcError *err) {
    assert(x);

    BigFloat *res = malloc(sizeof(BigFloat));
    if (!res) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        return NULL;
    }

    res->sign     = x->sign;
    res->prec     = x->prec;
    res->exp      = x->exp;
    res->mantissa = bigIntAbs(x->mantissa, err);
    if (!res->mantissa) {
        free(res);
        return NULL;
    }

    return res;
}

void freeBigFloat(BigFloat *x) {
    if (!x) return;
    freeBigInt(x->mantissa);
    free(x);
}

int bigFloatIsZero(const BigFloat *x) {
    assert(x);
    return x->sign == 0;
}

BigFloat *bigFloatNeg(const BigFloat *x, CalcError *err) {
    assert(x);

    BigFloat *res = cloneBigFloat(x, err);
    if (!res) return NULL;

    res->sign = -res->sign;
    return res;
}

BigFloat *bigFloatAbs(const BigFloat *x, CalcError *err) {
    assert(x);

    BigFloat *res = cloneBigFloat(x, err);
    if (!res) return NULL;

    res->sign = res->sign ? 1 : 0;
    return res;
}

BigFloat *bigFloatRound(const BigFloat *x, uint32_t prec, RoundDirection dir,
                        CalcError *err) {
    assert(x);
    if (!validatePrec(prec, err)) return NULL;

    BigFloat *res = cloneBigFloat(x, err);
    if (!res) return NULL;

    if (!roundInPlace(res, prec, dir, err)) {
        freeBigFloat(res);
        return NULL;
    }

    return res;
}

static CompareResult bigFloatAbsCmp(const BigFloat *l, const BigFloat *r,
                                      CalcError *err) {
    // Both values are non-zero. The top exponent of m * 2^exp is
    // (bit length of m) - 1 + exp; since m has exactly prec bits, comparing
    // prec + exp decides the magnitude unless the ranges overlap.
    int64_t lTop = (int64_t)l->prec + l->exp;
    int64_t rTop = (int64_t)r->prec + r->exp;
    if (lTop != rTop) {
        return lTop < rTop ? CMP_LT : CMP_GT;
    }

    if (l->exp == r->exp) {
        return bigIntCmp(l->mantissa, r->mantissa);
    }

    BigInt       *shifted;
    CompareResult res;

    // Move the value with the larger exponent down to the smaller exponent by
    // shifting its mantissa left; both top exponents are equal, so the shift
    // is bounded by the precision difference.
    if (l->exp > r->exp) {
        shifted = bigIntShiftLeft(l->mantissa, (size_t)(l->exp - r->exp), err);
        if (!shifted) return CMP_EQ;
        res = bigIntCmp(shifted, r->mantissa);
    } else {
        shifted = bigIntShiftLeft(r->mantissa, (size_t)(r->exp - l->exp), err);
        if (!shifted) return CMP_EQ;
        res = bigIntCmp(l->mantissa, shifted);
    }

    freeBigInt(shifted);
    return res;
}

CompareResult bigFloatCmp(const BigFloat *l, const BigFloat *r, CalcError *err) {
    assert(l && r);

    if (l->sign != r->sign) {
        return l->sign < r->sign ? CMP_LT : CMP_GT;
    }
    if (l->sign == 0) {
        return CMP_EQ;
    }

    CompareResult res = bigFloatAbsCmp(l, r, err);
    return l->sign > 0 ? res : reverseCmpRes(res);
}
