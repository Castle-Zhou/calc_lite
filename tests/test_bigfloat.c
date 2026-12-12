#include "test.h"

#include <assert.h>

#include <num/bigint.h>
#include <num/bigfloat.h>
#include <util/error.h>

static uint64_t rngState = 0x2545F4914F6CDD1Dull;

static uint64_t nextRandom(void) {
    rngState ^= rngState << 13;
    rngState ^= rngState >> 7;
    rngState ^= rngState << 17;
    return rngState;
}

static BigFloat *fromI32(int32_t x, uint32_t prec) {
    CalcError err = { 0 };
    BigFloat *res = bigFloatFromI32(x, prec, &err);
    CHECK(res != NULL);
    return res;
}

static BigFloat *fromDecimal(const char *s, uint32_t prec) {
    CalcError err = { 0 };
    BigInt *x = bigIntFromStr(s, &err);
    CHECK(x != NULL);
    if (!x) return NULL;

    BigFloat *res = bigFloatFromBigInt(x, prec, &err);
    CHECK(res != NULL);
    freeBigInt(x);
    return res;
}

static BigFloat *fromStr(const char *s, uint32_t prec) {
    CalcError err = { 0 };
    BigFloat *res = bigFloatFromStr(s, prec, &err);
    CHECK(res != NULL);
    return res;
}

static void checkFields(const BigFloat *x, int sign, uint32_t prec, int64_t exp,
                        const char *mantissa) {
    CHECK(x != NULL);
    if (!x) return;

    CHECK(x->sign == sign);
    CHECK(x->prec == prec);
    CHECK(x->exp == exp);

    char *got = bigIntToStr(x->mantissa, NULL);
    CHECK_STR(got, mantissa);
    free(got);
}

static void testFromI32(void) {
    BigFloat *x = fromI32(0, 8);
    checkFields(x, 0, 8, 0, "0");
    CHECK(bigFloatIsZero(x) == 1);
    freeBigFloat(x);

    x = fromI32(1, 4);
    checkFields(x, 1, 4, -3, "8");
    freeBigFloat(x);

    x = fromI32(2, 4);
    checkFields(x, 1, 4, -2, "8");
    freeBigFloat(x);

    x = fromI32(3, 4);
    checkFields(x, 1, 4, -2, "12");
    freeBigFloat(x);

    x = fromI32(4, 4);
    checkFields(x, 1, 4, -1, "8");
    freeBigFloat(x);

    x = fromI32(5, 4);
    checkFields(x, 1, 4, -1, "10");
    freeBigFloat(x);

    x = fromI32(7, 4);
    checkFields(x, 1, 4, -1, "14");
    freeBigFloat(x);

    x = fromI32(8, 4);
    checkFields(x, 1, 4, 0, "8");
    freeBigFloat(x);

    x = fromI32(-5, 4);
    checkFields(x, -1, 4, -1, "10");
    freeBigFloat(x);

    // 5 is the midpoint between 4 and 6; the even significand wins.
    x = fromI32(5, 2);
    checkFields(x, 1, 2, 1, "2");
    freeBigFloat(x);

    // 7 is the midpoint between 6 and 8; 8 has the even significand.
    x = fromI32(7, 2);
    checkFields(x, 1, 2, 2, "2");
    freeBigFloat(x);

    x = fromI32(9, 2);
    checkFields(x, 1, 2, 2, "2");
    freeBigFloat(x);

    x = fromI32(11, 2);
    checkFields(x, 1, 2, 2, "3");
    freeBigFloat(x);

    x = fromI32(12, 2);
    checkFields(x, 1, 2, 2, "3");
    freeBigFloat(x);

    x = fromI32(INT32_MIN, 8);
    checkFields(x, -1, 8, 24, "128");
    freeBigFloat(x);

    x = fromI32(INT32_MAX, 32);
    checkFields(x, 1, 32, -1, "4294967294");
    freeBigFloat(x);
}

static void testFromBigInt(void) {
    BigFloat *x = fromDecimal("1267650600228229401496703205376", 8);  // 2^100
    checkFields(x, 1, 8, 93, "128");
    freeBigFloat(x);

    // 2^100 + 1 is below the halfway point at this precision.
    x = fromDecimal("1267650600228229401496703205377", 8);
    checkFields(x, 1, 8, 93, "128");
    freeBigFloat(x);

    // 2^100 + 2^92 is exactly halfway; the even significand 128 wins.
    x = fromDecimal("1272602360385370922596299702272", 8);
    checkFields(x, 1, 8, 93, "128");
    freeBigFloat(x);

    x = fromDecimal("-1267650600228229401496703205376", 8);
    checkFields(x, -1, 8, 93, "128");
    freeBigFloat(x);

    x = fromDecimal("0", 8);
    checkFields(x, 0, 8, 0, "0");
    freeBigFloat(x);
}

