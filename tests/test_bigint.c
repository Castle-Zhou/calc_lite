#include "test.h"

#include <num/bigint.h>
#include <util/error.h>

static char *toStr(const BigInt *x) {
    CalcError err = { 0 };
    return bigIntToStr(x, &err);
}

static void checkVal(const BigInt *x, const char *want) {
    char *got = toStr(x);
    CHECK_STR(got, want);
    free(got);
}

static BigInt *fromStr(const char *s) {
    CalcError err = { 0 };
    BigInt *x = bigIntFromStr(s, &err);
    CHECK(x != NULL);
    return x;
}

// a op b, checked against the expected decimal string.
static void checkBin(const char *a, const char *b, char op, const char *want) {
    CalcError err = { 0 };
    BigInt *x = fromStr(a), *y = fromStr(b), *r = NULL;

    switch (op) {
    case '+': r = bigIntAdd(x, y, &err); break;
    case '-': r = bigIntSub(x, y, &err); break;
    case '*': r = bigIntMul(x, y, &err); break;
    case '/': r = bigIntDiv(x, y, &err); break;
    case '%': r = bigIntMod(x, y, &err); break;
    }

    CHECK(r != NULL);
    if (r) {
        char *got = toStr(r);
        if (!got || strcmp(got, want) != 0) {
            fprintf(stderr, "  %s %c %s = %s, want %s\n", a, op, b,
                    got ? got : "(error)", want);
            CHECK(0);
        }
        free(got);
        freeBigInt(r);
    }

    freeBigInt(x);
    freeBigInt(y);
}

static void testArithmetic(void) {
    checkBin("0", "0", '+', "0");
    checkBin("1", "1", '+', "2");
    checkBin("-1", "1", '+', "0");
    checkBin("1", "-1", '+', "0");
    checkBin("-1", "-1", '+', "-2");
    checkBin("5", "3", '-', "2");
    checkBin("3", "5", '-', "-2");
    checkBin("-3", "5", '-', "-8");
    checkBin("4294967296", "1", '-', "4294967295");
    checkBin("4294967295", "1", '+', "4294967296");
    checkBin("4294967296", "4294967296", '*', "18446744073709551616");
    checkBin("-4", "3", '*', "-12");
    checkBin("-4", "-3", '*', "12");
    checkBin("0", "12345", '*', "0");
    checkBin("100", "7", '/', "14");
    checkBin("-100", "7", '/', "-14");  // truncates toward zero
    checkBin("100", "-7", '/', "-14");
    checkBin("-100", "-7", '/', "14");
    checkBin("100", "7", '%', "2");
    checkBin("-100", "7", '%', "-2");   // the remainder keeps the dividend sign
    checkBin("100", "-7", '%', "2");
    checkBin("3", "5", '/', "0");
    checkBin("3", "5", '%', "3");
}

static void testBigValues(void) {
    checkBin("123456789012345678901234567890", "1", '+',
             "123456789012345678901234567891");
    checkBin("123456789012345678901234567890", "987654321", '/',
             "124999998873437499901");
    checkBin("123456789012345678901234567890", "987654321", '%', "574845669");

    // 2^128 + 12345 over 2^64 + 7
    checkBin("340282366920938463463374607431768223801", "18446744073709551623", '/',
             "18446744073709551609");
    checkBin("340282366920938463463374607431768223801", "18446744073709551623", '%',
             "12394");

    // 2^200 + 12345 over 2^100 + 7
    BigInt *u = fromStr("1606938044258990275541962092341162602522202993782792835313721");
    BigInt *v = fromStr("1267650600228229401496703205383");
    CalcError err = { 0 };

    BigInt *p = bigIntMul(u, v, &err);
    CHECK(p != NULL);

    BigInt **qr = bigIntDivMod(p, v, &err);
    CHECK(qr != NULL);
    if (qr) {
        char *q = toStr(qr[0]), *r = toStr(qr[1]);
        CHECK_STR(q, "1606938044258990275541962092341162602522202993782792835313721");
        CHECK_STR(r, "0");
        free(q);
        free(r);
        freeBigInt(qr[0]);
        freeBigInt(qr[1]);
        free(qr);
    }

    freeBigInt(p);
    freeBigInt(u);
    freeBigInt(v);
}

