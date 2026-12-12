#include <num/bigint.h>
#include <util/error.h>
#include <util/str.h>

#include <assert.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

/** Collapse a value into canonical storage. */
static void          bigIntNormalize(BigInt *x);
/** Number of significant limbs of |x|; inline values count as 0 or 1. */
static size_t        bigIntLength(const BigInt *x);
/** Read limb i of |x|, whether inline or heap-backed. */
static uint32_t      bigIntLimb(const BigInt *x, size_t i);
/** Count leading zero bits of a non-zero 32-bit word. */
static int           clz(uint32_t x);
/** Multiply magnitude d[0..n) by mul, add add, and return the new length. */
static size_t        bigIntMulAddSmall(uint32_t *d, size_t n, uint32_t mul, uint32_t add);
/** Add the magnitudes of l and r. */
static BigInt       *bigIntAbsAdd(const BigInt *l, const BigInt *r, CalcError *err);
/** Subtract the smaller magnitude from the larger one. */
static BigInt       *bigIntAbsDis(const BigInt *l, const BigInt *r, CalcError *err);
/** Unsigned long division of magnitudes. */
static BigInt      **bigIntAbsDivMod(const BigInt *l, const BigInt *r, CalcError *err);
/** Unsigned division of a magnitude by one 32-bit word. */
static BigInt      **bigIntAbsDivModBySmall(const BigInt *l, const uint32_t r, CalcError *err);
/** Compare two magnitudes. */
static CompareResult bigIntAbsCmp(const BigInt *l, const BigInt *r);
/** Reverse a comparison result. */
static CompareResult reverseCmpRes(CompareResult res);
/** Compare two unsigned 32-bit values. */
static CompareResult cmpU32(uint32_t l, uint32_t r);

// Allocate a zero value with `capability` limbs of spare room.
// It is a semantically valid zero (bigIntLength/bigIntIsZero both report 0);
// call bigIntNormalize to collapse it into the inline representation.
static BigInt *newBigInt(size_t capability, CalcError *err);

static CompareResult reverseCmpRes(CompareResult res) {
    switch (res) {
    case CMP_LT: return CMP_GT;
    case CMP_GT: return CMP_LT;
    default:     return CMP_EQ;
    }
}

static void bigIntNormalize(BigInt *x) {
    assert(x);

    if (!x->capability) return;

    if (!x->n) {
        free(x->limbs);
        initBigInt(x);
        return;
    }

    size_t last = x->n - 1;
    while (last && !x->limbs[last]) last--;
    x->n = last + 1;

    if (last == 0) {
        x->small      = x->limbs[0];
        x->capability = 0;
        x->n          = 0;
        if (x->small == 0) x->sign = 0;
        free(x->limbs);
        x->limbs = &x->small;
        return;
    }
}

// the number of significant limbs, an inline value counts as 0 or 1 limb.
static size_t bigIntLength(const BigInt *x) {
    return x->capability ? x->n : (x->small == 0 ? 0 : 1);
}

static uint32_t bigIntLimb(const BigInt *x, size_t i) {
    return x->capability ? x->limbs[i] : x->small;
}

static BigInt *bigIntAbsAdd(const BigInt *l, const BigInt *r, CalcError *err) {
    assert(l && r);
    size_t ln = bigIntLength(l);
    size_t rn = bigIntLength(r);
    size_t n  = ln > rn ? ln : rn;

    BigInt *res = newBigInt(n + 1, err);
    if (!res) return NULL;

    uint64_t carry = 0;
    for (size_t i = 0; i < n; i++) {
        uint64_t sum = carry;
        sum += i < ln ? bigIntLimb(l, i) : 0;
        sum += i < rn ? bigIntLimb(r, i) : 0;
        res->limbs[i] = (uint32_t)sum;
        carry = sum >> 32;
    }

    res->limbs[n] = (uint32_t)carry;
    res->sign     = n ? 1 : 0;
    res->n        = n + 1;
    bigIntNormalize(res);
    return res;
}

