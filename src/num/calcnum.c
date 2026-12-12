#include <assert.h>
#include <stdlib.h>
#include <string.h>

#include <util/error.h>
#include <num/rational.h>
#include <num/bigfloat.h>
#include <num/calcnum.h>

#define CALC_POW_MAX_BITS 1000000u

typedef Rational *(*RationalOp)(const Rational *, const Rational *,
                                CalcError *);
typedef BigFloat *(*FloatOp)(const BigFloat *, const BigFloat *, CalcError *);

/** Validate an operator operand list. */
static int checkOperands(CalcNum **nums, int arity, CalcError *err);
/** Largest float precision among the operands; 0 when all are rational. */
static uint32_t maxFloatPrec(CalcNum **nums, int arity);
/** Convert one operand to the common float precision. */
static BigFloat *toFloat(const CalcNum *num, uint32_t prec, CalcError *err);
/** Fold exact rational operands left to right. */
static CalcNum *foldRational(CalcNum **nums, int arity, RationalOp op,
                             CalcError *err);
/** Promote and fold operands at a common float precision. */
static CalcNum *foldFloat(CalcNum **nums, int arity, uint32_t prec, FloatOp op,
                          CalcError *err);
/** Negate one value. */
static CalcNum *negateNum(const CalcNum *num, CalcError *err);
/** Compute 1/x for one value. */
static CalcNum *reciprocalNum(const CalcNum *num, CalcError *err);
/** Convert a non-negative integer exponent to uint32_t. */
static int exponentToU32(const BigInt *exp, uint32_t *out, CalcError *err);
/** Raise a rational to an integer power. */
static CalcNum *powRationalNum(const Rational *base, const BigInt *exp,
                               CalcError *err);
/** Raise a float to an integer power. */
static CalcNum *powFloatNum(const BigFloat *base, const BigInt *exp,
                            CalcError *err);
/** Find an exact integer n-th root; returns 1, 0, or -1 on error. */
static int perfectRoot(const BigInt *x, uint32_t n, BigInt **out,
                       CalcError *err);
/** Raise a rational to a rational power when it stays rational. */
static CalcNum *powRationalFraction(const Rational *base, const BigInt *m,
                                    const BigInt *nBig, CalcError *err);
/** Add guard bits to a target precision for root iteration. */
static uint32_t rootWorkPrec(uint32_t target);
/** Raise a float to a signed integer exponent. */
static BigFloat *floatPowInteger(const BigFloat *base, const BigInt *m,
                                 CalcError *err);
/** Approximate a rational raised to a rational power. */
static CalcNum *powRationalApprox(const Rational *base, const BigInt *m,
                                  const BigInt *nBig, CalcError *err);
/** Approximate a float raised to a rational power. */
static CalcNum *powFloatFraction(const BigFloat *base, const BigInt *m,
                                 const BigInt *nBig, CalcError *err);

// an operator needs at least one operand and every operand must be present.
static int checkOperands(CalcNum **nums, int arity, CalcError *err) {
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

static uint32_t maxFloatPrec(CalcNum **nums, int arity) {
    uint32_t prec = 0;

    for (int i = 0; i < arity; i++) {
        if (nums[i]->kind == CALC_NUM_FLOAT && nums[i]->as.flt->prec > prec) {
            prec = nums[i]->as.flt->prec;
        }
    }

    return prec;
}

// Convert an operand to float at the common precision. Rationals are converted
// once; floats are only rounded to the target precision.
static BigFloat *toFloat(const CalcNum *num, uint32_t prec, CalcError *err) {
    assert(num);

    if (num->kind == CALC_NUM_FLOAT) {
        return bigFloatRound(num->as.flt, prec, RD_NEAREST_EVEN, err);
    }

    return bigFloatFromRational(num->as.rational, prec, err);
}

CalcNum *calcNumFromRational(Rational *value, CalcError *err) {
    assert(value);

    CalcNum *res = malloc(sizeof(CalcNum));
    if (!res) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        freeRational(value);
        return NULL;
    }

    res->kind = CALC_NUM_RATIONAL;
    res->as.rational = value;
    return res;
}

CalcNum *calcNumFromFloat(BigFloat *value, CalcError *err) {
    assert(value);

    CalcNum *res = malloc(sizeof(CalcNum));
    if (!res) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        freeBigFloat(value);
        return NULL;
    }

    res->kind = CALC_NUM_FLOAT;
    res->as.flt = value;
    return res;
}

