#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <util/error.h>
#include <num/bigint.h>
#include <num/bigfloat.h>

#define BIGFLOAT_MAX_DEC_EXP 1000000u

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
        size_t shift = bits - prec;
        int roundBit = bigIntTestBit(x->mantissa, shift - 1);
        int sticky = bigIntTestAnyBitBelow(x->mantissa, shift - 1);
        int increment = 0;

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
static BigFloat *newBigFloat(BigInt *mantissa, int sign, int64_t exp,
                             uint32_t prec, RoundDirection dir, CalcError *err) {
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

// Rounded value of (num / den) * 2^expAdjust, with num and den magnitudes.
// num, den and the result of the division are kept separate from the caller's
// values so the caller can free them independently.
static BigFloat *floatFromRatio(const BigInt *num, const BigInt *den, int sign,
                                int64_t expAdjust, uint32_t prec,
                                RoundDirection dir, CalcError *err) {
    assert(num && den);
    assert(sign == -1 || sign == 1);
    assert(prec >= BIGFLOAT_MIN_PREC && prec <= BIGFLOAT_MAX_PREC);

    if (bigIntIsZero(num)) return bigFloatFromI32(0, prec, err);
    if (bigIntIsZero(den)) {
        setError(err, ERR_DIV_BY_ZERO, ERR_POS_UNKNOWN);
        return NULL;
    }

    int64_t bn    = (int64_t)bigIntBitLen(num);
    int64_t bd    = (int64_t)bigIntBitLen(den);
    int64_t exp   = expAdjust + (bn - bd) - (int64_t)(prec - 1);
    int64_t shift = (int64_t)(prec - 1) - (bn - bd);

    BigInt   *numScaled = NULL;
    BigInt   *denScaled = NULL;
    BigInt   *q         = NULL;
    BigInt   *r         = NULL;
    BigInt   *twice     = NULL;
    BigFloat *res       = NULL;

    for (int attempt = 0; attempt < 4; attempt++) {
        freeBigInt(numScaled);
        numScaled = NULL;
        freeBigInt(denScaled);
        denScaled = NULL;
        freeBigInt(q);
        q = NULL;
        freeBigInt(r);
        r = NULL;

        if (shift >= 0) {
            numScaled = bigIntShiftLeft(num, (size_t)shift, err);
            denScaled = cloneBigInt(den, err);
        } else {
            numScaled = cloneBigInt(num, err);
            denScaled = bigIntShiftLeft(den, (size_t)(-shift), err);
        }
        if (!numScaled || !denScaled) goto cleanup;

        BigInt **qr = bigIntDivMod(numScaled, denScaled, err);
        if (!qr) goto cleanup;
        q = qr[0];
        r = qr[1];
        free(qr);

        size_t bits = bigIntBitLen(q);
        if (bits == prec) break;

        if (bits > prec) {
            int64_t diff = (int64_t)bits - (int64_t)prec;
            shift -= diff;
            exp += diff;
        } else {
            int64_t diff = (int64_t)prec - (int64_t)bits;
            shift += diff;
            exp -= diff;
        }
    }

    if (!q || bigIntBitLen(q) != prec) {
        setError(err, ERR_UNDEFINED, ERR_POS_UNKNOWN);
        goto cleanup;
    }

    twice = bigIntShiftLeft(r, 1, err);
    if (!twice) goto cleanup;

    CompareResult cmp       = bigIntCmp(twice, denScaled);
    int           increment = 0;
    switch (dir) {
    case RD_NEAREST_EVEN:
        increment = cmp == CMP_GT || (cmp == CMP_EQ && !bigIntIsEven(q));
        break;
    case RD_TOWARD_ZERO:
        increment = 0;
        break;
    case RD_DOWN:
        increment = sign < 0 && !bigIntIsZero(r);
        break;
    case RD_UP:
        increment = sign > 0 && !bigIntIsZero(r);
        break;
    default:
        assert(0);
    }

    if (increment) {
        BigInt *one = bigIntFromU32(1, err);
        BigInt *t   = one ? bigIntAdd(q, one, err) : NULL;
        freeBigInt(one);
        freeBigInt(q);
        q = t;
        if (!q) goto cleanup;

        if (bigIntBitLen(q) > prec) {
            if (exp == INT64_MAX) {
                setError(err, ERR_OVERFLOW, ERR_POS_UNKNOWN);
                goto cleanup;
            }

            BigInt *shifted = bigIntShiftRight(q, 1, err);
            freeBigInt(q);
            q = shifted;
            if (!q) goto cleanup;
            exp += 1;
        }
    }

    // q has exactly prec bits; newBigFloat only has to normalize the sign and
    // exponent of this already rounded significand.
    res = newBigFloat(q, sign, exp, prec, RD_NEAREST_EVEN, err);
    q   = NULL;

cleanup:
    freeBigInt(numScaled);
    freeBigInt(denScaled);
    freeBigInt(q);
    freeBigInt(r);
    freeBigInt(twice);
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

BigFloat *bigFloatFromRational(const Rational *x, uint32_t prec, CalcError *err) {
    assert(x);
    if (!validatePrec(prec, err)) return NULL;

    if (bigIntIsZero(x->p)) return bigFloatFromI32(0, prec, err);

    BigInt *num = bigIntAbs(x->p, err);
    BigInt *den = x->q ? cloneBigInt(x->q, err) : bigIntFromU32(1u, err);
    if (!num || !den) {
        freeBigInt(num);
        freeBigInt(den);
        return NULL;
    }

    BigFloat *res =
        floatFromRatio(num, den, x->p->sign, 0, prec, RD_NEAREST_EVEN, err);

    freeBigInt(num);
    freeBigInt(den);
    return res;
}

BigFloat *bigFloatFromStr(const char *s, uint32_t prec, CalcError *err) {
    if (!s || !*s) {
        setError(err, ERR_SYNTAX, ERR_POS_UNKNOWN);
        return NULL;
    }
    if (!validatePrec(prec, err)) return NULL;

    const char *ep = strchr(s, 'e');
    if (!ep) ep = strchr(s, 'E');

    size_t mantissaLen = ep ? (size_t)(ep - s) : strlen(s);
    if (mantissaLen == 0) {
        setError(err, ERR_SYNTAX, ERR_POS_UNKNOWN);
        return NULL;
    }

    int64_t decimalExp = 0;
    if (ep) {
        const char *p     = ep + 1;
        int         esign = 1;
        if (*p == '+' || *p == '-') {
            if (*p == '-') esign = -1;
            p++;
        }
        if (*p < '0' || *p > '9') {
            setError(err, ERR_SYNTAX, ERR_POS_UNKNOWN);
            return NULL;
        }

        int64_t value = 0;
        while (*p >= '0' && *p <= '9') {
            int digit = *p - '0';
            if (value > (INT64_MAX - digit) / 10) {
                setError(err, ERR_OVERFLOW, ERR_POS_UNKNOWN);
                return NULL;
            }
            value = value * 10 + digit;
            p++;
        }
        if (*p) {
            setError(err, ERR_SYNTAX, ERR_POS_UNKNOWN);
            return NULL;
        }

        decimalExp = esign * value;
        if (decimalExp > (int64_t)BIGFLOAT_MAX_DEC_EXP ||
            decimalExp < -(int64_t)BIGFLOAT_MAX_DEC_EXP) {
            setError(err, ERR_OVERFLOW, ERR_POS_UNKNOWN);
            return NULL;
        }
    }

    char *mantissa = malloc(mantissaLen + 1);
    if (!mantissa) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        return NULL;
    }
    memcpy(mantissa, s, mantissaLen);
    mantissa[mantissaLen] = '\0';

    Rational *base = rationalFromStr(mantissa, err);
    free(mantissa);
    if (!base) return NULL;

    Rational *scaled = base;
    if (decimalExp != 0) {
        BigInt *num = cloneBigInt(base->p, err);
        BigInt *den = base->q ? cloneBigInt(base->q, err) : NULL;

        if (!num || (base->q && !den)) {
            freeBigInt(num);
            freeBigInt(den);
            freeRational(base);
            return NULL;
        }

        if (decimalExp > 0) {
            BigInt *t = bigIntScale10(num, (uint32_t)decimalExp, err);
            freeBigInt(num);
            num = t;
            if (!num) {
                freeBigInt(den);
                freeRational(base);
                return NULL;
            }
        } else {
            BigInt *d = den ? den : bigIntFromU32(1u, err);
            if (!d) {
                freeBigInt(num);
                freeRational(base);
                return NULL;
            }

            BigInt *t = bigIntScale10(d, (uint32_t)(-decimalExp), err);
            freeBigInt(d);
            den = t;
            if (!den) {
                freeBigInt(num);
                freeRational(base);
                return NULL;
            }
        }

        scaled = rationalFrom(num, den, err);
        freeBigInt(num);
        freeBigInt(den);
        freeRational(base);
        if (!scaled) return NULL;
    }

    BigFloat *res = bigFloatFromRational(scaled, prec, err);
    freeRational(scaled);
    return res;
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

static int addExponent(int64_t l, int64_t r, int64_t *out) {
    if ((r > 0 && l > INT64_MAX - r) || (r < 0 && l < INT64_MIN - r)) {
        return 0;
    }
    *out = l + r;
    return 1;
}

static int subExponent(int64_t l, int64_t r, int64_t *out) {
    if ((r > 0 && l < INT64_MIN + r) || (r < 0 && l > INT64_MAX + r)) {
        return 0;
    }
    *out = l - r;
    return 1;
}

static BigFloat *addSub(const BigFloat *l, const BigFloat *r, int subtract,
                        CalcError *err) {
    assert(l && r);

    uint32_t prec = l->prec > r->prec ? l->prec : r->prec;

    if (bigFloatIsZero(l) && bigFloatIsZero(r)) {
        return bigFloatFromI32(0, prec, err);
    }
    if (bigFloatIsZero(l)) {
        return bigFloatRound(r, prec, RD_NEAREST_EVEN, err);
    }
    if (bigFloatIsZero(r)) {
        return bigFloatRound(l, prec, RD_NEAREST_EVEN, err);
    }

    int64_t eMin = l->exp < r->exp ? l->exp : r->exp;

    BigInt *lm = bigIntShiftLeft(l->mantissa, (size_t)(l->exp - eMin), err);
    BigInt *rm = bigIntShiftLeft(r->mantissa, (size_t)(r->exp - eMin), err);
    if (!lm || !rm) {
        freeBigInt(lm);
        freeBigInt(rm);
        return NULL;
    }

    lm->sign = l->sign;
    rm->sign = subtract ? -r->sign : r->sign;

    BigInt *sum = bigIntAdd(lm, rm, err);
    freeBigInt(lm);
    freeBigInt(rm);
    if (!sum) return NULL;

    int sign = sum->sign;
    if (sign < 0) sum->sign = 1;

    return newBigFloat(sum, sign, eMin, prec, RD_NEAREST_EVEN, err);
}

BigFloat *bigFloatAdd(const BigFloat *l, const BigFloat *r, CalcError *err) {
    return addSub(l, r, 0, err);
}

BigFloat *bigFloatSub(const BigFloat *l, const BigFloat *r, CalcError *err) {
    return addSub(l, r, 1, err);
}

BigFloat *bigFloatMul(const BigFloat *l, const BigFloat *r, CalcError *err) {
    assert(l && r);

    uint32_t prec = l->prec > r->prec ? l->prec : r->prec;

    if (bigFloatIsZero(l) || bigFloatIsZero(r)) {
        return bigFloatFromI32(0, prec, err);
    }

    int64_t exp;
    if (!addExponent(l->exp, r->exp, &exp)) {
        setError(err, ERR_OVERFLOW, ERR_POS_UNKNOWN);
        return NULL;
    }

    BigInt *product = bigIntMul(l->mantissa, r->mantissa, err);
    if (!product) return NULL;

    return newBigFloat(product, l->sign * r->sign, exp, prec, RD_NEAREST_EVEN,
                       err);
}

BigFloat *bigFloatDiv(const BigFloat *l, const BigFloat *r, CalcError *err) {
    assert(l && r);

    uint32_t prec = l->prec > r->prec ? l->prec : r->prec;

    if (bigFloatIsZero(r)) {
        setError(err, ERR_DIV_BY_ZERO, ERR_POS_UNKNOWN);
        return NULL;
    }
    if (bigFloatIsZero(l)) {
        return bigFloatFromI32(0, prec, err);
    }

    int64_t exp;
    if (!subExponent(l->exp, r->exp, &exp)) {
        setError(err, ERR_OVERFLOW, ERR_POS_UNKNOWN);
        return NULL;
    }

    return floatFromRatio(l->mantissa, r->mantissa, l->sign * r->sign, exp, prec,
                          RD_NEAREST_EVEN, err);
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

char *bigFloatToStr(const BigFloat *x, CalcError *err) {
    assert(x);

    if (bigFloatIsZero(x)) {
        char *zero = malloc(2);
        if (!zero) {
            setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
            return NULL;
        }
        zero[0] = '0';
        zero[1] = '\0';
        return zero;
    }

    int neg = x->sign < 0;

    if (x->exp >= 0) {
        if ((uint64_t)x->exp > BIGFLOAT_MAX_DEC_EXP) {
            setError(err, ERR_OVERFLOW, ERR_POS_UNKNOWN);
            return NULL;
        }

        BigInt *mag = bigIntShiftLeft(x->mantissa, (size_t)x->exp, err);
        if (!mag) return NULL;

        char *digits = bigIntToStr(mag, err);
        freeBigInt(mag);
        if (!digits) return NULL;

        size_t len = strlen(digits);
        char  *out = malloc(len + (neg ? 2 : 1));
        if (!out) {
            free(digits);
            setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
            return NULL;
        }

        size_t pos = 0;
        if (neg) out[pos++] = '-';
        memcpy(out + pos, digits, len + 1);
        free(digits);
        return out;
    }

    uint64_t k64 = (uint64_t)(-(x->exp + 1)) + 1;
    if (k64 > BIGFLOAT_MAX_DEC_EXP || k64 > UINT32_MAX) {
        setError(err, ERR_OVERFLOW, ERR_POS_UNKNOWN);
        return NULL;
    }
    uint32_t k = (uint32_t)k64;

    BigInt *five = bigIntFromU32(5u, err);
    BigInt *pow5 = five ? bigIntPowU32(five, k, SIZE_MAX, err) : NULL;
    freeBigInt(five);
    if (!pow5) return NULL;

    BigInt *scaled = bigIntMul(x->mantissa, pow5, err);
    freeBigInt(pow5);
    if (!scaled) return NULL;

    char *digits = bigIntToStr(scaled, err);
    freeBigInt(scaled);
    if (!digits) return NULL;

    size_t len = strlen(digits);
    size_t cap = (neg ? 1u : 0u) + len + k + 4;
    char  *out = malloc(cap);
    if (!out) {
        free(digits);
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        return NULL;
    }

    size_t pos = 0;
    if (neg) out[pos++] = '-';

    if (len > k) {
        size_t intLen = len - k;
        memcpy(out + pos, digits, intLen);
        pos += intLen;
        out[pos++] = '.';
        memcpy(out + pos, digits + intLen, len - intLen);
        pos += len - intLen;
    } else {
        out[pos++] = '0';
        out[pos++] = '.';
        for (size_t i = 0; i < k - len; i++) {
            out[pos++] = '0';
        }
        memcpy(out + pos, digits, len);
        pos += len;
    }
    free(digits);

    if (memchr(out, '.', pos)) {
        while (pos > 0 && out[pos - 1] == '0') pos--;
        if (pos > 0 && out[pos - 1] == '.') pos--;
    }
    out[pos] = '\0';
    return out;
}