static BigInt *bigIntAbsDis(const BigInt *l, const BigInt *r, CalcError *err) {
    assert(l && r);

    switch (bigIntAbsCmp(l, r)) {
    case CMP_LT: {
        // ensure l > r
        const BigInt *lcpy = l;
        l = r;
        r = lcpy;
        break;
    }
    case CMP_GT:
        break;
    case CMP_EQ:
    default:
        return bigIntFromI32(0, err);
    }

    size_t ln = bigIntLength(l);
    size_t rn = bigIntLength(r);
    BigInt *res = newBigInt(ln, err);
    if (!res) return NULL;

    int64_t borrow = 0;
    for (size_t i = 0; i < ln; i++) {
        int64_t diff = (int64_t)bigIntLimb(l, i) - borrow;
        diff -= i < rn ? (int64_t)bigIntLimb(r, i) : 0;
        if (diff < 0) {
            diff += (int64_t)1 << 32;
            borrow = 1;
        } else {
            borrow = 0;
        }

        res->limbs[i] = (uint32_t)diff;
    }
    res->n = ln;
    res->sign = 1;
    bigIntNormalize(res);
    return res;
}

BigInt *bigIntAdd(const BigInt *l, const BigInt *r, CalcError *err) {
    assert(l && r);

    if (l->sign == r->sign || (l->sign == 0 || r->sign == 0)) {
        BigInt *res = bigIntAbsAdd(l, r, err);
        if (!res) return NULL;

        if (l->sign == -1 || r->sign == -1) {
            res->sign *= -1;
        }
        return res;
    } else {
        // ensure l > 0 and r < 0
        if (l->sign == -1) {
            const BigInt *lcpy = l;
            l = r;
            r = lcpy;
        }

        BigInt *res = bigIntAbsDis(l, r, err);
        if (!res) return NULL;

        if (bigIntAbsCmp(l, r) == CMP_LT) {
            res->sign *= -1;
        }
        return res;
    }
}

BigInt *bigIntSub(const BigInt *l, const BigInt *r, CalcError *err) {
    assert(l && r);

    if (l->sign * r->sign == -1) {
        BigInt *res = bigIntAbsAdd(l, r, err);
        if (!res) return NULL;

        res->sign *= l->sign;
        return res;
    } else if (l->sign == 0) {
        BigInt *res = cloneBigInt(r, err);
        if (!res) return NULL;

        res->sign *= -1;
        return res;
    } else if (r->sign == 0) {
        return cloneBigInt(l, err);
    } else {
        BigInt *res = bigIntAbsDis(l, r, err);
        if (!res) return NULL;

        CompareResult cmp = bigIntAbsCmp(l, r);
        if (cmp == CMP_LT && l->sign > 0) res->sign *= -1;
        if (cmp == CMP_GT && l->sign < 0) res->sign *= -1;

        return res;
    }
}

BigInt *bigIntMul(const BigInt *l, const BigInt *r, CalcError *err) {
    assert(l && r);

    size_t ln = bigIntLength(l);
    size_t rn = bigIntLength(r);
    size_t n  = ln + rn;
    if (ln == 0 || rn == 0) return bigIntFromI32(0, err);

    BigInt *res = newBigInt(ln + rn, err);
    if (!res) return NULL;

    for (size_t i = 0; i < ln; i++) {
        uint64_t carry = 0;
        uint64_t curr  = bigIntLimb(l, i);
        for (size_t j = 0; j < rn; j++) {
            uint64_t prod     = res->limbs[i + j];
            prod             += curr * bigIntLimb(r, j);
            prod             += carry;
            res->limbs[i + j] = (uint32_t)prod;
            carry             = prod >> 32;
        }
        res->limbs[i + rn] += (uint32_t)carry;
    }

    res->n    = n;
    res->sign = l->sign * r->sign;
    bigIntNormalize(res);
    return res;
}

BigInt *bigIntNeg(const BigInt *x, CalcError *err) {
    assert(x);
    BigInt *res = cloneBigInt(x, err);
    if (!res) return NULL;
    res->sign *= -1;
    return res;
}

BigInt *bigIntAbs(const BigInt *x, CalcError *err) {
    assert(x);
    BigInt *res = cloneBigInt(x, err);
    if (!res) return NULL;
    res->sign = res->sign ? 1 : 0;
    return res;
}

// the count of leading zero bits, x must not be zero
static int clz(uint32_t x) {
    assert(x);

    return __builtin_clz(x);
}

