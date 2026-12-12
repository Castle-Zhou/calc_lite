#include <num/rational.h>
#include <num/bigint.h>
#include <util/error.h>

#include <stdlib.h>
#include <string.h>
#include <assert.h>

#define ASSIGN_FAILTO(l, r, fail) \
    do {                          \
        l = (r);                  \
        if (!l) fail;             \
    } while (0)                   \

/** Wrap p as an integer, taking ownership also when allocation fails. */
static Rational *rationalFromBigIntOwned(BigInt *p, CalcError *err);
/** Format a non-integer value as "p/q". */
static char *fractionToStr(const Rational *x, CalcError *err);
/** Render num / 10^k as a decimal string. */
static char *scaledToDecimalStr(const BigInt *num, int k, CalcError *err);

// Take ownership of p, also when allocation fails.
static Rational *rationalFromBigIntOwned(BigInt *p, CalcError *err) {
    assert(p);

    Rational *res = malloc(sizeof(Rational));
    if (!res) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        freeBigInt(p);
        return NULL;
    }

    res->p = p;
    res->q = NULL;
    return res;
}

Rational *rationalAdd(const Rational *l, const Rational *r, CalcError *err) {
    assert(l && r);

    // Integer-only operands are already canonical: skip the gcd/lcm path.
    if (!l->q && !r->q) {
        BigInt *p = bigIntAdd(l->p, r->p, err);
        if (!p) return NULL;
        return rationalFromBigIntOwned(p, err);
    }

    BigInt *g     = NULL;
    BigInt *lb    = NULL;
    BigInt *rb    = NULL;
    BigInt *lq    = NULL;
    BigInt *rq    = NULL;
    BigInt *p1    = NULL;
    BigInt *p2    = NULL;
    BigInt *p     = NULL;
    BigInt *q     = NULL;
    Rational *res = NULL;

    // a/b + c/d
    ASSIGN_FAILTO(lb, l->q ? cloneBigInt(l->q, err) : bigIntFromU32(1u, err), goto cleanup);
    ASSIGN_FAILTO(rb, r->q ? cloneBigInt(r->q, err) : bigIntFromU32(1u, err), goto cleanup);
    ASSIGN_FAILTO(g,   bigIntGcd(lb, rb, err),   goto cleanup);
    ASSIGN_FAILTO(lq,  bigIntDiv(lb, g, err),    goto cleanup); // b/g
    ASSIGN_FAILTO(rq,  bigIntDiv(rb, g, err),    goto cleanup); // d/g
    ASSIGN_FAILTO(p1,  bigIntMul(l->p, rq, err), goto cleanup); // a*(d/g)
    ASSIGN_FAILTO(p2,  bigIntMul(r->p, lq, err), goto cleanup); // c*(b/g)
    ASSIGN_FAILTO(p,   bigIntAdd(p1, p2, err),   goto cleanup);
    ASSIGN_FAILTO(q,   bigIntMul(lq, rb, err),   goto cleanup); // (b/g)*d = lcm
    ASSIGN_FAILTO(res, rationalFrom(p, q, err),  goto cleanup);

cleanup:
    freeBigInt(g);
    freeBigInt(lb);
    freeBigInt(rb);
    freeBigInt(lq);
    freeBigInt(rq);
    freeBigInt(p1);
    freeBigInt(p2);
    freeBigInt(p);
    freeBigInt(q);
    return res;
}