static BigFloat *fromFraction(const char *p, const char *q, uint32_t prec) {
    CalcError err = { 0 };
    BigInt *bp = bigIntFromStr(p, &err);
    BigInt *bq = q ? bigIntFromStr(q, &err) : NULL;
    CHECK(bp != NULL);
    CHECK(!q || bq != NULL);

    Rational *r = (bp && (!q || bq)) ? rationalFrom(bp, bq, &err) : NULL;
    CHECK(r != NULL);

    BigFloat *res = r ? bigFloatFromRational(r, prec, &err) : NULL;
    CHECK(res != NULL);

    freeBigInt(bp);
    freeBigInt(bq);
    freeRational(r);
    return res;
}

static void checkStr(const BigFloat *x, const char *want) {
    char *got = bigFloatToStr(x, NULL);
    CHECK_STR(got, want);
    free(got);
}

static void checkRoundTrip(const BigFloat *x) {
    char *s = bigFloatToStr(x, NULL);
    CHECK(s != NULL);
    if (!s) return;

    BigFloat *back = bigFloatFromStr(s, x->prec, NULL);
    CHECK(back != NULL);
    if (back) {
        CHECK(bigFloatCmp(x, back, NULL) == CMP_EQ);
    }

    free(s);
    freeBigFloat(back);
}

// Exact rational value of a BigFloat.
static Rational *floatToRational(const BigFloat *f, CalcError *err) {
    assert(f);

    if (bigFloatIsZero(f)) return rationalFromI32(0, err);

    BigInt *one = bigIntFromU32(1u, err);
    if (!one) return NULL;

    BigInt *p = NULL;
    BigInt *q = NULL;
    if (f->exp >= 0) {
        p = bigIntShiftLeft(f->mantissa, (size_t)f->exp, err);
    } else {
        p = cloneBigInt(f->mantissa, err);
        q = bigIntShiftLeft(one, (size_t)(-f->exp), err);
    }
    freeBigInt(one);

    if (!p || (f->exp < 0 && !q)) {
        freeBigInt(p);
        freeBigInt(q);
        return NULL;
    }
    p->sign = f->sign;

    Rational *res = rationalFrom(p, q, err);
    freeBigInt(p);
    freeBigInt(q);
    return res;
}

// Check that f is the correctly rounded value of exact: the error is at most
// half an ulp, and a tie keeps an even significand.
static void checkRounded(const BigFloat *f, const Rational *exact) {
    CHECK(f != NULL);
    CHECK(exact != NULL);
    if (!f || !exact) return;

    if (bigFloatIsZero(f)) {
        CHECK(rationalIsZero(exact));
        return;
    }

    CHECK(f->sign == 1 || f->sign == -1);
    CHECK(bigIntBitLen(f->mantissa) == f->prec);

    CalcError err  = { 0 };
    BigInt   *one  = bigIntFromU32(1u, &err);
    Rational *fRat = floatToRational(f, &err);
    CHECK(fRat != NULL);
    if (!fRat) {
        freeBigInt(one);
        return;
    }

    Rational *diff  = rationalSub(exact, fRat, &err);
    Rational *adiff = diff ? rationalAbs(diff, &err) : NULL;
    CHECK(adiff != NULL);
    if (!adiff) {
        freeBigInt(one);
        freeRational(fRat);
        freeRational(diff);
        return;
    }

    Rational *half = NULL;
    if (f->exp >= 1) {
        BigInt *hp = bigIntShiftLeft(one, (size_t)(f->exp - 1), &err);
        half = hp ? rationalFrom(hp, NULL, &err) : NULL;
        freeBigInt(hp);
    } else if (f->exp == 0) {
        BigInt *hp = bigIntFromU32(1u, &err);
        BigInt *hq = bigIntFromU32(2u, &err);
        half = (hp && hq) ? rationalFrom(hp, hq, &err) : NULL;
        freeBigInt(hp);
        freeBigInt(hq);
    } else {
        BigInt *hp = bigIntFromU32(1u, &err);
        BigInt *hq = bigIntShiftLeft(one, (size_t)(1 - f->exp), &err);
        half = (hp && hq) ? rationalFrom(hp, hq, &err) : NULL;
        freeBigInt(hp);
        freeBigInt(hq);
    }
    CHECK(half != NULL);

    if (half) {
        CompareResult cmp = rationalCmp(adiff, half, &err);
        CHECK(cmp != CMP_GT);
        if (cmp == CMP_EQ) CHECK(bigIntIsEven(f->mantissa));
    }

    freeBigInt(one);
    freeRational(fRat);
    freeRational(diff);
    freeRational(adiff);
    freeRational(half);
}