static BigInt **bigIntAbsDivModBySmall(const BigInt *l, const uint32_t r, CalcError *err) {
    assert(l);
    if (r == 0) {
        setError(err, ERR_DIV_BY_ZERO, ERR_POS_UNKNOWN);
        return NULL;
    }

    size_t n = bigIntLength(l);

    BigInt **res = malloc(2 * sizeof(BigInt *));
    if (!res) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        return NULL;
    }

    if (n == 0) {
        BigInt *quot = bigIntFromI32(0, err);
        BigInt *rem  = bigIntFromI32(0, err);
        if (!quot || !rem) {
            freeBigInt(quot);
            freeBigInt(rem);
            free(res);
            return NULL;
        }

        res[0] = quot;
        res[1] = rem;
        return res;
    }

    BigInt *quot = newBigInt(n, err);
    if (!quot) {
        free(res);
        return NULL;
    }

    uint64_t curr = 0;
    for (size_t i = n; i--; ) {
        curr = (curr << 32) | bigIntLimb(l, i);
        quot->limbs[i] = (uint32_t)(curr / r);
        curr %= r;
    }

    quot->n    = n;
    quot->sign = 1;
    bigIntNormalize(quot);

    BigInt *rem = bigIntFromU32((uint32_t)curr, err);
    if (!rem) {
        freeBigInt(quot);
        free(res);
        return NULL;
    }

    res[0] = quot;
    res[1] = rem;
    return res;
}

static BigInt **bigIntAbsDivMod(const BigInt *l, const BigInt *r, CalcError *err) {
    assert(l && r);

    if (bigIntIsZero(r)) {
        setError(err, ERR_DIV_BY_ZERO, ERR_POS_UNKNOWN);
        return NULL;
    }

    if (bigIntLength(r) == 1) {
        return bigIntAbsDivModBySmall(l, bigIntLimb(r, 0), err);
    }

    size_t ln = bigIntLength(l);
    size_t rn = bigIntLength(r);

    BigInt **res = malloc(2 * sizeof(BigInt *));
    if (!res) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        return NULL;
    }
    res[0] = NULL;
    res[1] = NULL;

    if (bigIntAbsCmp(l, r) == CMP_LT) {
        res[0] = bigIntFromI32(0, err);
        res[1] = bigIntAbs(l, err);
        if (!res[0] || !res[1]) {
            freeBigInt(res[0]);
            freeBigInt(res[1]);
            free(res);
            return NULL;
        }

        return res;
    }

    // the quotient has m + 1 limbs, the leading zero limb of un holds the bits
    // shifted out of the dividend during normalization.
    size_t    m  = ln - rn;
    uint32_t *un = malloc((ln + 1) * sizeof(uint32_t));
    uint32_t *vn = malloc(rn * sizeof(uint32_t));
    uint32_t *qd = malloc((m + 1) * sizeof(uint32_t));
    if (!un || !vn || !qd) {
        free(un);
        free(vn);
        free(qd);
        free(res);
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        return NULL;
    }

    for (size_t i = 0; i < ln; i++) un[i] = bigIntLimb(l, i);
    un[ln] = 0;
    for (size_t i = 0; i < rn; i++) vn[i] = bigIntLimb(r, i);

    // normalize both operands so that the top limb of the divisor has its most
    // significant bit set, which bounds the error of each trial quotient by two.
    int s = clz(vn[rn - 1]);
    if (s) {
        for (size_t i = rn - 1; i > 0; i--) {
            vn[i] = (vn[i] << s) | (vn[i - 1] >> (32 - s));
        }
        vn[0] <<= s;

        un[ln] = un[ln - 1] >> (32 - s);
        for (size_t i = ln - 1; i > 0; i--) {
            un[i] = (un[i] << s) | (un[i - 1] >> (32 - s));
        }
        un[0] <<= s;
    }

    uint64_t base = (uint64_t)1 << 32;

    for (size_t j = m + 1; j--; ) {
        uint32_t vhi  = vn[rn - 1];
        uint64_t num  = ((uint64_t)un[j + rn] << 32) | un[j + rn - 1];
        uint64_t qhat = num / vhi;
        uint64_t rhat = num % vhi;

        // qhat >= base must be tested first: the product below would overflow
        // 64 bits for qhat == base.
        while (qhat >= base ||
               qhat * vn[rn - 2] > ((rhat << 32) | un[j + rn - 2])) {
            qhat--;
            rhat += vhi;
            if (rhat >= base) break;
        }

        uint64_t carry  = 0;
        int64_t  borrow = 0;
        for (size_t i = 0; i < rn; i++) {
            uint64_t p = qhat * vn[i] + carry;
            carry      = p >> 32;
            int64_t t  = (int64_t)un[i + j] - (int64_t)(uint32_t)p - borrow;
            un[i + j]  = (uint32_t)t;
            borrow     = t < 0;
        }

        int64_t t = (int64_t)un[j + rn] - (int64_t)carry - borrow;
        un[j + rn] = (uint32_t)t;

        // the trial quotient was one too large, add the divisor back. The carry
        // out of the last limb cancels the negative value stored above.
        if (t < 0) {
            qhat--;

            uint64_t c = 0;
            for (size_t i = 0; i < rn; i++) {
                uint64_t sum = (uint64_t)un[i + j] + vn[i] + c;
                un[i + j]    = (uint32_t)sum;
                c            = sum >> 32;
            }
            un[j + rn] = (uint32_t)((uint64_t)un[j + rn] + c);
        }

        qd[j] = (uint32_t)qhat;
    }

    // the remainder is still scaled by 2^s, shift it back
    if (s) {
        for (size_t i = 0; i + 1 < rn; i++) {
            un[i] = (un[i] >> s) | (un[i + 1] << (32 - s));
        }
        un[rn - 1] >>= s;
    }

    res[0] = bigIntFromArr(qd, m + 1, 1, err);
    res[1] = bigIntFromArr(un, rn, 1, err);

    free(un);
    free(vn);
    free(qd);

    if (!res[0] || !res[1]) {
        freeBigInt(res[0]);
        freeBigInt(res[1]);
        free(res);
        return NULL;
    }

    return res;
}

