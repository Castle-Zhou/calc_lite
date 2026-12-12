#include "test.h"

#include <num/bigint.h>
#include <num/rational.h>
#include <num/calcnum.h>
#include <util/error.h>

static CalcNum *makeRat(const char *p, const char *q) {
    CalcError err = { 0 };
    BigInt *bp = bigIntFromStr(p, &err);
    BigInt *bq = q ? bigIntFromStr(q, &err) : NULL;
    CHECK(bp != NULL);
    CHECK(!q || bq != NULL);

    Rational *r = (bp && (!q || bq)) ? rationalFrom(bp, bq, &err) : NULL;
    CHECK(r != NULL);

    CalcNum *res = r ? calcNumFromRational(r, &err) : NULL;
    CHECK(res != NULL);

    freeBigInt(bp);
    freeBigInt(bq);
    return res;
}

static CalcNum *makeFloat(const char *s, uint32_t prec) {
    CalcError err = { 0 };
    CalcNum *res = parseFloatFromStr(s, prec, &err);
    CHECK(res != NULL);
    return res;
}

static void checkFormat(const CalcNum *num, const char *want) {
    char *got = format(num, NULL);
    CHECK_STR(got, want);
    free(got);
}

static void checkFormatPrefix(const CalcNum *num, const char *prefix) {
    char *got = format(num, NULL);
    CHECK(got != NULL);
    if (got) {
        size_t len = strlen(got);
        if (strncmp(got, prefix, strlen(prefix)) != 0 || len == 0 ||
            got[len - 1] != 'd') {
            fprintf(stderr, "got \"%s\", want prefix \"%s\"...d\n", got, prefix);
            CHECK(0);
        }
    }
    free(got);
}

static void testKinds(void) {
    CalcNum *r = makeRat("1", "2");
    CHECK(r && r->kind == CALC_NUM_RATIONAL);
    checkFormat(r, "0.5");
    CHECK(calcNumIsZero(r) == 0);

    CalcNum *f = makeFloat("0.25", 8);
    CHECK(f && f->kind == CALC_NUM_FLOAT);
    checkFormat(f, "0.25d");
    CHECK(calcNumIsZero(f) == 0);
    if (f) CHECK(f->as.flt->prec == 8);

    CalcNum *rc = calcNumClone(r, NULL);
    CalcNum *fc = calcNumClone(f, NULL);
    CHECK(rc && rc->kind == CALC_NUM_RATIONAL);
    CHECK(fc && fc->kind == CALC_NUM_FLOAT);
    checkFormat(rc, "0.5");
    checkFormat(fc, "0.25d");

    calcNumFree(r);
    calcNumFree(f);
    calcNumFree(rc);
    calcNumFree(fc);

    r = makeRat("0", "1");
    f = makeFloat("0", 8);
    CHECK(r && calcNumIsZero(r));
    CHECK(f && calcNumIsZero(f));
    checkFormat(r, "0");
    checkFormat(f, "0d");
    calcNumFree(r);
    calcNumFree(f);

    calcNumFree(NULL);
}

static void testExactOps(void) {
    CalcNum *half = makeRat("1", "2");
    CalcNum *third = makeRat("1", "3");
    CalcNum *args[2] = { half, third };

    CalcNum *r = opAdd(args, 2, NULL);
    CHECK(r && r->kind == CALC_NUM_RATIONAL);
    checkFormat(r, "5/6");
    calcNumFree(r);

    r = opSub(args, 2, NULL);
    checkFormat(r, "1/6");
    calcNumFree(r);

    r = opMul(args, 2, NULL);
    checkFormat(r, "1/6");
    calcNumFree(r);

    r = opDiv(args, 2, NULL);
    checkFormat(r, "1.5");
    calcNumFree(r);

    r = opSub(args, 1, NULL);
    checkFormat(r, "-0.5");
    calcNumFree(r);

    r = opDiv(args, 1, NULL);
    checkFormat(r, "2");
    calcNumFree(r);

    calcNumFree(half);
    calcNumFree(third);
}