static void testArithmeticAgainstRational(void) {
    for (int i = 0; i < 200; i++) {
        CalcError err = { 0 };

        int32_t  xn = (int32_t)(nextRandom() % 2001u) - 1000;
        uint32_t xd = 1u + (uint32_t)(nextRandom() % 100u);
        int32_t  yn = (int32_t)(nextRandom() % 2001u) - 1000;
        uint32_t yd = 1u + (uint32_t)(nextRandom() % 100u);
        uint32_t px = 2u + (uint32_t)(nextRandom() % 63u);
        uint32_t py = 2u + (uint32_t)(nextRandom() % 63u);
        uint32_t target = px > py ? px : py;

        BigInt   *bxn = bigIntFromI32(xn, &err);
        BigInt   *bxd = bigIntFromU32(xd, &err);
        BigInt   *byn = bigIntFromI32(yn, &err);
        BigInt   *byd = bigIntFromU32(yd, &err);
        Rational *x   = (bxn && bxd) ? rationalFrom(bxn, bxd, &err) : NULL;
        Rational *y   = (byn && byd) ? rationalFrom(byn, byd, &err) : NULL;

        BigFloat *fx = x ? bigFloatFromRational(x, px, &err) : NULL;
        BigFloat *fy = y ? bigFloatFromRational(y, py, &err) : NULL;
        CHECK(fx != NULL);
        CHECK(fy != NULL);

        Rational *fxRat = fx ? floatToRational(fx, &err) : NULL;
        Rational *fyRat = fy ? floatToRational(fy, &err) : NULL;
        CHECK(fxRat != NULL);
        CHECK(fyRat != NULL);

        Rational *exact = (fxRat && fyRat) ? rationalAdd(fxRat, fyRat, &err) : NULL;
        BigFloat *f     = (fx && fy) ? bigFloatAdd(fx, fy, &err) : NULL;
        CHECK(f != NULL);
        if (f && exact) {
            CHECK(f->prec == target);
            checkRounded(f, exact);
        }
        freeRational(exact);
        freeBigFloat(f);

        exact = (fxRat && fyRat) ? rationalSub(fxRat, fyRat, &err) : NULL;
        f     = (fx && fy) ? bigFloatSub(fx, fy, &err) : NULL;
        CHECK(f != NULL);
        if (f && exact) {
            CHECK(f->prec == target);
            checkRounded(f, exact);
        }
        freeRational(exact);
        freeBigFloat(f);

        exact = (fxRat && fyRat) ? rationalMul(fxRat, fyRat, &err) : NULL;
        f     = (fx && fy) ? bigFloatMul(fx, fy, &err) : NULL;
        CHECK(f != NULL);
        if (f && exact) {
            CHECK(f->prec == target);
            checkRounded(f, exact);
        }
        freeRational(exact);
        freeBigFloat(f);

        if (fyRat && !rationalIsZero(fyRat)) {
            exact = rationalDiv(fxRat, fyRat, &err);
            f     = bigFloatDiv(fx, fy, &err);
            CHECK(f != NULL);
            if (f && exact) {
                CHECK(f->prec == target);
                checkRounded(f, exact);
            }
            freeRational(exact);
            freeBigFloat(f);
        }

        freeRational(fxRat);
        freeRational(fyRat);
        freeBigFloat(fx);
        freeBigFloat(fy);
        freeRational(x);
        freeRational(y);
        freeBigInt(bxn);
        freeBigInt(bxd);
        freeBigInt(byn);
        freeBigInt(byd);
    }
}