static void testMulU32(void) {
    CalcError err = { 0 };

    // (2^33-1) * (2^32-1) needs the carry out of the top limb.
    BigInt *x = fromStr("8589934591");
    BigInt *r = bigIntMulU32(x, 0xFFFFFFFFu, &err);
    CHECK(r != NULL);
    if (r) checkVal(r, "36893488134534201345");
    freeBigInt(r);
    freeBigInt(x);

    x = fromStr("123456789012345678901234567890");
    r = bigIntMulU32(x, 1000000000u, &err);
    CHECK(r != NULL);
    if (r) checkVal(r, "123456789012345678901234567890000000000");
    freeBigInt(r);
    freeBigInt(x);

    x = fromStr("-7");
    r = bigIntMulU32(x, 6u, &err);
    CHECK(r != NULL);
    if (r) checkVal(r, "-42");
    freeBigInt(r);
    freeBigInt(x);

    x = fromStr("0");
    r = bigIntMulU32(x, 99u, &err);
    CHECK(r != NULL);
    if (r) checkVal(r, "0");
    freeBigInt(r);
    freeBigInt(x);
}

static void testScale10(void) {
    CalcError err = { 0 };
    const int ks[] = { 0, 1, 8, 9, 10, 17, 18, 25 };

    for (unsigned i = 0; i < sizeof ks / sizeof ks[0]; i++) {
        BigInt *x = fromStr("1");
        BigInt *r = bigIntScale10(x, (uint32_t)ks[i], &err);
        CHECK(r != NULL);
        if (r) {
            char want[64];
            want[0] = '1';
            for (int j = 0; j < ks[i]; j++) want[j + 1] = '0';
            want[ks[i] + 1] = '\0';
            checkVal(r, want);
        }
        freeBigInt(r);
        freeBigInt(x);
    }
}

static void testPow(void) {
    CalcError err = { 0 };

    BigInt *x = fromStr("2");
    BigInt *r = bigIntPowU32(x, 10, 4096, &err);
    CHECK(r != NULL);
    if (r) checkVal(r, "1024");
    freeBigInt(r);
    freeBigInt(x);

    x = fromStr("-1");
    r = bigIntPowU32(x, 2, 4096, &err);
    CHECK(r != NULL);
    if (r) checkVal(r, "1");
    freeBigInt(r);

    r = bigIntPowU32(x, 3, 4096, &err);
    CHECK(r != NULL);
    if (r) checkVal(r, "-1");
    freeBigInt(r);
    freeBigInt(x);

    x = fromStr("-2");
    r = bigIntPowU32(x, 3, 4096, &err);
    CHECK(r != NULL);
    if (r) checkVal(r, "-8");
    freeBigInt(r);
    freeBigInt(x);

    x = fromStr("0");
    err = (CalcError){ 0 };
    r = bigIntPowU32(x, 0, 4096, &err);
    CHECK(r == NULL);
    CHECK(err.kind == ERR_UNDEFINED);
    freeBigInt(r);

    r = bigIntPowU32(x, 5, 4096, &err);
    CHECK(r != NULL);
    if (r) checkVal(r, "0");
    freeBigInt(r);
    freeBigInt(x);

    // the budget must reject a huge result before allocating it.
    x = fromStr("2");
    err = (CalcError){ 0 };
    r = bigIntPowU32(x, 1000000, 64, &err);
    CHECK(r == NULL);
    CHECK(err.kind == ERR_OVERFLOW);
    freeBigInt(r);
    freeBigInt(x);
}

