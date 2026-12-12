#include "test.h"

#include <num/rational.h>
#include <num/bigint.h>
#include <util/error.h>

static Rational *mk(const char *p, const char *q) {
    CalcError err = { 0 };
    BigInt *bp = bigIntFromStr(p, &err);
    BigInt *bq = (q && strcmp(q, "0") != 0) ? bigIntFromStr(q, &err) : NULL;
    CHECK(bp != NULL);
    Rational *r = rationalFrom(bp, bq, &err);
    freeBigInt(bp);
    freeBigInt(bq);
    return r;
}

// p/q as written on the command line, e.g. "1/3" or "5".
static Rational *fromStr(const char *s) {
    Rational *r = NULL;

    const char *slash = strchr(s, '/');
    if (!slash) {
        r = mk(s, NULL);
    } else {
        char num[64];
        size_t n = (size_t)(slash - s);
        CHECK(n < sizeof num);
        memcpy(num, s, n);
        num[n] = '\0';
        r = mk(num, slash + 1);
    }

    CHECK(r != NULL);
    return r;
}

static void checkVal(const Rational *x, const char *want) {
    CalcError err = { 0 };
    char *got = rationalToStr(x, &err);
    if (!got || strcmp(got, want) != 0) {
        fprintf(stderr, "  got \"%s\", want \"%s\"\n", got ? got : "(null)", want);
        CHECK(0);
    }
    free(got);
}

// the canonical form: p != NULL, p == 0 => q == NULL, q > 1, gcd(p, q) == 1
static void checkCanonical(const Rational *x) {
    CHECK(x->p != NULL);

    if (rationalIsZero(x)) {
        CHECK(x->q == NULL);
        CHECK(x->p->sign == 0);
        return;
    }

    if (!x->q) return;

    CHECK(x->q->sign > 0);
    CHECK(bigIntCmpU32(x->q, 1) == CMP_GT);

    CalcError err = { 0 };
    BigInt *g = bigIntGcd(x->p, x->q, &err);
    CHECK(g != NULL);
    if (g) CHECK(bigIntCmpU32(g, 1) == CMP_EQ);
    freeBigInt(g);
}

static void checkOp(const char *a, const char *b, char op, const char *want) {
    CalcError err = { 0 };
    Rational *x = fromStr(a), *y = fromStr(b), *r = NULL;

    switch (op) {
    case '+': r = rationalAdd(x, y, &err); break;
    case '-': r = rationalSub(x, y, &err); break;
    case '*': r = rationalMul(x, y, &err); break;
    case '/': r = rationalDiv(x, y, &err); break;
    }

    CHECK(r != NULL);
    if (r) {
        checkCanonical(r);
        CalcError e2 = { 0 };
        char *got = rationalToStr(r, &e2);
        if (!got || strcmp(got, want) != 0) {
            fprintf(stderr, "  %s %c %s = %s, want %s\n", a, op, b,
                    got ? got : "(null)", want);
            CHECK(0);
        }
        free(got);
        freeRational(r);
    }

    freeRational(x);
    freeRational(y);
}

static void testArithmetic(void) {
    // the expected strings are what a user sees, so 3/2 prints as 1.5 while
    // 5/6 keeps the fraction form.
    checkOp("1/2", "1/3", '+', "5/6");
    checkOp("1/2", "1/2", '+', "1");
    checkOp("1/2", "1", '+', "1.5");        // the right operand is an integer
    checkOp("1", "1/2", '+', "1.5");
    checkOp("1", "1", '+', "2");            // both operands are integers
    checkOp("0", "0", '+', "0");
    checkOp("-1/2", "1/2", '+', "0");
    checkOp("1/6", "1/3", '+', "0.5");
    checkOp("1/2", "1", '-', "-0.5");
    checkOp("1/2", "1/2", '-', "0");
    checkOp("1", "1/2", '-', "0.5");
    checkOp("-3/4", "-1/4", '-', "-0.5");
    checkOp("2/3", "3/4", '*', "0.5");
    checkOp("1/2", "3", '*', "1.5");
    checkOp("3", "1/2", '*', "1.5");
    checkOp("-1/2", "1/3", '*', "-1/6");
    checkOp("0", "5/7", '*', "0");
    checkOp("-3/4", "-4/3", '*', "1");
    checkOp("2/3", "4/9", '/', "1.5");
    checkOp("1/2", "1/3", '/', "1.5");
    checkOp("1", "3", '/', "1/3");
    checkOp("-1/2", "1/2", '/', "-1");
    checkOp("5", "5", '/', "1");
}

static void checkIntegerOp(const char *a, const char *b, char op, const char *want) {
    CalcError err = { 0 };
    Rational *x = fromStr(a), *y = fromStr(b), *r = NULL;

    switch (op) {
    case '+': r = rationalAdd(x, y, &err); break;
    case '-': r = rationalSub(x, y, &err); break;
    case '*': r = rationalMul(x, y, &err); break;
    }

    CHECK(r != NULL);
    if (r) {
        CHECK(r->q == NULL);
        checkCanonical(r);
        char *got = rationalToStr(r, &err);
        CHECK_STR(got, want);
        free(got);
        freeRational(r);
    }

    freeRational(x);
    freeRational(y);
}