static void testRoundingAgainstRational(void) {
    for (int i = 0; i < 500; i++) {
        CalcError err = { 0 };

        int32_t  num  = (int32_t)(nextRandom() % 2001u) - 1000;
        uint32_t den  = 1u + (uint32_t)(nextRandom() % 1000u);
        uint32_t prec = 2u + (uint32_t)(nextRandom() % 63u);

        BigInt   *bp = bigIntFromI32(num, &err);
        BigInt   *bq = bigIntFromU32(den, &err);
        Rational *x  = (bp && bq) ? rationalFrom(bp, bq, &err) : NULL;
        CHECK(x != NULL);

        BigFloat *f = x ? bigFloatFromRational(x, prec, &err) : NULL;
        CHECK(f != NULL);
        if (f && x) checkRounded(f, x);

        freeBigFloat(f);
        freeRational(x);
        freeBigInt(bp);
        freeBigInt(bq);
    }
}

static void testFromRational(void) {
    BigFloat *x = fromFraction("1", "2", 8);
    checkFields(x, 1, 8, -8, "128");
    checkStr(x, "0.5");
    freeBigFloat(x);

    x = fromFraction("1", "4", 8);
    checkFields(x, 1, 8, -9, "128");
    checkStr(x, "0.25");
    freeBigFloat(x);

    x = fromFraction("3", "4", 8);
    checkFields(x, 1, 8, -8, "192");
    checkStr(x, "0.75");
    freeBigFloat(x);

    x = fromFraction("-3", "4", 8);
    checkFields(x, -1, 8, -8, "192");
    checkStr(x, "-0.75");
    freeBigFloat(x);

    // 1/3 is not binary-exact; at 8 bits it is 171 * 2^-9.
    x = fromFraction("1", "3", 8);
    checkFields(x, 1, 8, -9, "171");
    checkStr(x, "0.334");
    freeBigFloat(x);

    // 1/10 at 8 bits is 205 * 2^-11.
    x = fromFraction("1", "10", 8);
    checkFields(x, 1, 8, -11, "205");
    checkStr(x, "0.1");
    freeBigFloat(x);

    x = fromFraction("1", "1024", 8);
    checkFields(x, 1, 8, -17, "128");
    checkStr(x, "0.00098");
    freeBigFloat(x);

    x = fromFraction("0", "1", 8);
    checkFields(x, 0, 8, 0, "0");
    checkStr(x, "0");
    freeBigFloat(x);
}

static void testArithmetic(void) {
    BigFloat *half = fromFraction("1", "2", 8);
    BigFloat *quarter = fromFraction("1", "4", 8);

    BigFloat *r = bigFloatAdd(half, quarter, NULL);
    checkFields(r, 1, 8, -8, "192");
    checkStr(r, "0.75");
    freeBigFloat(r);

    r = bigFloatSub(half, quarter, NULL);
    checkFields(r, 1, 8, -9, "128");
    checkStr(r, "0.25");
    freeBigFloat(r);

    r = bigFloatMul(half, quarter, NULL);
    checkFields(r, 1, 8, -10, "128");
    checkStr(r, "0.125");
    freeBigFloat(r);

    r = bigFloatDiv(half, quarter, NULL);
    checkFields(r, 1, 8, -6, "128");
    checkStr(r, "2");
    freeBigFloat(r);

    r = bigFloatDiv(quarter, half, NULL);
    checkFields(r, 1, 8, -8, "128");
    checkStr(r, "0.5");
    freeBigFloat(r);

    // 1/3 + 1/3 is 2/3; both operands round to 171 * 2^-9.
    BigFloat *third = fromFraction("1", "3", 8);
    r = bigFloatAdd(third, third, NULL);
    checkFields(r, 1, 8, -8, "171");
    checkStr(r, "0.668");
    freeBigFloat(r);

    r = bigFloatDiv(third, third, NULL);
    checkFields(r, 1, 8, -7, "128");
    checkStr(r, "1");
    freeBigFloat(r);

    BigFloat *three = fromFraction("3", "1", 8);
    r = bigFloatMul(third, three, NULL);
    checkFields(r, 1, 8, -7, "128");
    checkStr(r, "1");
    freeBigFloat(r);

    // the result takes the larger operand precision.
    BigFloat *quarterWide = fromFraction("1", "4", 16);
    r = bigFloatAdd(half, quarterWide, NULL);
    CHECK(r != NULL);
    if (r) {
        CHECK(r->prec == 16);
        checkStr(r, "0.75");
    }
    freeBigFloat(r);

    BigFloat *negHalf = fromFraction("-1", "2", 8);
    r = bigFloatAdd(negHalf, quarter, NULL);
    checkStr(r, "-0.25");
    freeBigFloat(r);

    BigFloat *zero = fromFraction("0", "1", 8);
    r = bigFloatAdd(zero, half, NULL);
    checkFields(r, 1, 8, -8, "128");
    freeBigFloat(r);

    r = bigFloatMul(negHalf, zero, NULL);
    checkFields(r, 0, 8, 0, "0");
    freeBigFloat(r);

    r = bigFloatSub(half, half, NULL);
    checkFields(r, 0, 8, 0, "0");
    freeBigFloat(r);

    freeBigFloat(half);
    freeBigFloat(quarter);
    freeBigFloat(quarterWide);
    freeBigFloat(third);
    freeBigFloat(three);
    freeBigFloat(negHalf);
    freeBigFloat(zero);
}