// signed division, truncating toward zero as C does: the quotient takes the
// product of the signs and the remainder takes the sign of the dividend.
BigInt **bigIntDivMod(const BigInt *l, const BigInt *r, CalcError *err) {
    assert(l && r);

    BigInt **res = bigIntAbsDivMod(l, r, err);
    if (!res) return NULL;

    if (!bigIntIsZero(res[0])) res[0]->sign = l->sign * r->sign;
    if (!bigIntIsZero(res[1])) res[1]->sign = l->sign;

    return res;
}

BigInt *bigIntGcd(const BigInt *l, const BigInt *r, CalcError *err) {
    assert(l && r);

    BigInt *a = bigIntAbs(l, err);
    BigInt *b = bigIntAbs(r, err);

    if (!a || !b) {
        freeBigInt(a);
        freeBigInt(b);
        return NULL;
    }

    while (!bigIntIsZero(b)) {
        BigInt **qr = bigIntAbsDivMod(a, b, err);
        if (!qr) {
            freeBigInt(a);
            freeBigInt(b);
            return NULL;
        }

        freeBigInt(a);
        freeBigInt(qr[0]);
        a = b;
        b = qr[1];
        free(qr);
    }

    freeBigInt(b);
    return a;
}

BigInt *bigIntDiv(const BigInt *l, const BigInt *r, CalcError *err) {
    BigInt **res = bigIntDivMod(l, r, err);
    if (!res) return NULL;
    freeBigInt(res[1]);
    BigInt *quot = res[0];
    free(res);
    return quot;
}

BigInt *bigIntMod(const BigInt *l, const BigInt *r, CalcError *err) {
    BigInt **res = bigIntDivMod(l, r, err);
    if (!res) return NULL;
    freeBigInt(res[0]);
    BigInt *rem = res[1];
    free(res);
    return rem;
}