Rational *rationalSub(const Rational *l, const Rational *r, CalcError *err) {
    assert(l && r);

    // Integer-only operands are already canonical: skip the gcd/lcm path.
    if (!l->q && !r->q) {
        BigInt *p = bigIntSub(l->p, r->p, err);
        if (!p) return NULL;
        return rationalFromBigIntOwned(p, err);
    }

    BigInt *g     = NULL;
    BigInt *lb    = NULL;
    BigInt *rb    = NULL;
    BigInt *lq    = NULL;
    BigInt *rq    = NULL;
    BigInt *p1    = NULL;
    BigInt *p2    = NULL;
    BigInt *p     = NULL;
    BigInt *q     = NULL;
    Rational *res = NULL;

    // a/b - c/d
    ASSIGN_FAILTO(lb, l->q ? cloneBigInt(l->q, err) : bigIntFromU32(1u, err), goto cleanup);
    ASSIGN_FAILTO(rb, r->q ? cloneBigInt(r->q, err) : bigIntFromU32(1u, err), goto cleanup);
    ASSIGN_FAILTO(g,   bigIntGcd(lb, rb, err),   goto cleanup);
    ASSIGN_FAILTO(lq,  bigIntDiv(lb, g, err),    goto cleanup); // b/g
    ASSIGN_FAILTO(rq,  bigIntDiv(rb, g, err),    goto cleanup); // d/g
    ASSIGN_FAILTO(p1,  bigIntMul(l->p, rq, err), goto cleanup); // a*(d/g)
    ASSIGN_FAILTO(p2,  bigIntMul(r->p, lq, err), goto cleanup); // c*(b/g)
    ASSIGN_FAILTO(p,   bigIntSub(p1, p2, err),   goto cleanup);
    ASSIGN_FAILTO(q,   bigIntMul(lq, rb, err),   goto cleanup); // (b/g)*d = lcm
    ASSIGN_FAILTO(res, rationalFrom(p, q, err),  goto cleanup);

cleanup:
    freeBigInt(g);
    freeBigInt(lb);
    freeBigInt(rb);
    freeBigInt(lq);
    freeBigInt(rq);
    freeBigInt(p1);
    freeBigInt(p2);
    freeBigInt(p);
    freeBigInt(q);
    return res;
}

Rational *rationalMul(const Rational *l, const Rational *r, CalcError *err) {
    assert(l && r);

    // Integer-only operands are already canonical: skip the gcd path.
    if (!l->q && !r->q) {
        BigInt *p = bigIntMul(l->p, r->p, err);
        if (!p) return NULL;
        return rationalFromBigIntOwned(p, err);
    }

    BigInt *g1    = NULL;
    BigInt *g2    = NULL;
    BigInt *lb    = NULL;
    BigInt *rb    = NULL;
    BigInt *an    = NULL;
    BigInt *cn    = NULL;
    BigInt *bn    = NULL;
    BigInt *dn    = NULL;
    BigInt *p     = NULL;
    BigInt *q     = NULL;
    Rational *res = NULL;

    // (a/b) * (c/d) = (a*c) / (b*d)
    ASSIGN_FAILTO(lb, l->q ? cloneBigInt(l->q, err) : bigIntFromU32(1u, err), goto cleanup);
    ASSIGN_FAILTO(rb, r->q ? cloneBigInt(r->q, err) : bigIntFromU32(1u, err), goto cleanup);
    ASSIGN_FAILTO(g1, bigIntGcd(l->p, rb, err), goto cleanup);  // gcd(a, d)
    ASSIGN_FAILTO(g2, bigIntGcd(r->p, lb, err), goto cleanup);  // gcd(c, b)
    ASSIGN_FAILTO(an, bigIntDiv(l->p, g1, err), goto cleanup);  // a/g1
    ASSIGN_FAILTO(dn, bigIntDiv(rb, g1, err),   goto cleanup);  // d/g1
    ASSIGN_FAILTO(cn, bigIntDiv(r->p, g2, err), goto cleanup);  // c/g2
    ASSIGN_FAILTO(bn, bigIntDiv(lb, g2, err),   goto cleanup);  // b/g2
    ASSIGN_FAILTO(p,  bigIntMul(an, cn, err),   goto cleanup);  // a*c
    ASSIGN_FAILTO(q,  bigIntMul(bn, dn, err),   goto cleanup);  // b*d
    ASSIGN_FAILTO(res, rationalFrom(p, q, err), goto cleanup);

cleanup:
    freeBigInt(g1);
    freeBigInt(g2);
    freeBigInt(lb);
    freeBigInt(rb);
    freeBigInt(an);
    freeBigInt(cn);
    freeBigInt(bn);
    freeBigInt(dn);
    freeBigInt(p);
    freeBigInt(q);
    return res;
}