static void testFromStr(void) {
    BigFloat *x = bigFloatFromStr("1.5", 8, NULL);
    checkFields(x, 1, 8, -7, "192");
    checkStr(x, "1.5");
    freeBigFloat(x);

    x = bigFloatFromStr("0.25", 8, NULL);
    checkFields(x, 1, 8, -9, "128");
    checkStr(x, "0.25");
    freeBigFloat(x);

    x = bigFloatFromStr("1e3", 8, NULL);
    checkFields(x, 1, 8, 2, "250");
    checkStr(x, "1000");
    freeBigFloat(x);

    x = bigFloatFromStr("1.5e0", 8, NULL);
    checkFields(x, 1, 8, -7, "192");
    checkStr(x, "1.5");
    freeBigFloat(x);

    x = bigFloatFromStr("-1.5E1", 8, NULL);
    checkFields(x, -1, 8, -4, "240");
    checkStr(x, "-15");
    freeBigFloat(x);

    x = bigFloatFromStr("1e-3", 32, NULL);
    CHECK(x != NULL);
    if (x) checkRoundTrip(x);
    freeBigFloat(x);

    x = bigFloatFromStr("0.1", 32, NULL);
    CHECK(x != NULL);
    if (x) checkRoundTrip(x);
    freeBigFloat(x);
}

static void testToStr(void) {
    BigFloat *x = fromFraction("1", "3", 8);
    checkStr(x, "0.334");
    checkRoundTrip(x);
    freeBigFloat(x);

    x = fromFraction("1", "10", 8);
    checkStr(x, "0.1");
    checkRoundTrip(x);
    freeBigFloat(x);

    x = fromFraction("1", "1024", 8);
    checkStr(x, "0.00098");
    checkRoundTrip(x);
    freeBigFloat(x);

    x = fromStr("1267650600228229401496703205376", 8);  // 2^100
    checkStr(x, "1.27e30");
    checkRoundTrip(x);
    freeBigFloat(x);

    x = fromFraction("0", "1", 8);
    checkStr(x, "0");
    freeBigFloat(x);
}

static void testArithmeticErrors(void) {
    BigFloat *one = fromFraction("1", "1", 8);
    BigFloat *zero = fromFraction("0", "1", 8);

    CalcError err = { 0 };
    BigFloat *r = bigFloatDiv(one, zero, &err);
    CHECK(r == NULL);
    CHECK(err.kind == ERR_DIV_BY_ZERO);
    freeBigFloat(r);

    err = (CalcError){ 0 };
    r = bigFloatFromStr("", 8, &err);
    CHECK(r == NULL);
    CHECK(err.kind == ERR_SYNTAX);

    err = (CalcError){ 0 };
    r = bigFloatFromStr("1e", 8, &err);
    CHECK(r == NULL);
    CHECK(err.kind == ERR_SYNTAX);

    err = (CalcError){ 0 };
    r = bigFloatFromStr("1.2.3", 8, &err);
    CHECK(r == NULL);
    CHECK(err.kind == ERR_SYNTAX);

    err = (CalcError){ 0 };
    r = bigFloatFromStr("1e1000001", 8, &err);
    CHECK(r == NULL);
    CHECK(err.kind == ERR_OVERFLOW);

    freeBigFloat(one);
    freeBigFloat(zero);
}