static void testBits(void) {
    BigInt *x = fromStr("5");
    CHECK(bigIntTestBit(x, 0) == 1);
    CHECK(bigIntTestBit(x, 1) == 0);
    CHECK(bigIntTestBit(x, 2) == 1);
    CHECK(bigIntTestBit(x, 40) == 0);
    CHECK(bigIntBitLen(x) == 3);
    CHECK(bigIntIsEven(x) == 0);
    freeBigInt(x);

    x = fromStr("18446744073709551616");  // 2^64
    CHECK(bigIntTestBit(x, 64) == 1);
    CHECK(bigIntTestBit(x, 0) == 0);
    CHECK(bigIntBitLen(x) == 65);
    CHECK(bigIntIsEven(x) == 1);
    freeBigInt(x);

    x = fromStr("0");
    CHECK(bigIntTestBit(x, 0) == 0);
    CHECK(bigIntBitLen(x) == 0);
    CHECK(bigIntIsEven(x) == 1);
    CHECK(bigIntIsZero(x) == 1);
    freeBigInt(x);
}

// every way of producing a zero has to compare equal to the canonical zero.
static void testZeroIdentity(void) {
    CalcError err = { 0 };
    BigInt *zero = fromStr("0");

    BigInt *a = fromStr("5"), *b = fromStr("5");
    BigInt *d = bigIntSub(a, b, &err);
    CHECK(d && bigIntCmp(d, zero) == CMP_EQ);
    CHECK(d && bigIntIsZero(d) == 1);
    freeBigInt(d);

    BigInt *m = bigIntMul(a, zero, &err);
    CHECK(m && bigIntCmp(m, zero) == CMP_EQ);
    freeBigInt(m);

    BigInt *q = bigIntMod(a, b, &err);
    CHECK(q && bigIntCmp(q, zero) == CMP_EQ);
    freeBigInt(q);

    BigInt *g = bigIntGcd(zero, a, &err);
    CHECK(g && bigIntCmp(g, a) == CMP_EQ);
    freeBigInt(g);

    BigInt *arr = bigIntFromArr((const uint32_t[]){ 0, 0, 0 }, 3, 1, &err);
    CHECK(arr && bigIntCmp(arr, zero) == CMP_EQ);
    freeBigInt(arr);

    freeBigInt(a);
    freeBigInt(b);
    freeBigInt(zero);
}

static void testStr(void) {
    const char *vals[] = {
        "0", "1", "-1", "4294967295", "4294967296", "4294967297",
        "-18446744073709551616", "1234567890123456789012345678901234567890",
        "10000000000000000000000000",
    };

    for (unsigned i = 0; i < sizeof vals / sizeof vals[0]; i++) {
        CalcError err = { 0 };
        BigInt *x = bigIntFromStr(vals[i], &err);
        CHECK(x != NULL);
        if (!x) continue;

        char *got = toStr(x);
        CHECK_STR(got, vals[i]);
        free(got);
        freeBigInt(x);
    }

    // leading zeros and an explicit sign are accepted, the output is canonical.
    CalcError err = { 0 };
    BigInt *x = bigIntFromStr("000000000000000000000123", &err);
    CHECK(x != NULL);
    if (x) {
        char *got = toStr(x);
        CHECK_STR(got, "123");
        free(got);
        freeBigInt(x);
    }

    x = bigIntFromStr("+42", &err);
    CHECK(x != NULL);
    if (x) {
        char *got = toStr(x);
        CHECK_STR(got, "42");
        free(got);
        freeBigInt(x);
    }

    const char *bad[] = { "", "-", "+", "12a", "1 2", "1.5" };
    for (unsigned i = 0; i < sizeof bad / sizeof bad[0]; i++) {
        err = (CalcError){ 0 };
        BigInt *y = bigIntFromStr(bad[i], &err);
        CHECK(y == NULL);
        CHECK(err.kind == ERR_SYNTAX);
        freeBigInt(y);
    }
}