Rational *rationalDiv(const Rational *l, const Rational *r, CalcError *err) {
    assert(l && r);

    if (bigIntIsZero(r->p)) {
        setError(err, ERR_DIV_BY_ZERO, ERR_POS_UNKNOWN);
        return NULL;
    }

    BigInt *g1    = NULL;
    BigInt *g2    = NULL;
    BigInt *lb    = NULL;
    BigInt *rb    = NULL;
    BigInt *an    = NULL;
    BigInt *cn    = NULL;
    BigInt *bn    = NULL;
    BigInt *dn    = NULL;
    BigInt *p     = NULL;
    BigInt *q     = NULL;
    Rational *res = NULL;

    // (a/b) / (c/d) = (a*d) / (b*c)
    ASSIGN_FAILTO(lb, l->q ? cloneBigInt(l->q, err) : bigIntFromU32(1u, err), goto cleanup);
    ASSIGN_FAILTO(rb, r->q ? cloneBigInt(r->q, err) : bigIntFromU32(1u, err), goto cleanup);
    ASSIGN_FAILTO(g1, bigIntGcd(l->p, r->p, err), goto cleanup);  // gcd(a, c)
    ASSIGN_FAILTO(g2, bigIntGcd(lb, rb, err),     goto cleanup);  // gcd(b, d)
    ASSIGN_FAILTO(an, bigIntDiv(l->p, g1, err),   goto cleanup);  // a/g1
    ASSIGN_FAILTO(cn, bigIntDiv(r->p, g1, err),   goto cleanup);  // c/g1
    ASSIGN_FAILTO(bn, bigIntDiv(lb, g2, err),     goto cleanup);  // b/g2
    ASSIGN_FAILTO(dn, bigIntDiv(rb, g2, err),     goto cleanup);  // d/g2
    ASSIGN_FAILTO(p,  bigIntMul(an, dn, err),     goto cleanup);  // a*d
    ASSIGN_FAILTO(q,  bigIntMul(bn, cn, err),     goto cleanup);  // b*c
    ASSIGN_FAILTO(res, rationalFrom(p, q, err),   goto cleanup);

cleanup:
    freeBigInt(g1);
    freeBigInt(g2);
    freeBigInt(lb);
    freeBigInt(rb);
    freeBigInt(an);
    freeBigInt(cn);
    freeBigInt(bn);
    freeBigInt(dn);
    freeBigInt(p);
    freeBigInt(q);
    return res;
}

Rational *cloneRational(const Rational *x, CalcError *err) {
    assert(x);

    Rational *res = malloc(sizeof(Rational));
    if (!res) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        return NULL;
    }

    res->p = cloneBigInt(x->p, err);
    if (!res->p) {
        free(res);
        return NULL;
    }

    if (x->q) {
        res->q = cloneBigInt(x->q, err);
        if (!res->q) {
            free(res);
            return NULL;
        }
    } else {
        res->q = NULL;
    }

    return res;
}

void freeRational(Rational *x) {
    if (!x) return;
    freeBigInt(x->p);
    freeBigInt(x->q);
    free(x);
}

Rational *rationalNeg(const Rational *x, CalcError *err) {
    assert(x);

    BigInt *p = bigIntNeg(x->p, err);
    if (!p) return NULL;

    Rational *res = rationalFrom(p, x->q, err);
    freeBigInt(p);
    return res;
}

Rational *rationalAbs(const Rational *x, CalcError *err) {
    assert(x);

    BigInt *p = bigIntAbs(x->p, err);
    if (!p) return NULL;

    Rational *res = rationalFrom(p, x->q, err);
    freeBigInt(p);
    return res;
}

// (a/b) vs (c/d)  <=>  a*d vs c*b, both denominators are positive so the
// result needs no flipping. CMP_EQ is returned with err set when a product
// cannot be computed, so the caller must check err.
CompareResult rationalCmp(const Rational *l, const Rational *r, CalcError *err) {
    assert(l && r);

    // different signs decide without any multiplication.
    if (l->p->sign != r->p->sign) {
        return l->p->sign < r->p->sign ? CMP_LT : CMP_GT;
    }

    BigInt *lb    = NULL;
    BigInt *rb    = NULL;
    BigInt *lhs   = NULL;
    BigInt *rhs   = NULL;
    CompareResult res = CMP_EQ;

    ASSIGN_FAILTO(lb, l->q ? cloneBigInt(l->q, err) : bigIntFromU32(1u, err), goto cleanup);
    ASSIGN_FAILTO(rb, r->q ? cloneBigInt(r->q, err) : bigIntFromU32(1u, err), goto cleanup);
    ASSIGN_FAILTO(lhs, bigIntMul(l->p, rb, err), goto cleanup); // a*d
    ASSIGN_FAILTO(rhs, bigIntMul(r->p, lb, err), goto cleanup); // c*b
    res = bigIntCmp(lhs, rhs);

cleanup:
    freeBigInt(lb);
    freeBigInt(rb);
    freeBigInt(lhs);
    freeBigInt(rhs);
    return res;
}