static void testCloneNegAbs(void) {
    BigFloat *x = fromI32(-5, 4);

    BigFloat *clone = cloneBigFloat(x, NULL);
    checkFields(clone, -1, 4, -1, "10");
    freeBigFloat(x);

    // the clone owns its own mantissa, so freeing the source above is safe.
    checkFields(clone, -1, 4, -1, "10");

    BigFloat *neg = bigFloatNeg(clone, NULL);
    checkFields(neg, 1, 4, -1, "10");

    BigFloat *abs = bigFloatAbs(clone, NULL);
    checkFields(abs, 1, 4, -1, "10");

    BigFloat *zero = fromI32(0, 4);
    BigFloat *negZero = bigFloatNeg(zero, NULL);
    checkFields(negZero, 0, 4, 0, "0");
    BigFloat *absZero = bigFloatAbs(zero, NULL);
    checkFields(absZero, 0, 4, 0, "0");

    freeBigFloat(clone);
    freeBigFloat(neg);
    freeBigFloat(abs);
    freeBigFloat(zero);
    freeBigFloat(negZero);
    freeBigFloat(absZero);
}

static void testRound(void) {
    BigFloat *x = fromI32(5, 4);

    BigFloat *r = bigFloatRound(x, 2, RD_NEAREST_EVEN, NULL);
    checkFields(r, 1, 2, 1, "2");
    freeBigFloat(r);

    // the source value keeps its own precision.
    checkFields(x, 1, 4, -1, "10");
    freeBigFloat(x);

    x = fromI32(7, 4);
    r = bigFloatRound(x, 2, RD_NEAREST_EVEN, NULL);
    checkFields(r, 1, 2, 2, "2");
    freeBigFloat(r);
    freeBigFloat(x);

    x = fromI32(9, 4);
    r = bigFloatRound(x, 3, RD_NEAREST_EVEN, NULL);
    checkFields(r, 1, 3, 1, "4");
    freeBigFloat(r);
    freeBigFloat(x);

    x = fromI32(11, 4);
    r = bigFloatRound(x, 3, RD_NEAREST_EVEN, NULL);
    checkFields(r, 1, 3, 1, "6");
    freeBigFloat(r);
    freeBigFloat(x);

    // increasing the precision shifts the significand left instead of padding.
    x = fromI32(1, 2);
    r = bigFloatRound(x, 4, RD_NEAREST_EVEN, NULL);
    checkFields(r, 1, 4, -3, "8");
    freeBigFloat(r);
    freeBigFloat(x);

    x = fromI32(5, 4);
    r = bigFloatRound(x, 2, RD_DOWN, NULL);
    checkFields(r, 1, 2, 1, "2");
    freeBigFloat(r);

    r = bigFloatRound(x, 2, RD_UP, NULL);
    checkFields(r, 1, 2, 1, "3");
    freeBigFloat(r);

    r = bigFloatRound(x, 2, RD_TOWARD_ZERO, NULL);
    checkFields(r, 1, 2, 1, "2");
    freeBigFloat(r);
    freeBigFloat(x);

    x = fromI32(-5, 4);
    r = bigFloatRound(x, 2, RD_DOWN, NULL);
    checkFields(r, -1, 2, 1, "3");
    freeBigFloat(r);

    r = bigFloatRound(x, 2, RD_UP, NULL);
    checkFields(r, -1, 2, 1, "2");
    freeBigFloat(r);

    r = bigFloatRound(x, 2, RD_TOWARD_ZERO, NULL);
    checkFields(r, -1, 2, 1, "2");
    freeBigFloat(r);
    freeBigFloat(x);
}

static void testCmp(void) {
    BigFloat *zero = fromI32(0, 8);
    BigFloat *one = fromI32(1, 4);
    BigFloat *two = fromI32(2, 4);
    BigFloat *negOne = fromI32(-1, 4);
    BigFloat *negTwo = fromI32(-2, 4);

    CHECK(bigFloatCmp(zero, zero, NULL) == CMP_EQ);
    CHECK(bigFloatCmp(zero, one, NULL) == CMP_LT);
    CHECK(bigFloatCmp(negOne, zero, NULL) == CMP_LT);
    CHECK(bigFloatCmp(one, two, NULL) == CMP_LT);
    CHECK(bigFloatCmp(two, one, NULL) == CMP_GT);
    CHECK(bigFloatCmp(negTwo, negOne, NULL) == CMP_LT);
    CHECK(bigFloatCmp(negOne, negTwo, NULL) == CMP_GT);

    // the same value at different precisions must compare equal.
    BigFloat *oneWide = fromI32(1, 8);
    CHECK(bigFloatCmp(one, oneWide, NULL) == CMP_EQ);
    freeBigFloat(oneWide);

    BigFloat *eight2 = fromI32(8, 2);
    BigFloat *eight4 = fromI32(8, 4);
    CHECK(bigFloatCmp(eight2, eight4, NULL) == CMP_EQ);
    freeBigFloat(eight2);
    freeBigFloat(eight4);

    BigFloat *eight = fromI32(8, 2);
    BigFloat *seven = fromI32(7, 4);
    CHECK(bigFloatCmp(eight, seven, NULL) == CMP_GT);
    CHECK(bigFloatCmp(seven, eight, NULL) == CMP_LT);
    freeBigFloat(eight);
    freeBigFloat(seven);

    freeBigFloat(zero);
    freeBigFloat(one);
    freeBigFloat(two);
    freeBigFloat(negOne);
    freeBigFloat(negTwo);
}