CalcNum *calcNumClone(const CalcNum *num, CalcError *err) {
    assert(num);

    CalcNum *res = malloc(sizeof(CalcNum));
    if (!res) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        return NULL;
    }

    res->kind = num->kind;
    if (num->kind == CALC_NUM_RATIONAL) {
        res->as.rational = cloneRational(num->as.rational, err);
        if (!res->as.rational) {
            free(res);
            return NULL;
        }
    } else {
        res->as.flt = cloneBigFloat(num->as.flt, err);
        if (!res->as.flt) {
            free(res);
            return NULL;
        }
    }

    return res;
}

void calcNumFree(CalcNum *num) {
    if (!num) return;

    if (num->kind == CALC_NUM_RATIONAL) {
        freeRational(num->as.rational);
    } else {
        freeBigFloat(num->as.flt);
    }

    free(num);
}

int calcNumIsZero(const CalcNum *num) {
    assert(num);

    if (num->kind == CALC_NUM_RATIONAL) {
        return rationalIsZero(num->as.rational);
    }
    return bigFloatIsZero(num->as.flt);
}

CalcNum *parseFromStr(const char *s, CalcError *err) {
    Rational *value = rationalFromStr(s, err);
    if (!value) return NULL;

    return calcNumFromRational(value, err);
}

CalcNum *parseFloatFromStr(const char *s, uint32_t prec, CalcError *err) {
    BigFloat *value = bigFloatFromStr(s, prec, err);
    if (!value) return NULL;

    return calcNumFromFloat(value, err);
}

static CalcNum *foldRational(CalcNum **nums, int arity, RationalOp op,
                             CalcError *err) {
    Rational *acc = cloneRational(nums[0]->as.rational, err);
    if (!acc) return NULL;

    for (int i = 1; i < arity; i++) {
        Rational *t = op(acc, nums[i]->as.rational, err);
        freeRational(acc);
        if (!t) return NULL;
        acc = t;
    }

    return calcNumFromRational(acc, err);
}

static CalcNum *foldFloat(CalcNum **nums, int arity, uint32_t prec, FloatOp op,
                          CalcError *err) {
    BigFloat *acc = toFloat(nums[0], prec, err);
    if (!acc) return NULL;

    for (int i = 1; i < arity; i++) {
        BigFloat *rhs = toFloat(nums[i], prec, err);
        BigFloat *t   = rhs ? op(acc, rhs, err) : NULL;
        freeBigFloat(rhs);
        freeBigFloat(acc);
        if (!t) return NULL;
        acc = t;
    }

    return calcNumFromFloat(acc, err);
}

CalcNum *opAdd(CalcNum **nums, int arity, CalcError *err) {
    if (!checkOperands(nums, arity, err)) return NULL;

    uint32_t prec = maxFloatPrec(nums, arity);
    if (prec == 0) {
        return foldRational(nums, arity, rationalAdd, err);
    }
    return foldFloat(nums, arity, prec, bigFloatAdd, err);
}

static CalcNum *negateNum(const CalcNum *num, CalcError *err) {
    if (num->kind == CALC_NUM_RATIONAL) {
        Rational *res = rationalNeg(num->as.rational, err);
        return res ? calcNumFromRational(res, err) : NULL;
    }

    BigFloat *res = bigFloatNeg(num->as.flt, err);
    return res ? calcNumFromFloat(res, err) : NULL;
}

CalcNum *opSub(CalcNum **nums, int arity, CalcError *err) {
    if (!checkOperands(nums, arity, err)) return NULL;

    if (arity == 1) return negateNum(nums[0], err);

    uint32_t prec = maxFloatPrec(nums, arity);
    if (prec == 0) {
        return foldRational(nums, arity, rationalSub, err);
    }
    return foldFloat(nums, arity, prec, bigFloatSub, err);
}

CalcNum *opMul(CalcNum **nums, int arity, CalcError *err) {
    if (!checkOperands(nums, arity, err)) return NULL;

    uint32_t prec = maxFloatPrec(nums, arity);
    if (prec == 0) {
        return foldRational(nums, arity, rationalMul, err);
    }
    return foldFloat(nums, arity, prec, bigFloatMul, err);
}