int rationalIsZero(const Rational *x) {
    assert(x);
    return bigIntIsZero(x->p);
}

int rationalIsInteger(const Rational *x) {
    assert(x);
    return x->q == NULL;
}

Rational *rationalFromBigInt(const BigInt *x, CalcError *err) {
    assert(x);
    return rationalFrom(x, NULL, err);
}

Rational *rationalFromI32(int32_t x, CalcError *err) {
    BigInt *p = bigIntFromI32(x, err);
    if (!p) return NULL;

    Rational *res = malloc(sizeof(Rational));
    if (!res) {
        freeBigInt(p);
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        return NULL;
    }

    res->p = p;
    res->q = NULL;
    return res;
}

Rational *rationalFromU32(uint32_t x, CalcError *err) {
    BigInt *p = bigIntFromU32(x, err);
    if (!p) return NULL;

    Rational *res = malloc(sizeof(Rational));
    if (!res) {
        freeBigInt(p);
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        return NULL;
    }

    res->p = p;
    res->q = NULL;
    return res;
}

Rational *rationalFrom(const BigInt *p, const BigInt *q, CalcError *err) {
    assert(p); // p should never be NULL.

    BigInt *resp = NULL;
    BigInt *resq = NULL;

    if (q == NULL) {
        resp = cloneBigInt(p, err);
        if (!resp) return NULL;
        resq = NULL;
    } else if (bigIntCmpU32(q, 0) == CMP_EQ) {
        setError(err, ERR_DIV_BY_ZERO, ERR_POS_UNKNOWN);
        return NULL;
    } else {
        BigInt *gcd = bigIntGcd(p, q, err);
        if (!gcd) return NULL;

        resp = bigIntDiv(p, gcd, err);
        resq = bigIntDiv(q, gcd, err);
        freeBigInt(gcd);
        if (!resp || !resq) {
            freeBigInt(resp);
            freeBigInt(resq);
            return NULL;
        }

        if (resq->sign < 0) {
            resq->sign *= -1;
            resp->sign *= -1;
        }

        if (bigIntCmpU32(resq, 1) == CMP_EQ) {
            freeBigInt(resq);
            resq = NULL;
        }
    }

    Rational *res = malloc(sizeof(Rational));
    if (!res) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        freeBigInt(resp);
        freeBigInt(resq);
        return NULL;
    }

    res->p = resp;
    res->q = resq;
    return res;
}

// "p/q"
static char *fractionToStr(const Rational *x, CalcError *err) {
    assert(x && x->q);

    char *sp = bigIntToStr(x->p, err);
    if (!sp) return NULL;

    char *sq = bigIntToStr(x->q, err);
    if (!sq) {
        free(sp);
        return NULL;
    }

    size_t lp = strlen(sp);
    size_t lq = strlen(sq);

    char *out = malloc(lp + lq + 2);
    if (!out) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        free(sp);
        free(sq);
        return NULL;
    }

    memcpy(out, sp, lp);
    out[lp] = '/';
    memcpy(out + lp + 1, sq, lq + 1);

    free(sp);
    free(sq);
    return out;
}

// insert a decimal point k digits from the right of |num|, k > 0.
static char *scaledToDecimalStr(const BigInt *num, int k, CalcError *err) {
    assert(num && k > 0);

    char *digits = bigIntToStr(num, err);
    if (!digits) return NULL;

    const char *d   = digits;
    int         neg = (*d == '-');
    if (neg) d++;

    size_t len    = strlen(d);
    size_t pad    = (size_t)k >= len ? (size_t)k - len + 1 : 0; // keep one integer digit
    size_t intLen = len + pad - (size_t)k;
    size_t total  = (size_t)neg + intLen + 1 + (size_t)k + 1;

    char *out = malloc(total);
    if (!out) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        free(digits);
        return NULL;
    }

    size_t o       = 0;
    size_t emitted = 0;
    if (neg) out[o++] = '-';
    for (size_t i = 0; i < pad + len; i++) {
        if (emitted == intLen) out[o++] = '.';
        out[o++] = i < pad ? '0' : d[i - pad];
        emitted++;
    }

    // a reduced fraction never ends with zero, this is only a safety net.
    while (o > (size_t)neg + intLen && out[o - 1] == '0') o--;
    if (out[o - 1] == '.') o--;
    out[o] = '\0';

    free(digits);
    return out;
}