static void u128ToStr(unsigned __int128 value, char *out, size_t cap) {
    char   tmp[64];
    size_t n = 0;

    do {
        tmp[n++] = (char)('0' + (unsigned)(value % 10));
        value /= 10;
    } while (value);

    if (n + 1 > cap) {
        out[0] = '\0';
        return;
    }

    for (size_t i = 0; i < n; i++) {
        out[i] = tmp[n - 1 - i];
    }
    out[n] = '\0';
}

// Cross-check rounding of arbitrary 64-bit integers against a direct reference
// implementation for precision 2..64.
static void testRoundReference(void) {
    for (int i = 0; i < 2000; i++) {
        CalcError err = { 0 };

        int64_t  n    = (int64_t)nextRandom();
        uint32_t prec = 2u + (uint32_t)(nextRandom() % 63u);

        unsigned __int128 mag =
            n < 0 ? (unsigned __int128)(-(n + 1)) + 1 : (unsigned __int128)n;
        unsigned __int128 mantissa = 0;
        int64_t           exp      = 0;

        if (mag != 0) {
            int nbits = 0;
            for (unsigned __int128 t = mag; t; t >>= 1) nbits++;

            if (nbits <= (int)prec) {
                mantissa = mag << (prec - (uint32_t)nbits);
                exp      = -(int64_t)(prec - (uint32_t)nbits);
            } else {
                int shift = nbits - (int)prec;
                mantissa  = mag >> shift;

                unsigned __int128 rem =
                    mag & ((((unsigned __int128)1) << shift) - 1);
                unsigned __int128 half = ((unsigned __int128)1) << (shift - 1);
                if (rem > half || (rem == half && (mantissa & 1))) {
                    mantissa++;
                }

                exp = shift;
                if ((mantissa >> prec) != 0) {
                    mantissa >>= 1;
                    exp++;
                }
            }
        }

        char ns[32];
        snprintf(ns, sizeof ns, "%lld", (long long)n);

        BigInt *big = bigIntFromStr(ns, &err);
        CHECK(big != NULL);
        if (!big) continue;

        BigFloat *f = bigFloatFromBigInt(big, prec, &err);
        CHECK(f != NULL);
        if (f) {
            char want[64];
            u128ToStr(mantissa, want, sizeof want);

            char *got = bigIntToStr(f->mantissa, NULL);
            CHECK(f->sign == (n < 0 ? -1 : (n > 0 ? 1 : 0)));
            CHECK(f->prec == prec);
            CHECK(f->exp == exp);
            CHECK_STR(got, want);

            free(got);
            freeBigFloat(f);
        }

        freeBigInt(big);
    }
}