static void testIntegerFastPath(void) {
    checkIntegerOp("123456789012345678901234567890",
                   "987654321098765432109876543210", '+',
                   "1111111110111111111011111111100");
    checkIntegerOp("987654321098765432109876543210",
                   "123456789012345678901234567890", '-',
                   "864197532086419753208641975320");
    checkIntegerOp("123456789012345678901234567890",
                   "987654321098765432109876543210", '-',
                   "-864197532086419753208641975320");
    checkIntegerOp("123456789012345678901234567890",
                   "987654321098765432109876543210", '*',
                   "121932631137021795226185032733622923332237463801111263526900");
    checkIntegerOp("-123456789012345678901234567890",
                   "987654321098765432109876543210", '*',
                   "-121932631137021795226185032733622923332237463801111263526900");
    checkIntegerOp("0", "0", '+', "0");
    checkIntegerOp("-5", "5", '+', "0");
}

static void testCanonical(void) {
    Rational *x = mk("2", "4");
    CHECK(x && x->q != NULL);
    checkVal(x, "0.5");
    checkCanonical(x);
    freeRational(x);

    x = mk("4", "2");
    CHECK(x && x->q == NULL);
    checkVal(x, "2");
    checkCanonical(x);
    freeRational(x);

    x = mk("-1", "-2");   // the sign belongs to the numerator
    CHECK(x && x->p->sign == 1);
    checkVal(x, "0.5");
    checkCanonical(x);
    freeRational(x);

    x = mk("1", "-2");
    CHECK(x && x->p->sign == -1);
    checkVal(x, "-0.5");
    checkCanonical(x);
    freeRational(x);

    x = mk("0", "7");     // zero has no denominator
    CHECK(x && x->q == NULL);
    checkVal(x, "0");
    checkCanonical(x);
    freeRational(x);

    CalcError err = { 0 };
    BigInt *p = bigIntFromStr("1", &err);
    BigInt *q = bigIntFromStr("0", &err);
    CHECK(rationalFrom(p, q, &err) == NULL);
    CHECK(err.kind == ERR_DIV_BY_ZERO);
    freeBigInt(p);
    freeBigInt(q);
}

static void testDivByZero(void) {
    CalcError err = { 0 };
    Rational *a = fromStr("1"), *z = fromStr("0");

    Rational *r = rationalDiv(a, z, &err);
    CHECK(r == NULL);
    CHECK(err.kind == ERR_DIV_BY_ZERO);
    freeRational(r);

    freeRational(a);
    freeRational(z);
}

static void testSign(void) {
    CalcError err = { 0 };

    Rational *x = fromStr("1/2");
    Rational *n = rationalNeg(x, &err);
    CHECK(n != NULL);
    if (n) { checkVal(n, "-0.5"); checkCanonical(n); }

    Rational *a = n ? rationalAbs(n, &err) : NULL;
    CHECK(a != NULL);
    if (a) { checkVal(a, "0.5"); checkCanonical(a); }

    freeRational(a);
    freeRational(n);
    freeRational(x);

    x = fromStr("-3");
    n = rationalNeg(x, &err);
    CHECK(n != NULL);
    if (n) { checkVal(n, "3"); checkCanonical(n); }
    freeRational(n);
    freeRational(x);

    x = fromStr("0");
    n = rationalNeg(x, &err);
    CHECK(n != NULL);
    if (n) {
        checkVal(n, "0");
        CHECK(n->q == NULL);
        CHECK(n->p->sign == 0);   // no negative zero
    }
    freeRational(n);
    freeRational(x);
}

static void testCmp(void) {
    struct { const char *a, *b; int want; } cases[] = {
        { "1/2", "1/3", CMP_GT },  { "1/3", "1/2", CMP_LT },
        { "1/2", "1/2", CMP_EQ },  { "2/4", "1/2", CMP_EQ },
        { "1", "1/2", CMP_GT },    { "1/2", "1", CMP_LT },
        { "-1/2", "-1/3", CMP_LT },{ "-1", "1", CMP_LT },
        { "1", "-1", CMP_GT },     { "0", "1/2", CMP_LT },
        { "0", "-1/2", CMP_GT },   { "0", "0", CMP_EQ },
        { "7", "13/2", CMP_GT },   { "13/2", "7", CMP_LT },
        { "1000000000000000000000/3", "1000000000000000000000/4", CMP_GT },
        { "1000000000000000000000/9", "1000000000000000000000/4", CMP_LT },
    };

    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        CalcError err = { 0 };
        Rational *a = fromStr(cases[i].a), *b = fromStr(cases[i].b);

        CompareResult got = rationalCmp(a, b, &err);
        if (got != cases[i].want) {
            fprintf(stderr, "  cmp(%s, %s) = %d, want %d\n", cases[i].a,
                    cases[i].b, (int)got, cases[i].want);
            CHECK(0);
        }
        CHECK(err.kind == ERR_NO_ERR);

        // antisymmetry
        CHECK(rationalCmp(b, a, &err) == -got);
        CHECK(rationalCmp(a, a, &err) == CMP_EQ);

        freeRational(a);
        freeRational(b);
    }
}