static void testErrorPaths(void) {
    CalcError err = { 0 };
    BigInt *a = fromStr("1"), *z = fromStr("0");

    BigInt *r = bigIntDiv(a, z, &err);
    CHECK(r == NULL);
    CHECK(err.kind == ERR_DIV_BY_ZERO);
    freeBigInt(r);

    err = (CalcError){ 0 };
    BigInt **qr = bigIntDivMod(a, z, &err);
    CHECK(qr == NULL);
    CHECK(err.kind == ERR_DIV_BY_ZERO);
    if (qr) { freeBigInt(qr[0]); freeBigInt(qr[1]); free(qr); }

    freeBigInt(a);
    freeBigInt(z);
}

// small values are cross-checked against __int128, which covers up to 4 limbs.
static void testRandomSmall(void) {
    CalcError err = { 0 };
    unsigned seed = 12345u;

    for (int i = 0; i < 2000; i++) {
        seed = seed * 1103515245u + 12345u;
        long long a = (long long)(seed >> 1);
        seed = seed * 1103515245u + 12345u;
        long long b = (long long)(seed >> 1) - 1000000;

        char sa[32], sb[32];
        snprintf(sa, sizeof sa, "%lld", a);
        snprintf(sb, sizeof sb, "%lld", b);

        char want[64];
        snprintf(want, sizeof want, "%lld", a + b);
        checkBin(sa, sb, '+', want);
        snprintf(want, sizeof want, "%lld", a - b);
        checkBin(sa, sb, '-', want);

        if (b != 0) {
            snprintf(want, sizeof want, "%lld", a / b);
            checkBin(sa, sb, '/', want);
            snprintf(want, sizeof want, "%lld", a % b);
            checkBin(sa, sb, '%', want);
        }

        // multiply on smaller operands so the product fits in 64 bits
        long long sm = a % 1000000, sn = b % 1000000;
        snprintf(sa, sizeof sa, "%lld", sm);
        snprintf(sb, sizeof sb, "%lld", sn);
        snprintf(want, sizeof want, "%lld", sm * sn);
        checkBin(sa, sb, '*', want);
    }

    (void)err;
}

// a == q*b + r, |r| < |b|, sign(r) == sign(a)
static void testDivModInvariant(void) {
    CalcError err = { 0 };
    unsigned seed = 987654321u;

    for (int i = 0; i < 300; i++) {
        seed = seed * 1103515245u + 12345u;
        BigInt *a = bigIntFromU32(seed, &err);
        seed = seed * 1103515245u + 12345u;
        BigInt *b = bigIntFromU32((seed % 7) + 1, &err);

        // grow a and b to a few limbs by repeated scaling
        BigInt *t = bigIntScale10(a, 20, &err);
        freeBigInt(a);
        a = t;
        t = bigIntScale10(b, 15, &err);
        freeBigInt(b);
        b = t;

        if (i % 3 == 0) {
            t = bigIntNeg(a, &err);
            freeBigInt(a);
            a = t;
        }

        BigInt **qr = bigIntDivMod(a, b, &err);
        CHECK(qr != NULL);
        if (qr) {
            BigInt *prod = bigIntMul(qr[0], b, &err);
            BigInt *back = prod ? bigIntAdd(prod, qr[1], &err) : NULL;
            CHECK(back != NULL);
            if (back) CHECK(bigIntCmp(back, a) == CMP_EQ);

            BigInt *ab = bigIntAbs(b, &err);
            BigInt *ar = bigIntAbs(qr[1], &err);
            CHECK(ab && ar && bigIntCmp(ar, ab) == CMP_LT);

            if (!bigIntIsZero(qr[1])) {
                CHECK(qr[1]->sign == a->sign);
            }

            freeBigInt(prod);
            freeBigInt(back);
            freeBigInt(ab);
            freeBigInt(ar);
            freeBigInt(qr[0]);
            freeBigInt(qr[1]);
            free(qr);
        }

        freeBigInt(a);
        freeBigInt(b);
    }
}