BigInt *bigIntPowU32(const BigInt *x, const uint32_t n, const size_t maxBits, CalcError *err) {
    assert(x);

    if (n == 0) {
        if (bigIntIsZero(x)) {
            setError(err, ERR_UNDEFINED, ERR_POS_UNKNOWN);
            return NULL;
        }
        return bigIntFromU32(1, err);
    }

    if (bigIntIsZero(x)) {
        return bigIntFromU32(0, err);
    }

    if (n == 1) {
        return cloneBigInt(x, err);
    }

    if (bigIntCmpU32(x, 1u) == CMP_EQ) {
        return bigIntFromU32(1u, err);
    } else if (bigIntCmpI32(x, -1) == CMP_EQ) {
        return bigIntFromI32((n & 1u) ? -1 : 1, err);
    }

    size_t bigLength = bigIntBitLen(x);

    // pre-check the size.
    if (bigLength > maxBits / n) {
        setError(err, ERR_OVERFLOW, ERR_POS_UNKNOWN);
        return NULL;
    }

    BigInt *res = bigIntFromU32(1, err);
    BigInt *acc = cloneBigInt(x, err);
    if (!res || !acc) {
        freeBigInt(res);
        freeBigInt(acc);
        return NULL;
    }

    uint32_t exp = n;
    while (exp) {
        if (exp & 1u) {
            BigInt *t = bigIntMul(res, acc, err);
            freeBigInt(res);
            if (!t) {
                freeBigInt(acc);
                return NULL;
            }
            res = t;
        }

        exp >>= 1;
        if (!exp) break;
        BigInt *t = bigIntMul(acc, acc, err);
        freeBigInt(acc);
        if (!t) {
            freeBigInt(res);
            return NULL;
        }
        acc = t;
    }

    freeBigInt(acc);
    return res;
}

BigInt *bigIntRootFloor(const BigInt *x, uint32_t n, CalcError *err) {
    assert(x);

    if (n == 0 || x->sign < 0) {
        setError(err, ERR_UNDEFINED, ERR_POS_UNKNOWN);
        return NULL;
    }
    if (n == 1) return cloneBigInt(x, err);
    if (bigIntIsZero(x)) return bigIntFromU32(0, err);

    size_t bitlen = bigIntBitLen(x);
    if (bitlen == 1) return bigIntFromU32(1, err);
    if ((size_t)n >= bitlen) return bigIntFromU32(1, err);

    size_t k = (bitlen + (size_t)n - 1) / (size_t)n;

    BigInt *one  = bigIntFromU32(1u, err);
    BigInt *low  = bigIntFromU32(0u, err);
    BigInt *high = one ? bigIntShiftLeft(one, k, err) : NULL;
    freeBigInt(one);
    if (!low || !high) {
        freeBigInt(low);
        freeBigInt(high);
        return NULL;
    }

    size_t maxBits = bitlen + (size_t)n * 2 + 64;

    for (;;) {
        BigInt *diff = bigIntSub(high, low, err);
        if (!diff) {
            freeBigInt(low);
            freeBigInt(high);
            return NULL;
        }
        CompareResult dc = bigIntCmpU32(diff, 1u);
        freeBigInt(diff);
        if (dc != CMP_GT) break;

        BigInt *sum = bigIntAdd(low, high, err);
        BigInt *mid = sum ? bigIntShiftRight(sum, 1, err) : NULL;
        freeBigInt(sum);
        if (!mid) {
            freeBigInt(low);
            freeBigInt(high);
            return NULL;
        }

        BigInt *pow = bigIntPowU32(mid, n, maxBits, err);
        if (!pow) {
            freeBigInt(mid);
            freeBigInt(low);
            freeBigInt(high);
            return NULL;
        }

        CompareResult cmp = bigIntCmp(pow, x);
        freeBigInt(pow);

        if (cmp == CMP_GT) {
            freeBigInt(high);
            high = mid;
        } else {
            freeBigInt(low);
            low = mid;
        }
    }

    freeBigInt(high);
    return low;
}

BigInt *bigIntMulU32(const BigInt *l, const uint32_t r, CalcError *err) {
    assert(l);

    size_t n = bigIntLength(l);
    if (n == 0 || r == 0) return bigIntFromU32(0, err);

    BigInt *res = newBigInt(n + 1, err);
    if (!res) return NULL;

    uint64_t carry = 0;
    for (size_t i = 0; i < n; i++) {
        uint64_t prod = (uint64_t)bigIntLimb(l, i) * r + carry;
        res->limbs[i] = (uint32_t)prod;
        carry         = prod >> 32;
    }
    res->limbs[n] = (uint32_t)carry;

    res->n    = n + 1;
    res->sign = l->sign;
    bigIntNormalize(res);
    return res;
}