static CalcNum *reciprocalNum(const CalcNum *num, CalcError *err) {
    if (num->kind == CALC_NUM_RATIONAL) {
        Rational *one = rationalFromU32(1u, err);
        Rational *res = one ? rationalDiv(one, num->as.rational, err) : NULL;
        freeRational(one);
        return res ? calcNumFromRational(res, err) : NULL;
    }

    uint32_t  prec = num->as.flt->prec;
    BigFloat *one  = bigFloatFromI32(1, prec, err);
    BigFloat *res  = one ? bigFloatDiv(one, num->as.flt, err) : NULL;
    freeBigFloat(one);
    return res ? calcNumFromFloat(res, err) : NULL;
}

CalcNum *opDiv(CalcNum **nums, int arity, CalcError *err) {
    if (!checkOperands(nums, arity, err)) return NULL;

    if (arity == 1) return reciprocalNum(nums[0], err);

    uint32_t prec = maxFloatPrec(nums, arity);
    if (prec == 0) {
        return foldRational(nums, arity, rationalDiv, err);
    }
    return foldFloat(nums, arity, prec, bigFloatDiv, err);
}

static int exponentToU32(const BigInt *exp, uint32_t *out, CalcError *err) {
    BigInt *abs = bigIntAbs(exp, err);
    if (!abs) return 0;

    int ok = bigIntToU32(abs, out);
    freeBigInt(abs);
    if (!ok) {
        setError(err, ERR_OVERFLOW, ERR_POS_UNKNOWN);
        return 0;
    }
    return 1;
}

static CalcNum *powRationalNum(const Rational *base, const BigInt *exp,
                               CalcError *err) {
    if (bigIntIsZero(base->p)) {
        if (bigIntIsZero(exp)) {
            setError(err, ERR_UNDEFINED, ERR_POS_UNKNOWN);
            return NULL;
        }
        if (exp->sign < 0) {
            setError(err, ERR_DIV_BY_ZERO, ERR_POS_UNKNOWN);
            return NULL;
        }

        Rational *zero = rationalFromU32(0u, err);
        return zero ? calcNumFromRational(zero, err) : NULL;
    }

    if (bigIntIsZero(exp)) {
        Rational *one = rationalFromU32(1u, err);
        return one ? calcNumFromRational(one, err) : NULL;
    }

    uint32_t n;
    if (!exponentToU32(exp, &n, err)) return NULL;

    BigInt *pPow = bigIntPowU32(base->p, n, CALC_POW_MAX_BITS, err);
    if (!pPow) return NULL;

    BigInt *qPow = NULL;
    if (base->q) {
        qPow = bigIntPowU32(base->q, n, CALC_POW_MAX_BITS, err);
        if (!qPow) {
            freeBigInt(pPow);
            return NULL;
        }
    }

    Rational *pos = rationalFrom(pPow, qPow, err);
    freeBigInt(pPow);
    freeBigInt(qPow);
    if (!pos) return NULL;

    if (exp->sign > 0) return calcNumFromRational(pos, err);

    Rational *one = rationalFromU32(1u, err);
    Rational *inv = one ? rationalDiv(one, pos, err) : NULL;
    freeRational(one);
    freeRational(pos);
    return inv ? calcNumFromRational(inv, err) : NULL;
}

static CalcNum *powFloatNum(const BigFloat *base, const BigInt *exp,
                            CalcError *err) {
    if (bigFloatIsZero(base)) {
        if (bigIntIsZero(exp)) {
            setError(err, ERR_UNDEFINED, ERR_POS_UNKNOWN);
            return NULL;
        }
        if (exp->sign < 0) {
            setError(err, ERR_DIV_BY_ZERO, ERR_POS_UNKNOWN);
            return NULL;
        }

        BigFloat *zero = bigFloatFromI32(0, base->prec, err);
        return zero ? calcNumFromFloat(zero, err) : NULL;
    }

    if (bigIntIsZero(exp)) {
        BigFloat *one = bigFloatFromI32(1, base->prec, err);
        return one ? calcNumFromFloat(one, err) : NULL;
    }

    uint32_t n;
    if (!exponentToU32(exp, &n, err)) return NULL;

    BigFloat *result = bigFloatFromI32(1, base->prec, err);
    BigFloat *factor = cloneBigFloat(base, err);
    if (!result || !factor) {
        freeBigFloat(result);
        freeBigFloat(factor);
        return NULL;
    }

    uint32_t e = n;
    while (e) {
        if (e & 1u) {
            BigFloat *t = bigFloatMul(result, factor, err);
            freeBigFloat(result);
            if (!t) {
                freeBigFloat(factor);
                return NULL;
            }
            result = t;
        }

        e >>= 1;
        if (!e) break;

        BigFloat *t = bigFloatMul(factor, factor, err);
        freeBigFloat(factor);
        if (!t) {
            freeBigFloat(result);
            return NULL;
        }
        factor = t;
    }
    freeBigFloat(factor);

    if (exp->sign > 0) return calcNumFromFloat(result, err);

    BigFloat *one = bigFloatFromI32(1, base->prec, err);
    BigFloat *inv = one ? bigFloatDiv(one, result, err) : NULL;
    freeBigFloat(one);
    freeBigFloat(result);
    return inv ? calcNumFromFloat(inv, err) : NULL;
}