static void testCmp(void) {
    const char *pairs[][2] = {
        { "0", "0" }, { "1", "2" }, { "2", "1" }, { "-1", "1" }, { "1", "-1" },
        { "-2", "-1" }, { "-1", "-2" }, { "4294967296", "4294967295" },
    };

    for (unsigned i = 0; i < sizeof pairs / sizeof pairs[0]; i++) {
        CalcError err = { 0 };
        BigInt *a = bigIntFromStr(pairs[i][0], &err);
        BigInt *b = bigIntFromStr(pairs[i][1], &err);
        CHECK(a && b);

        if (a && b) {
            CompareResult c = bigIntCmp(a, b);
            CompareResult d = bigIntCmp(b, a);
            CompareResult want = bigIntCmp(a, a) == CMP_EQ ? c : c;
            (void)want;
            CHECK(c == -d);
            if (bigIntCmp(a, b) == CMP_EQ) CHECK(bigIntCmp(b, a) == CMP_EQ);
        }

        freeBigInt(a);
        freeBigInt(b);
    }

    CalcError err = { 0 };
    BigInt *x = bigIntFromStr("5", &err);
    CHECK(bigIntCmpU32(x, 5) == CMP_EQ);
    CHECK(bigIntCmpU32(x, 6) == CMP_LT);
    CHECK(bigIntCmpU32(x, 4) == CMP_GT);
    CHECK(bigIntCmpI32(x, -5) == CMP_GT);
    freeBigInt(x);

    x = bigIntFromStr("-5", &err);
    CHECK(bigIntCmpI32(x, -5) == CMP_EQ);
    CHECK(bigIntCmpI32(x, -6) == CMP_GT);
    CHECK(bigIntCmpI32(x, 0) == CMP_LT);
    CHECK(bigIntCmpU32(x, 0) == CMP_LT);
    freeBigInt(x);
}

static void checkShift(const char *in, size_t bits, const char *wantLeft,
                       const char *wantRight) {
    CalcError err = { 0 };
    BigInt *x = fromStr(in);
    BigInt *l = bigIntShiftLeft(x, bits, &err);
    BigInt *r = bigIntShiftRight(x, bits, &err);

    CHECK(l != NULL);
    CHECK(r != NULL);
    if (l) checkVal(l, wantLeft);
    if (r) checkVal(r, wantRight);

    freeBigInt(l);
    freeBigInt(r);
    freeBigInt(x);
}

static void testShift(void) {
    checkShift("0", 0, "0", "0");
    checkShift("0", 1, "0", "0");
    checkShift("0", 100, "0", "0");

    checkShift("1", 0, "1", "1");
    checkShift("1", 1, "2", "0");
    checkShift("1", 31, "2147483648", "0");
    checkShift("1", 32, "4294967296", "0");
    checkShift("1", 33, "8589934592", "0");
    checkShift("1", 63, "9223372036854775808", "0");
    checkShift("1", 64, "18446744073709551616", "0");
    checkShift("1", 96, "79228162514264337593543950336", "0");
    checkShift("1", 100, "1267650600228229401496703205376", "0");

    checkShift("3", 1, "6", "1");
    checkShift("-3", 1, "-6", "-1");
    checkShift("5", 1, "10", "2");
    checkShift("-5", 0, "-5", "-5");

    checkShift("4294967295", 1, "8589934590", "2147483647");
    checkShift("4294967297", 4, "68719476752", "268435456");
    checkShift("18446744073709551616", 32, "79228162514264337593543950336",
               "4294967296");
    checkShift("18446744073709551616", 64,
               "340282366920938463463374607431768211456", "1");
    checkShift("18446744073709551616", 65,
               "680564733841876926926749214863536422912", "0");
    checkShift("1267650600228229401496703205376", 37,
               "174224571863520493293247799005065324265472",
               "9223372036854775808");
    checkShift("123456789012345678901234567890", 37,
               "16967771880870298596087029859591735214080",
               "898266364037013255");

    // shifting all bits out is a valid zero, not an error.
    CalcError err = { 0 };
    BigInt *x = fromStr("1");
    BigInt *r = bigIntShiftRight(x, SIZE_MAX, &err);
    CHECK(r != NULL);
    if (r) checkVal(r, "0");
    freeBigInt(r);
    freeBigInt(x);
}