BigInt *bigIntScale10(const BigInt *x, const uint32_t k, CalcError *err) {
    assert(x);

    BigInt *res = cloneBigInt(x, err);
    if (!res) return NULL;

    static const uint32_t pow10[9] = {
        1u, 10u, 100u, 1000u, 10000u, 100000u, 1000000u, 10000000u, 100000000u };

    uint32_t left = k;
    for (; left >= 9; left -= 9) {
        BigInt *t = bigIntMulU32(res, 1000000000u, err);
        freeBigInt(res);
        if (!t) return NULL;
        res = t;
    }

    if (left) {
        BigInt *t = bigIntMulU32(res, pow10[left], err);
        freeBigInt(res);
        if (!t) return NULL;
        res = t;
    }

    return res;
}

BigInt *bigIntShiftLeft(const BigInt *x, size_t bits, CalcError *err) {
    assert(x);

    size_t n = bigIntLength(x);
    if (n == 0) return bigIntFromI32(0, err);

    size_t words = bits / 32;
    size_t shift = bits % 32;

    // one spare limb for the bits carried out of the top limb.
    if (words > SIZE_MAX - n - 1) {
        setError(err, ERR_OVERFLOW, ERR_POS_UNKNOWN);
        return NULL;
    }

    size_t count = n + words + (shift ? 1 : 0);
    BigInt *res = newBigInt(count, err);
    if (!res) return NULL;

    for (size_t i = 0; i < n; i++) {
        uint64_t v = (uint64_t)bigIntLimb(x, i) << shift;
        res->limbs[i + words] |= (uint32_t)v;
        if (shift) {
            res->limbs[i + words + 1] |= (uint32_t)(v >> 32);
        }
    }

    res->n    = count;
    res->sign = x->sign;
    bigIntNormalize(res);
    return res;
}

BigInt *bigIntShiftRight(const BigInt *x, size_t bits, CalcError *err) {
    assert(x);

    size_t n = bigIntLength(x);
    size_t words = bits / 32;
    size_t shift = bits % 32;

    if (words >= n) return bigIntFromI32(0, err);

    size_t count = n - words;
    BigInt *res = newBigInt(count, err);
    if (!res) return NULL;

    for (size_t i = words; i < n; i++) {
        uint32_t v = bigIntLimb(x, i) >> shift;
        if (shift && i + 1 < n) {
            v |= bigIntLimb(x, i + 1) << (32 - shift);
        }
        res->limbs[i - words] = v;
    }

    res->n    = count;
    res->sign = x->sign;
    bigIntNormalize(res);
    return res;
}

static CompareResult bigIntAbsCmp(const BigInt *l, const BigInt *r) {
    assert(l && r);
    size_t ln = bigIntLength(l);
    size_t rn = bigIntLength(r);

    if (ln != rn) {
        return ln < rn ? CMP_LT : CMP_GT;
    }

    for (size_t i = ln; i--; ) {
        uint32_t ll = bigIntLimb(l, i);
        uint32_t rl = bigIntLimb(r, i);
        if (ll < rl) return CMP_LT;
        if (ll > rl) return CMP_GT;
    }

    return CMP_EQ;
}

int bigIntIsZero(const BigInt *x) {
    assert(x);
    return bigIntLength(x) == 0;
}

CompareResult bigIntCmp(const BigInt *l, const BigInt *r) {
    assert(l && r);

    if (l->sign != r->sign) {
        return l->sign < r->sign ? CMP_LT : CMP_GT;
    }
    
    CompareResult res = bigIntAbsCmp(l, r);
    if (l->sign != 0) {
        res = l->sign == 1
                  ? res
                  : reverseCmpRes(res);
    }
    return res;
}

static CompareResult cmpU32(const uint32_t l, const uint32_t r) {
    if (l == r) return CMP_EQ;
    return l < r ? CMP_LT : CMP_GT;
}

CompareResult bigIntCmpU32(const BigInt *l, const uint32_t r) {
    assert(l);
    if (l->sign < 0) return CMP_LT;
    if (bigIntLength(l) > 1) return CMP_GT;
    return cmpU32(bigIntLimb(l, 0), r);
}

int bigIntToU32(const BigInt *x, uint32_t *out) {
    assert(x && out);

    size_t n = bigIntLength(x);
    if (x->sign < 0 || n > 1) return 0;

    *out = n ? bigIntLimb(x, 0) : 0;
    return 1;
}