static void testRoot(void) {
    BigFloat *x = fromI32(4, 8);
    BigFloat *r = bigFloatRoot(x, 2, 8, NULL);
    checkFields(r, 1, 8, -6, "128");
    checkStr(r, "2");
    freeBigFloat(r);
    freeBigFloat(x);

    x = fromFraction("1", "4", 8);
    r = bigFloatRoot(x, 2, 8, NULL);
    checkFields(r, 1, 8, -8, "128");
    checkStr(r, "0.5");
    freeBigFloat(r);
    freeBigFloat(x);

    x = fromI32(8, 8);
    r = bigFloatRoot(x, 3, 8, NULL);
    checkFields(r, 1, 8, -6, "128");
    checkStr(r, "2");
    freeBigFloat(r);
    freeBigFloat(x);

    x = fromI32(27, 8);
    r = bigFloatRoot(x, 3, 8, NULL);
    checkFields(r, 1, 8, -6, "192");
    checkStr(r, "3");
    freeBigFloat(r);
    freeBigFloat(x);

    x = fromI32(-8, 8);
    r = bigFloatRoot(x, 3, 8, NULL);
    checkStr(r, "-2");
    freeBigFloat(r);
    freeBigFloat(x);

    x = fromI32(2, 64);
    r = bigFloatRoot(x, 2, 8, NULL);
    CHECK(r != NULL);
    if (r) {
        CHECK(r->prec == 8);
        checkStr(r, "1.414");
    }
    freeBigFloat(r);
    freeBigFloat(x);

    x = fromI32(0, 8);
    r = bigFloatRoot(x, 2, 8, NULL);
    checkFields(r, 0, 8, 0, "0");
    freeBigFloat(r);
    freeBigFloat(x);

    CalcError err = { 0 };
    x = fromI32(-4, 8);
    r = bigFloatRoot(x, 2, 8, &err);
    CHECK(r == NULL);
    CHECK(err.kind == ERR_UNDEFINED);
    freeBigFloat(r);
    freeBigFloat(x);

    err = (CalcError){ 0 };
    x = fromI32(4, 8);
    r = bigFloatRoot(x, 0, 8, &err);
    CHECK(r == NULL);
    CHECK(err.kind == ERR_UNDEFINED);
    freeBigFloat(r);
    freeBigFloat(x);
}

static void testPowU32(void) {
    BigFloat *x = fromI32(2, 8);
    BigFloat *r = bigFloatPowU32(x, 3, NULL);
    checkFields(r, 1, 8, -4, "128");
    checkStr(r, "8");
    freeBigFloat(r);

    r = bigFloatPowU32(x, 0, NULL);
    checkFields(r, 1, 8, -7, "128");
    checkStr(r, "1");
    freeBigFloat(r);

    r = bigFloatPowU32(x, 1, NULL);
    checkFields(r, 1, 8, -6, "128");
    freeBigFloat(r);
    freeBigFloat(x);

    x = fromI32(-2, 8);
    r = bigFloatPowU32(x, 3, NULL);
    checkStr(r, "-8");
    freeBigFloat(r);
    freeBigFloat(x);

    x = fromI32(0, 8);
    r = bigFloatPowU32(x, 2, NULL);
    checkFields(r, 0, 8, 0, "0");
    freeBigFloat(r);

    CalcError err = { 0 };
    r = bigFloatPowU32(x, 0, &err);
    CHECK(r == NULL);
    CHECK(err.kind == ERR_UNDEFINED);
    freeBigFloat(r);
    freeBigFloat(x);
}

static void testErrors(void) {    CalcError err = { 0 };

    BigFloat *x = bigFloatFromI32(1, BIGFLOAT_MIN_PREC - 1, &err);
    CHECK(x == NULL);
    CHECK(err.kind == ERR_UNDEFINED);
    freeBigFloat(x);

    err = (CalcError){ 0 };
    x = bigFloatFromI32(1, BIGFLOAT_MAX_PREC + 1, &err);
    CHECK(x == NULL);
    CHECK(err.kind == ERR_OVERFLOW);
    freeBigFloat(x);

    x = bigFloatFromI32(5, 4, NULL);
    CHECK(x != NULL);

    err = (CalcError){ 0 };
    BigFloat *r = bigFloatRound(x, BIGFLOAT_MIN_PREC - 1, RD_NEAREST_EVEN, &err);
    CHECK(r == NULL);
    CHECK(err.kind == ERR_UNDEFINED);
    freeBigFloat(r);

    r = bigFloatRound(x, 2, RD_NEAREST_EVEN, NULL);
    CHECK(r != NULL);
    checkFields(r, 1, 2, 1, "2");
    freeBigFloat(r);

    freeBigFloat(x);
    freeBigFloat(NULL);
}

int main(void) {
    testFromI32();
    testFromBigInt();
    testFromRational();
    testArithmetic();
    testFromStr();
    testToStr();
    testArithmeticErrors();
    testCloneNegAbs();
    testRound();
    testCmp();
    testRoundReference();
    testArithmeticAgainstRational();
    testRoundingAgainstRational();
    testRoot();
    testPowU32();
    testErrors();
    return calcTestReport("test_bigfloat");
}