static int perfectRoot(const BigInt *x, uint32_t n, BigInt **out,
                       CalcError *err) {
    BigInt *root = bigIntRootFloor(x, n, err);
    if (!root) return -1;

    BigInt *pow = bigIntPowU32(root, n, SIZE_MAX, err);
    if (!pow) {
        freeBigInt(root);
        return -1;
    }

    int exact = bigIntCmp(pow, x) == CMP_EQ;
    freeBigInt(pow);
    if (!exact) {
        freeBigInt(root);
        return 0;
    }

    *out = root;
    return 1;
}

static uint32_t rootWorkPrec(uint32_t target) {
    uint32_t work = target + 64u;
    if (work < target || work > BIGFLOAT_MAX_PREC) work = BIGFLOAT_MAX_PREC;
    return work;
}

static BigFloat *floatPowInteger(const BigFloat *base, const BigInt *m,
                                 CalcError *err) {
    if (bigIntIsZero(m)) {
        return bigFloatFromI32(1, base->prec, err);
    }

    BigInt *abs = bigIntAbs(m, err);
    if (!abs) return NULL;

    uint32_t n;
    int      fits = bigIntToU32(abs, &n);
    freeBigInt(abs);
    if (!fits) {
        setError(err, ERR_OVERFLOW, ERR_POS_UNKNOWN);
        return NULL;
    }

    BigFloat *pow = bigFloatPowU32(base, n, err);
    if (!pow) return NULL;
    if (m->sign > 0) return pow;

    BigFloat *one = bigFloatFromI32(1, base->prec, err);
    BigFloat *inv = one ? bigFloatDiv(one, pow, err) : NULL;
    freeBigFloat(one);
    freeBigFloat(pow);
    return inv;
}

static CalcNum *powRationalApprox(const Rational *base, const BigInt *m,
                                  const BigInt *nBig, CalcError *err) {
    uint32_t n;
    if (!bigIntToU32(nBig, &n)) {
        setError(err, ERR_OVERFLOW, ERR_POS_UNKNOWN);
        return NULL;
    }

    uint32_t target = BIGFLOAT_DEFAULT_PREC;
    uint32_t work   = rootWorkPrec(target);

    BigFloat *baseF = bigFloatFromRational(base, work, err);
    if (!baseF) return NULL;

    BigFloat *power = floatPowInteger(baseF, m, err);
    freeBigFloat(baseF);
    if (!power) return NULL;

    BigFloat *root = bigFloatRoot(power, n, target, err);
    freeBigFloat(power);
    return root ? calcNumFromFloat(root, err) : NULL;
}

static CalcNum *powFloatFraction(const BigFloat *base, const BigInt *m,
                                 const BigInt *nBig, CalcError *err) {
    if (bigFloatIsZero(base)) {
        if (m->sign < 0) {
            setError(err, ERR_DIV_BY_ZERO, ERR_POS_UNKNOWN);
            return NULL;
        }

        BigFloat *zero = bigFloatFromI32(0, base->prec, err);
        return zero ? calcNumFromFloat(zero, err) : NULL;
    }

    uint32_t n;
    if (!bigIntToU32(nBig, &n)) {
        setError(err, ERR_OVERFLOW, ERR_POS_UNKNOWN);
        return NULL;
    }
    if (base->sign < 0 && (n & 1u) == 0) {
        setError(err, ERR_UNDEFINED, ERR_POS_UNKNOWN);
        return NULL;
    }

    uint32_t target = base->prec;
    uint32_t work   = rootWorkPrec(target);

    BigFloat *baseW = bigFloatRound(base, work, RD_NEAREST_EVEN, err);
    if (!baseW) return NULL;

    BigFloat *power = floatPowInteger(baseW, m, err);
    freeBigFloat(baseW);
    if (!power) return NULL;

    BigFloat *root = bigFloatRoot(power, n, target, err);
    freeBigFloat(power);
    return root ? calcNumFromFloat(root, err) : NULL;
}