CompareResult bigIntCmpI32(const BigInt *l, const int32_t r) {
    assert(l);
    if (l->sign < 0 && r > 0) return CMP_LT;
    if (l->sign > 0 && r < 0) return CMP_GT;
    int reverse = l->sign < 0 || r < 0;
    CompareResult res = bigIntLength(l) > 1
        ? CMP_GT
        : cmpU32(bigIntLimb(l, 0), (uint32_t)(r < 0 ? -(int64_t)r : r));
    return reverse ? reverseCmpRes(res) : res;
}

int bigIntIsEven(const BigInt *x) {
    assert(x);
    return !(bigIntLimb(x, 0) & 1u);
}

int bigIntTestBit(const BigInt *x, size_t bit) {
    assert(x);
    size_t w = bit / 32;
    if (w >= bigIntLength(x)) return 0;
    return (int)((bigIntLimb(x, w) >> (bit % 32)) & 1u);
}

int bigIntTestAnyBitBelow(const BigInt *x, size_t bit) {
    assert(x);

    size_t n     = bigIntLength(x);
    size_t full  = bit / 32;
    size_t rem   = bit % 32;

    if (full > n) full = n;

    for (size_t i = 0; i < full; i++) {
        if (bigIntLimb(x, i)) return 1;
    }

    if (rem && full < n) {
        uint32_t mask = ((uint32_t)1 << rem) - 1u;
        if (bigIntLimb(x, full) & mask) return 1;
    }

    return 0;
}

size_t bigIntBitLen(const BigInt *x) {
    assert(x);
    if (bigIntIsZero(x)) {
        return 0;
    }

    return bigIntLength(x) * 32 -
           (size_t)clz(x->capability 
                           ? x->limbs[x->n - 1] 
                           : x->small);
}

void initBigInt(BigInt *x) {
    assert(x);
    *x = (BigInt){
        .sign       = 0,
        .n          = 0,
        .capability = 0,
        .small      = 0,
    };
    x->limbs = &x->small;
}

void freeBigInt(BigInt *x) {
    if (!x) return;
    if (x->capability) {
        free(x->limbs);
    }
    free(x);
}

BigInt *cloneBigInt(const BigInt *x, CalcError *err) {
    assert(x);

    BigInt *res = malloc(sizeof(BigInt));
    if (!res) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        return NULL;
    }

    *res = (BigInt){
        .sign       = x->sign,
        .n          = x->n,
        .capability = x->capability,
        .small      = x->small,
    };

    if (res->capability == 0) {
        res->limbs = &res->small;
    } else {
        res->limbs = malloc(res->capability * sizeof(uint32_t));
        if (!res->limbs) {
            setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
            free(res);
            return NULL;
        }

        for (size_t i = 0; i < x->n; i++) {
            res->limbs[i] = x->limbs[i];
        }
    }

    return res;
}

static BigInt *newBigInt(size_t capability, CalcError *err) {
    if (capability == 0) {
        return bigIntFromI32(0, err);
    }

    BigInt *res = malloc(sizeof(BigInt));
    if (!res) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        return NULL;
    }
    capability = capability <= 2 ? 2 : capability;

    res->limbs = calloc(capability, sizeof(uint32_t));
    if (!res->limbs) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        free(res);
        return NULL;
    }

    res->capability = capability;
    res->n          = 0;
    res->limbs[0]   = 0;
    res->sign       = 0;
    res->small      = 0;

    return res;
}

void cleanBigInt(BigInt *x) {
    assert(x);
    if (x->capability) {
        free(x->limbs);
    }
    initBigInt(x);
}

void moveBigInt(BigInt *dst, BigInt *src) {
    assert(dst && src && dst != src);
    cleanBigInt(dst);
    if (src->capability) {
        *dst = *src;
    } else {
        *dst = (BigInt){
            .n          = 0,
            .capability = 0,
            .sign       = src->sign,
            .small      = src->small,
        };
        dst->limbs = &dst->small;
    }
    initBigInt(src);
}