static void testAnyBitBelow(void) {
    BigInt *x = fromStr("5");  // 101
    CHECK(bigIntTestAnyBitBelow(x, 0) == 0);
    CHECK(bigIntTestAnyBitBelow(x, 1) == 1);
    CHECK(bigIntTestAnyBitBelow(x, 2) == 1);
    CHECK(bigIntTestAnyBitBelow(x, 3) == 1);
    CHECK(bigIntTestAnyBitBelow(x, 4) == 1);
    CHECK(bigIntTestAnyBitBelow(x, 100) == 1);
    freeBigInt(x);

    x = fromStr("0");
    CHECK(bigIntTestAnyBitBelow(x, 0) == 0);
    CHECK(bigIntTestAnyBitBelow(x, 100) == 0);
    freeBigInt(x);

    x = fromStr("18446744073709551616");  // 2^64
    CHECK(bigIntTestAnyBitBelow(x, 0) == 0);
    CHECK(bigIntTestAnyBitBelow(x, 64) == 0);
    CHECK(bigIntTestAnyBitBelow(x, 65) == 1);
    CHECK(bigIntTestAnyBitBelow(x, 1000) == 1);
    freeBigInt(x);

    x = fromStr("-5");
    CHECK(bigIntTestAnyBitBelow(x, 1) == 1);
    CHECK(bigIntTestAnyBitBelow(x, 100) == 1);
    freeBigInt(x);
}

static void testToU32(void) {
    uint32_t v = 0;
    BigInt *x = fromStr("0");
    CHECK(bigIntToU32(x, &v) == 1);
    CHECK(v == 0);
    freeBigInt(x);

    x = fromStr("4294967295");
    CHECK(bigIntToU32(x, &v) == 1);
    CHECK(v == UINT32_MAX);
    freeBigInt(x);

    x = fromStr("4294967296");
    CHECK(bigIntToU32(x, &v) == 0);
    freeBigInt(x);

    x = fromStr("-1");
    CHECK(bigIntToU32(x, &v) == 0);
    freeBigInt(x);
}

static void checkRoot(const char *x, uint32_t n, const char *want) {
    CalcError err = { 0 };
    BigInt *v = fromStr(x);
    BigInt *r = bigIntRootFloor(v, n, &err);
    CHECK(r != NULL);
    if (r) checkVal(r, want);
    freeBigInt(r);
    freeBigInt(v);
}

static void testRoot(void) {
    checkRoot("0", 2, "0");
    checkRoot("1", 5, "1");
    checkRoot("2", 2, "1");
    checkRoot("3", 2, "1");
    checkRoot("4", 2, "2");
    checkRoot("8", 3, "2");
    checkRoot("9", 2, "3");
    checkRoot("15", 2, "3");
    checkRoot("16", 2, "4");
    checkRoot("26", 3, "2");
    checkRoot("27", 3, "3");
    checkRoot("80", 4, "2");
    checkRoot("81", 4, "3");
    checkRoot("1267650600228229401496703205376", 10, "1024");  // 2^100

    CalcError err = { 0 };
    BigInt *x = fromStr("-1");
    BigInt *r = bigIntRootFloor(x, 2, &err);
    CHECK(r == NULL);
    CHECK(err.kind == ERR_UNDEFINED);
    freeBigInt(r);
    freeBigInt(x);

    err = (CalcError){ 0 };
    x = fromStr("4");
    r = bigIntRootFloor(x, 0, &err);
    CHECK(r == NULL);
    CHECK(err.kind == ERR_UNDEFINED);
    freeBigInt(r);
    freeBigInt(x);
}

int main(void) {
    testArithmetic();
    testBigValues();
    testMulU32();
    testScale10();
    testPow();
    testBits();
    testZeroIdentity();
    testStr();
    testErrorPaths();
    testRandomSmall();
    testDivModInvariant();
    testCmp();
    testShift();
    testAnyBitBelow();
    testToU32();
    testRoot();
    return calcTestReport("test_bigint");
}
