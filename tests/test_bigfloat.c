#include "test.h"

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
    testCloneNegAbs();
    testRound();
    testCmp();
    testRoundReference();
    testErrors();
    return calcTestReport("test_bigfloat");
}