static void testMixedOps(void) {
    CalcNum *half = makeRat("1", "2");
    CalcNum *quarter = makeFloat("0.25", 8);
    CalcNum *args[2] = { half, quarter };

    CalcNum *r = opAdd(args, 2, NULL);
    CHECK(r && r->kind == CALC_NUM_FLOAT);
    checkFormat(r, "0.75d");
    if (r) CHECK(r->as.flt->prec == 8);
    calcNumFree(r);

    r = opDiv(args, 2, NULL);
    CHECK(r && r->kind == CALC_NUM_FLOAT);
    checkFormat(r, "2d");
    calcNumFree(r);

    CalcNum *halfWide = makeFloat("0.5", 16);
    CalcNum *wideArgs[2] = { quarter, halfWide };
    r = opAdd(wideArgs, 2, NULL);
    CHECK(r && r->kind == CALC_NUM_FLOAT);
    checkFormat(r, "0.75d");
    if (r) CHECK(r->as.flt->prec == 16);
    calcNumFree(r);

    r = opSub(args, 2, NULL);
    CHECK(r && r->kind == CALC_NUM_FLOAT);
    checkFormat(r, "0.25d");
    calcNumFree(r);

    r = opSub(&quarter, 1, NULL);
    CHECK(r && r->kind == CALC_NUM_FLOAT);
    checkFormat(r, "-0.25d");
    calcNumFree(r);

    r = opDiv(&quarter, 1, NULL);
    CHECK(r && r->kind == CALC_NUM_FLOAT);
    checkFormat(r, "4d");
    calcNumFree(r);

    // n-ary promotion uses the largest float precision before folding.
    CalcNum *eighth = makeFloat("0.125", 16);
    CalcNum *three[3] = { half, quarter, eighth };
    r = opAdd(three, 3, NULL);
    CHECK(r && r->kind == CALC_NUM_FLOAT);
    checkFormat(r, "0.875d");
    if (r) CHECK(r->as.flt->prec == 16);
    calcNumFree(r);

    calcNumFree(half);
    calcNumFree(quarter);
    calcNumFree(halfWide);
    calcNumFree(eighth);
}

static void testPow(void) {
    CalcNum *two = makeRat("2", "1");
    CalcNum *three = makeRat("3", "1");
    CalcNum *args[2] = { two, three };

    CalcNum *r = opPow(args, 2, NULL);
    CHECK(r && r->kind == CALC_NUM_RATIONAL);
    checkFormat(r, "8");
    calcNumFree(r);

    CalcNum *negTwo = makeRat("-2", "1");
    args[1] = negTwo;
    r = opPow(args, 2, NULL);
    checkFormat(r, "0.25");
    calcNumFree(r);

    CalcNum *twoF = makeFloat("2", 8);
    args[0] = twoF;
    args[1] = three;
    r = opPow(args, 2, NULL);
    CHECK(r && r->kind == CALC_NUM_FLOAT);
    checkFormat(r, "8d");
    calcNumFree(r);

    CalcNum *four = makeRat("4", "1");
    CalcNum *half = makeRat("1", "2");
    args[0] = four;
    args[1] = half;
    r = opPow(args, 2, NULL);
    CHECK(r && r->kind == CALC_NUM_RATIONAL);
    checkFormat(r, "2");
    calcNumFree(r);

    CalcNum *eight = makeRat("8", "1");
    CalcNum *third = makeRat("1", "3");
    args[0] = eight;
    args[1] = third;
    r = opPow(args, 2, NULL);
    CHECK(r && r->kind == CALC_NUM_RATIONAL);
    checkFormat(r, "2");
    calcNumFree(r);

    args[0] = two;
    args[1] = half;
    CalcError err = { 0 };
    r = opPow(args, 2, &err);
    CHECK(r && r->kind == CALC_NUM_FLOAT);
    if (r) checkFormatPrefix(r, "1.4142135623730950");
    calcNumFree(r);

    CalcNum *fourF = makeFloat("4", 8);
    args[0] = fourF;
    args[1] = half;
    r = opPow(args, 2, NULL);
    CHECK(r && r->kind == CALC_NUM_FLOAT);
    if (r) checkFormat(r, "2d");
    calcNumFree(r);

    CalcNum *negFour = makeRat("-4", "1");
    args[0] = negFour;
    args[1] = half;
    err = (CalcError){ 0 };
    r = opPow(args, 2, &err);
    CHECK(r == NULL);
    CHECK(err.kind == ERR_UNDEFINED);
    calcNumFree(r);

    calcNumFree(two);
    calcNumFree(three);
    calcNumFree(negTwo);
    calcNumFree(twoF);
    calcNumFree(half);
    calcNumFree(four);
    calcNumFree(eight);
    calcNumFree(third);
    calcNumFree(fourF);
    calcNumFree(negFour);
}

static void testErrors(void) {
    CalcNum *one = makeRat("1", "1");
    CalcNum *zeroF = makeFloat("0", 8);
    CalcNum *args[2] = { one, zeroF };

    CalcError err = { 0 };
    CalcNum *r = opDiv(args, 2, &err);
    CHECK(r == NULL);
    CHECK(err.kind == ERR_DIV_BY_ZERO);
    calcNumFree(r);

    err = (CalcError){ 0 };
    r = opDiv(&zeroF, 1, &err);
    CHECK(r == NULL);
    CHECK(err.kind == ERR_DIV_BY_ZERO);
    calcNumFree(r);

    calcNumFree(one);
    calcNumFree(zeroF);
}

int main(void) {
    testKinds();
    testExactOps();
    testMixedOps();
    testPow();
    testErrors();
    return calcTestReport("test_calcnum");
}