static void testPredicates(void) {
    CalcError err = { 0 };

    Rational *z = fromStr("0");
    CHECK(rationalIsZero(z) == 1);
    CHECK(rationalIsInteger(z) == 1);
    freeRational(z);

    Rational *i = fromStr("-42");
    CHECK(rationalIsZero(i) == 0);
    CHECK(rationalIsInteger(i) == 1);
    freeRational(i);

    Rational *f = fromStr("1/2");
    CHECK(rationalIsZero(f) == 0);
    CHECK(rationalIsInteger(f) == 0);
    freeRational(f);

    BigInt *b = bigIntFromStr("0", &err);
    Rational *r = rationalFromBigInt(b, &err);
    CHECK(r != NULL);
    if (r) {
        CHECK(rationalIsZero(r) == 1);
        CHECK(r->q == NULL);
    }
    freeRational(r);
    freeBigInt(b);
}

static void testStr(void) {
    struct { const char *in, *want; } cases[] = {
        { "0", "0" }, { "5", "5" }, { "0005", "5" }, { "-42", "-42" },
        { "1000000", "1000000" }, { "0.125", "0.125" }, { "0.1", "0.1" },
        { "0.5", "0.5" }, { "0.25", "0.25" }, { "1.5", "1.5" },
        { "12.34", "12.34" }, { ".5", "0.5" }, { "5.", "5" },
        { "0.000", "0" }, { "-0.125", "-0.125" }, { "1.10", "1.1" },
        { "0.000001", "0.000001" },
        { "0.3333333333333333", "0.3333333333333333" },
        { "123456789012345678901234567890.5", "123456789012345678901234567890.5" },
    };

    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        CalcError err = { 0 };
        Rational *r = rationalFromStr(cases[i].in, &err);
        CHECK(r != NULL);
        if (!r) continue;

        checkCanonical(r);
        char *got = rationalToStr(r, &err);
        CHECK_STR(got, cases[i].want);
        free(got);
        freeRational(r);
    }

    const char *bad[] = { "", "+", "-", ".", "1.2.3", "1e5", "1/3", "abc", " 1" };
    for (unsigned i = 0; i < sizeof bad / sizeof bad[0]; i++) {
        CalcError err = { 0 };
        Rational *r = rationalFromStr(bad[i], &err);
        CHECK(r == NULL);
        CHECK(err.kind == ERR_SYNTAX);
        freeRational(r);
    }
}

// the formatting rule: a denominator made of 2 and 5 gives a finite decimal,
// everything else stays a fraction.
static void testFormatRule(void) {
    struct { const char *a, *b, *want; } cases[] = {
        { "1", "2", "0.5" },       { "1", "3", "1/3" },
        { "2", "3", "2/3" },       { "1", "8", "0.125" },
        { "1", "20", "0.05" },     { "7", "20", "0.35" },
        { "-1", "4", "-0.25" },    { "1", "1024", "0.0009765625" },
        { "10", "3", "10/3" },     { "-5", "6", "-5/6" },
        { "1", "7", "1/7" },       { "3", "1", "3" },
        { "1", "999983", "1/999983" },
    };

    for (unsigned i = 0; i < sizeof cases / sizeof cases[0]; i++) {
        CalcError err = { 0 };
        Rational *a = fromStr(cases[i].a), *b = fromStr(cases[i].b);
        Rational *r = rationalDiv(a, b, &err);
        CHECK(r != NULL);
        if (r) {
            checkVal(r, cases[i].want);
            freeRational(r);
        }
        freeRational(a);
        freeRational(b);
    }
}

static void testCloneFree(void) {
    CalcError err = { 0 };
    Rational *x = fromStr("1/3");
    Rational *c = cloneRational(x, &err);
    CHECK(c != NULL);
    if (c) {
        CHECK(rationalCmp(x, c, &err) == CMP_EQ);
        checkVal(c, "1/3");
    }
    freeRational(c);
    freeRational(x);

    // zero and integer clones must not try to copy a missing denominator
    Rational *z = fromStr("0");
    Rational *zc = cloneRational(z, &err);
    CHECK(zc != NULL);
    if (zc) CHECK(zc->q == NULL);
    freeRational(zc);
    freeRational(z);

    Rational *i = fromStr("7");
    Rational *ic = cloneRational(i, &err);
    CHECK(ic != NULL);
    if (ic) { CHECK(ic->q == NULL); checkVal(ic, "7"); }
    freeRational(ic);
    freeRational(i);
}

int main(void) {
    testArithmetic();
    testIntegerFastPath();
    testCanonical();
    testDivByZero();
    testSign();
    testCmp();
    testPredicates();
    testStr();
    testFormatRule();
    testCloneFree();
    return calcTestReport("test_rational");
}