Rational *rationalFromStr(const char *s, CalcError *err) {
    if (!s || !*s) {
        setError(err, ERR_SYNTAX, ERR_POS_UNKNOWN);
        return NULL;
    }

    const char *p   = s;
    int         neg = 0;
    if (*p == '+' || *p == '-') {
        neg = (*p == '-');
        p++;
    }

    const char *dot    = NULL;
    size_t      digits = 0;
    for (const char *q = p; *q; q++) {
        if (*q >= '0' && *q <= '9') {
            digits++;
        } else if (*q == '.' && !dot) {
            dot = q;
        } else {
            // a second dot, an exponent or a '/' inside a literal.
            setError(err, ERR_SYNTAX, ERR_POS_UNKNOWN);
            return NULL;
        }
    }
    if (!digits) {
        setError(err, ERR_SYNTAX, ERR_POS_UNKNOWN);
        return NULL;
    }

    // "5." has no fractional digit, it is just an integer.
    uint32_t frac = dot ? (uint32_t)strlen(dot + 1) : 0;

    char *buf = malloc(digits + 2);
    if (!buf) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        return NULL;
    }

    size_t k = 0;
    if (neg) buf[k++] = '-';
    for (const char *q = p; *q; q++) {
        if (*q >= '0' && *q <= '9') buf[k++] = *q;
    }
    buf[k] = '\0';

    BigInt   *num = NULL;
    BigInt   *den = NULL;
    Rational *res = NULL;

    ASSIGN_FAILTO(num, bigIntFromStr(buf, err), goto cleanup);

    if (frac) {
        BigInt *one = bigIntFromU32(1u, err);
        if (!one) goto cleanup;

        den = bigIntScale10(one, frac, err);
        freeBigInt(one);
        if (!den) goto cleanup;
    }

    // rationalFrom reduces the result, so "0.125" becomes 1/8 and
    // "1000000.0" stays the integer 1000000.
    res = rationalFrom(num, den, err);

cleanup:
    free(buf);
    freeBigInt(num);
    freeBigInt(den);
    return res;
}

// a denominator made of 2 and 5 only gives a finite decimal, anything else is
// printed as a fraction.
char *rationalToStr(const Rational *x, CalcError *err) {
    assert(x);

    if (!x->q) return bigIntToStr(x->p, err);

    BigInt *rest = NULL;
    BigInt *two  = NULL;
    BigInt *five = NULL;
    BigInt *num  = NULL;
    char   *str  = NULL;
    int     e2   = 0;
    int     e5   = 0;

    ASSIGN_FAILTO(rest, cloneBigInt(x->q, err), goto cleanup);
    ASSIGN_FAILTO(two,  bigIntFromU32(2u, err), goto cleanup);
    ASSIGN_FAILTO(five, bigIntFromU32(5u, err), goto cleanup);

    while (bigIntIsEven(rest)) {
        BigInt *t = bigIntDiv(rest, two, err);
        if (!t) goto cleanup;
        freeBigInt(rest);
        rest = t;
        e2++;
    }

    for (;;) {
        BigInt *rem = bigIntMod(rest, five, err);
        if (!rem) goto cleanup;

        int divisible = bigIntIsZero(rem);
        freeBigInt(rem);
        if (!divisible) break;

        BigInt *t = bigIntDiv(rest, five, err);
        if (!t) goto cleanup;
        freeBigInt(rest);
        rest = t;
        e5++;
    }

    if (bigIntCmpU32(rest, 1) != CMP_EQ) {
        str = fractionToStr(x, err);
        goto cleanup;
    }

    // p/q = p*2^(k-e2)*5^(k-e5) / 10^k, the numerator is an integer.
    int k = e2 > e5 ? e2 : e5;
    ASSIGN_FAILTO(num, cloneBigInt(x->p, err), goto cleanup);

    for (int i = 0; i < k - e2; i++) {
        BigInt *t = bigIntMulU32(num, 2u, err);
        if (!t) goto cleanup;
        freeBigInt(num);
        num = t;
    }

    for (int i = 0; i < k - e5; i++) {
        BigInt *t = bigIntMulU32(num, 5u, err);
        if (!t) goto cleanup;
        freeBigInt(num);
        num = t;
    }

    str = scaledToDecimalStr(num, k, err);

cleanup:
    freeBigInt(rest);
    freeBigInt(two);
    freeBigInt(five);
    freeBigInt(num);
    return str;
}

#undef ASSIGN_FAILTO