char *bigIntToStr(const BigInt *x, CalcError *err) {
    assert(x);

    // a limb holds at most 10 decimal digits; the remaining bytes cover the
    // padding of the top chunk, the sign and the terminator.
    char *s = malloc((bigIntLength(x) * 10 + 12) * sizeof(char));
    if (!s) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        return NULL;
    }

    BigInt *curr = cloneBigInt(x, err);
    if (!curr) {
        free(s);
        return NULL;
    }

    // digits are appended least-significant first, the whole string is
    // reversed once at the end.
    size_t len = 0;
    while (!bigIntIsZero(curr)) {
        BigInt **divmod = bigIntAbsDivModBySmall(curr, 1000000000, err);
        freeBigInt(curr);
        if (!divmod) {
            free(s);
            return NULL;
        }

        BigInt *quot = divmod[0];
        BigInt *rem  = divmod[1];
        free(divmod);

        uint32_t digit = bigIntLimb(rem, 0);
        for (int j = 0; j < 9; j++) {
            s[len++] = (char)('0' + digit % 10);
            digit /= 10;
        }

        freeBigInt(rem);
        curr = quot;
    }
    freeBigInt(curr);

    while (len && s[len - 1] == '0') len--;
    if (!len) s[len++] = '0';
    if (x->sign < 0) s[len++] = '-';

    s[len] = '\0';
    strReverseInPlace(s, s + len - 1);
    return s;
}

// multiplies the magnitude in d[0..n) by mul and adds add, mul must fit in a
// limb and the caller must leave one spare limb at d[n].
static size_t bigIntMulAddSmall(uint32_t *d, size_t n, uint32_t mul, uint32_t add) {
    uint64_t carry = add;
    for (size_t i = 0; i < n; i++) {
        uint64_t t = (uint64_t)d[i] * mul + carry;
        d[i]       = (uint32_t)t;
        carry      = t >> 32;
    }
    if (carry) d[n++] = (uint32_t)carry;

    return n;
}

BigInt *bigIntFromStr(const char *s, CalcError *err) {
    if (!s || !*s) {
        setError(err, ERR_SYNTAX, ERR_POS_UNKNOWN);
        return NULL;
    }

    const char *p    = s;
    int         sign = 1;
    if (*p == '+' || *p == '-') {
        if (*p == '-') sign = -1;
        p++;
    }
    if (!*p) {
        setError(err, ERR_SYNTAX, ERR_POS_UNKNOWN);
        return NULL;
    }

    size_t digits = 0;
    for (const char *q = p; *q; q++) {
        if (*q < '0' || *q > '9') {
            setError(err, ERR_SYNTAX, ERR_POS_UNKNOWN);
            return NULL;
        }
        digits++;
    }

    // every nine digits add at most one limb, plus the terminator limb
    uint32_t *d = calloc(digits / 9 + 2, sizeof(uint32_t));
    if (!d) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        return NULL;
    }

    // consume at most nine digits at a time so that mul stays below 2^32
    size_t n = 1;
    while (*p) {
        uint32_t chunk = 0;
        uint32_t mul   = 1;
        int      k     = 0;
        while (k < 9 && *p) {
            chunk = chunk * 10 + (uint32_t)(*p - '0');
            mul *= 10;
            p++;
            k++;
        }

        n = bigIntMulAddSmall(d, n, mul, chunk);
    }

    BigInt *res = bigIntFromArr(d, n, sign, err);
    free(d);
    return res;
}

BigInt *bigIntFromI32(int32_t num, CalcError *err) {
    BigInt *res = malloc(sizeof(BigInt));
    if (!res) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        return NULL;
    }

    initBigInt(res);
    res->small = num < 0 ? (uint32_t)(-(int64_t)num) : (uint32_t)num;
    res->sign  = num == 0 ? 0 : (num > 0 ? 1 : -1);
    return res;
}

BigInt *bigIntFromU32(uint32_t num, CalcError *err) {
    BigInt *res = malloc(sizeof(BigInt));
    if (!res) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        return NULL;
    }

    initBigInt(res);
    res->small = num;
    res->sign  = num ? 1 : 0;
    return res;
}

BigInt *bigIntFromArr(const uint32_t *limbs, size_t n, int sign, CalcError *err) {
    while (n && !limbs[n - 1]) n--;
    if (!n) return bigIntFromI32(0, err);

    BigInt *res = newBigInt(n, err);
    if (!res) return NULL;

    for (size_t i = 0; i < n; i++) {
        res->limbs[i] = limbs[i];
    }

    res->n    = n;
    res->sign = sign;
    bigIntNormalize(res);
    return res;
}