static CalcNum *powRationalFraction(const Rational *base, const BigInt *m,
                                    const BigInt *nBig, CalcError *err) {
    if (bigIntIsZero(base->p)) {
        if (m->sign < 0) {
            setError(err, ERR_DIV_BY_ZERO, ERR_POS_UNKNOWN);
            return NULL;
        }

        Rational *zero = rationalFromU32(0u, err);
        return zero ? calcNumFromRational(zero, err) : NULL;
    }

    // 1 and -1 are exact for every exponent.
    if (!base->q && bigIntCmpU32(base->p, 1u) == CMP_EQ) {
        Rational *one = rationalFromU32(1u, err);
        return one ? calcNumFromRational(one, err) : NULL;
    }
    if (!base->q && bigIntCmpI32(base->p, -1) == CMP_EQ) {
        if (bigIntIsEven(nBig)) {
            setError(err, ERR_UNDEFINED, ERR_POS_UNKNOWN);
            return NULL;
        }

        Rational *minusOne = rationalFromI32(-1, err);
        if (!minusOne) return NULL;

        CalcNum *res = powRationalNum(minusOne, m, err);
        freeRational(minusOne);
        return res;
    }

    uint32_t n;
    if (!bigIntToU32(nBig, &n)) {
        setError(err, ERR_UNDEFINED, ERR_POS_UNKNOWN);
        return NULL;
    }

    if (n == 0 || (base->p->sign < 0 && (n & 1u) == 0)) {
        setError(err, ERR_UNDEFINED, ERR_POS_UNKNOWN);
        return NULL;
    }

    BigInt *pAbs = bigIntAbs(base->p, err);
    BigInt *q = base->q ? cloneBigInt(base->q, err) : bigIntFromU32(1u, err);
    if (!pAbs || !q) {
        freeBigInt(pAbs);
        freeBigInt(q);
        return NULL;
    }

    BigInt *rootP = NULL;
    BigInt *rootQ = NULL;
    int     okP = perfectRoot(pAbs, n, &rootP, err);
    int     okQ = okP == 1 ? perfectRoot(q, n, &rootQ, err) : 0;

    freeBigInt(pAbs);
    freeBigInt(q);

    if (okP < 0 || okQ < 0) {
        freeBigInt(rootP);
        freeBigInt(rootQ);
        return NULL;
    }
    if (!okP || !okQ) {
        freeBigInt(rootP);
        freeBigInt(rootQ);
        return powRationalApprox(base, m, nBig, err);
    }

    if (base->p->sign < 0) rootP->sign = -1;

    Rational *rootBase = rationalFrom(rootP, rootQ, err);
    freeBigInt(rootP);
    freeBigInt(rootQ);
    if (!rootBase) return NULL;

    CalcNum *res = powRationalNum(rootBase, m, err);
    freeRational(rootBase);
    return res;
}

CalcNum *opPow(CalcNum **nums, int arity, CalcError *err) {
    if (!checkOperands(nums, arity, err)) return NULL;
    if (arity != 2) {
        setError(err, ERR_INVALID_ARITY, ERR_POS_UNKNOWN);
        return NULL;
    }

    CalcNum *base = nums[0];
    CalcNum *exp  = nums[1];

    if (exp->kind != CALC_NUM_RATIONAL) {
        setError(err, ERR_UNDEFINED, ERR_POS_UNKNOWN);
        return NULL;
    }

    if (exp->as.rational->q == NULL) {
        if (base->kind == CALC_NUM_RATIONAL) {
            return powRationalNum(base->as.rational, exp->as.rational->p, err);
        }
        return powFloatNum(base->as.flt, exp->as.rational->p, err);
    }

    if (base->kind == CALC_NUM_RATIONAL) {
        return powRationalFraction(base->as.rational, exp->as.rational->p,
                                   exp->as.rational->q, err);
    }

    return powFloatFraction(base->as.flt, exp->as.rational->p,
                            exp->as.rational->q, err);
}

char *format(const CalcNum *num, CalcError *err) {
    assert(num);

    if (num->kind == CALC_NUM_RATIONAL) {
        return rationalToStr(num->as.rational, err);
    }

    char *s = bigFloatToStr(num->as.flt, err);
    if (!s) return NULL;

    size_t len = strlen(s);
    char  *out = malloc(len + 2);
    if (!out) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        free(s);
        return NULL;
    }

    memcpy(out, s, len);
    out[len]     = 'd';
    out[len + 1] = '\0';
    free(s);
    return out;
}
