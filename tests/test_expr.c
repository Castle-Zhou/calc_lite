#include "test.h"

#include <calc.h>
#include <num/calcnum.h>
#include <util/error.h>

// end-to-end: parse, evaluate and format a whole expression.
static void checkExpr(const char *expr, const char *want) {
    CalcError err = { 0 };
    CalcNum *res = calculate(expr, &err);

    if (!res) {
        fprintf(stderr, "  \"%s\": unexpected error %s\n", expr,
                calcErrorStr(err.kind));
        CHECK(0);
        return;
    }

    char *got = format(res, &err);
    if (!got || strcmp(got, want) != 0) {
        fprintf(stderr, "  \"%s\" = %s, want %s\n", expr, got ? got : "(error)",
                want);
        CHECK(0);
    }

    free(got);
    calcNumFree(res);
}

static void checkExprError(const char *expr, CalcErrorKind want) {
    CalcError err = { 0 };
    CalcNum *res = calculate(expr, &err);

    CHECK(res == NULL);
    if (res) calcNumFree(res);

    if (err.kind != want) {
        fprintf(stderr, "  \"%s\": error %s, want %s\n", expr,
                calcErrorStr(err.kind), calcErrorStr(want));
        CHECK(0);
    }
}

static void checkExprPrec(const char *expr, uint32_t prec, const char *want) {
    CalcError err = { 0 };
    CalcNum *res = calculateWithPrec(expr, prec, &err);

    if (!res) {
        fprintf(stderr, "  \"%s\": unexpected error %s\n", expr,
                calcErrorStr(err.kind));
        CHECK(0);
        return;
    }

    char *got = format(res, &err);
    if (!got || strcmp(got, want) != 0) {
        fprintf(stderr, "  \"%s\" = %s, want %s\n", expr, got ? got : "(error)",
                want);
        CHECK(0);
    }

    free(got);
    calcNumFree(res);
}

static void checkExprPrefix(const char *expr, const char *prefix) {
    CalcError err = { 0 };
    CalcNum *res = calculate(expr, &err);

    if (!res) {
        fprintf(stderr, "  \"%s\": unexpected error %s\n", expr,
                calcErrorStr(err.kind));
        CHECK(0);
        return;
    }

    char *got = format(res, &err);
    CHECK(got != NULL);
    if (got) {
        size_t len = strlen(got);
        if (strncmp(got, prefix, strlen(prefix)) != 0 ||
            len == 0 || got[len - 1] != 'd') {
            fprintf(stderr, "  \"%s\" = %s, want prefix %s...d\n", expr, got,
                    prefix);
            CHECK(0);
        }
    }

    free(got);
    calcNumFree(res);
}

static void testIntegers(void) {
    checkExpr("0", "0");
    checkExpr("1", "1");
    checkExpr("1+1", "2");
    checkExpr("3/1", "3");
    checkExpr("-5", "-5");
    checkExpr("--5", "5");
    checkExpr("2+3*4", "14");
    checkExpr("(2+3)*4", "20");
    checkExpr("1-2-3-4", "-8");
    checkExpr("100/8", "12.5");
    checkExpr("123456789012345678901234567890+1",
              "123456789012345678901234567891");
    checkExpr("99999999999999999999*99999999999999999999",
              "9999999999999999999800000000000000000001");
}

static void testExactFractions(void) {
    checkExpr("1/3", "1/3");
    checkExpr("1/3+1/3", "2/3");
    checkExpr("1/3*3", "1");
    checkExpr("(1/3)*3", "1");
    checkExpr("3/4*4/3", "1");
    checkExpr("1/3-1/3", "0");
    checkExpr("1/(1/3)", "3");
    checkExpr("1/7", "1/7");
    checkExpr("2/6", "1/3");
    checkExpr("1/999983", "1/999983");
    checkExpr("1/2/1/3", "1/6");
    checkExpr("2*3/4", "1.5");
    checkExpr("7/2", "3.5");
    checkExpr("10/4", "2.5");
    checkExpr("-(1/3)", "-1/3");
    checkExpr("-1/2-1/2", "-1");
    checkExpr("1/3+1/6", "0.5");
}

static void testDecimals(void) {
    checkExpr("0.5", "0.5");
    checkExpr("0.125", "0.125");
    checkExpr("1000000.0", "1000000");
    checkExpr("0.000", "0");
    checkExpr(".5", "0.5");
    checkExpr("5.", "5");
    checkExpr("0.000001", "0.000001");
    checkExpr("1/1000", "0.001");

    // the reason for exact arithmetic: no binary rounding noise
    checkExpr("0.1+0.2", "0.3");
    checkExpr("0.1*0.2", "0.02");
    checkExpr("0.1*3", "0.3");
    checkExpr("0.5*0.5", "0.25");
    checkExpr("1.5+2.5", "4");
    checkExpr("2.5*4", "10");
    checkExpr("0.3333333333333333", "0.3333333333333333");
}

static void testErrors(void) {
    checkExprError("1/0", ERR_DIV_BY_ZERO);
    checkExprError("1/(1-1)", ERR_DIV_BY_ZERO);
    checkExprError("1/", ERR_SYNTAX);
    checkExprError("(1+2", ERR_SYNTAX);
    checkExprError("1+", ERR_SYNTAX);
    checkExprError("", ERR_SYNTAX);

    checkExprError("1d/0d", ERR_DIV_BY_ZERO);
    checkExprError("1e3", ERR_INVALID_CHARACTER);
    checkExprError("1.5e-2", ERR_INVALID_CHARACTER);
    checkExprError("1e1000001d", ERR_OVERFLOW);
}

static void testFloats(void) {
    checkExpr("1.01d + 2", "3.01d");
    checkExpr("1e-1d", "0.1d");

    checkExprPrec("1d+2d", 8, "3d");
    checkExprPrec("1/2+0.25d", 8, "0.75d");
    checkExprPrec("1d/3d", 8, "0.334d");
    checkExprPrec("1e3d", 8, "1000d");
    checkExprPrec("1d+1", 8, "2d");
    checkExprPrec("1.5d*2", 8, "3d");
    checkExprPrec("1e-1d", 8, "0.1d");
    checkExprPrec("2d^(1/2)", 8, "1.414d");
    checkExprPrec("4d^(1/2)", 8, "2d");
}

static void testPrecisionErrors(void) {
    CalcError err = { 0 };
    CalcNum *res = calculateWithPrec("1+1", BIGFLOAT_MIN_PREC - 1, &err);
    CHECK(res == NULL);
    CHECK(err.kind == ERR_UNDEFINED);
    calcNumFree(res);

    err = (CalcError){ 0 };
    res = calculateWithPrec("1+1", BIGFLOAT_MAX_PREC + 1, &err);
    CHECK(res == NULL);
    CHECK(err.kind == ERR_OVERFLOW);
    calcNumFree(res);
}

static void testPowers(void) {
    checkExpr("2^3", "8");
    checkExpr("2^0", "1");
    checkExpr("2^-2", "0.25");
    checkExpr("(-2)^3", "-8");
    checkExpr("(-2)^-3", "-0.125");
    checkExpr("2^3^2", "512");
    checkExpr("-2^2", "-4");
    checkExpr("2*3^2", "18");
    checkExpr("(1/2)^3", "0.125");
    checkExpr("(1/2)^-2", "4");
    checkExpr("0^2", "0");
    checkExpr("2d^3", "8d");
    checkExpr("2d^-2", "0.25d");
    checkExpr("2d^0", "1d");

    // rational exponents that stay in Q
    checkExpr("4^(1/2)", "2");
    checkExpr("8^(1/3)", "2");
    checkExpr("(4/9)^(1/2)", "2/3");
    checkExpr("(8/27)^(2/3)", "4/9");
    checkExpr("4^(-1/2)", "0.5");
    checkExpr("(1/4)^(-1/2)", "2");
    checkExpr("9^(3/2)", "27");
    checkExpr("(-8)^(1/3)", "-2");
    checkExpr("(-8)^(2/3)", "4");
    checkExpr("(-8)^(-1/3)", "-0.5");
    checkExpr("(-1)^(1/3)", "-1");
    checkExpr("(-1)^(2/3)", "1");
    checkExpr("1^(1/2)", "1");
    checkExpr("0^(1/2)", "0");

    checkExprError("0^0", ERR_UNDEFINED);
    checkExprError("0^-1", ERR_DIV_BY_ZERO);
    checkExprError("(-4)^(1/2)", ERR_UNDEFINED);
    checkExprError("0^(-1/2)", ERR_DIV_BY_ZERO);

    checkExprPrefix("2^(1/2)", "1.4142135623730950");
    checkExprPrefix("2^(1/3)", "1.2599210498948731");
    checkExprPrefix("2^(-1/2)", "0.7071067811865475");
    checkExprPrefix("2^(3/2)", "2.8284271247461900");
    checkExprPrefix("(-2)^(1/3)", "-1.2599210498948731");
    checkExprPrefix("(-2)^(2/3)", "1.5874010519681994");
}

static void testNullError(void) {
    // the error slot is optional; failing paths must not touch it.
    CalcNum *res = calculate("1/0", NULL);
    CHECK(res == NULL);
    if (res) calcNumFree(res);

    res = calculate("1/0+", NULL);
    CHECK(res == NULL);
    if (res) calcNumFree(res);

    res = calculate("1+2", NULL);
    CHECK(res != NULL);
    if (res) calcNumFree(res);
}

static void testOwnership(void) {
    // the same expression many times, so a leak or a double free shows up
    for (int i = 0; i < 200; i++) {
        CalcError err = { 0 };
        CalcNum *res = calculate("1/3+1/6-1/2", &err);
        CHECK(res != NULL);
        if (res) {
            char *s = format(res, &err);
            CHECK_STR(s, "0");
            free(s);
            calcNumFree(res);
        }
    }

    // a failing evaluation must not leak its operands
    for (int i = 0; i < 200; i++) {
        CalcError err = { 0 };
        CalcNum *res = calculate("1/0+1/3", &err);
        CHECK(res == NULL);
        if (res) calcNumFree(res);
    }
}

static void checkErrorClass(CalcErrorKind kind, CalcErrorClass want) {
    CalcErrorClass got = calcErrorClass(kind);
    if (got != want) {
        fprintf(stderr, "  error %d: class %d, want %d\n", (int)kind, (int)got,
                (int)want);
        CHECK(0);
    }

    // the numeric code lives in the hundred that matches its class
    if (want != ERR_CLASS_NONE) {
        CHECK((int)kind / 100 == (int)want);
    }
}

static void testErrorClasses(void) {
    checkErrorClass(ERR_NO_ERR, ERR_CLASS_NONE);
    checkErrorClass(ERR_INVALID_CHARACTER, ERR_CLASS_INPUT);
    checkErrorClass(ERR_SYNTAX, ERR_CLASS_INPUT);
    checkErrorClass(ERR_TOO_LONG, ERR_CLASS_INPUT);
    checkErrorClass(ERR_NO_OPERAND, ERR_CLASS_INPUT);
    checkErrorClass(ERR_DIV_BY_ZERO, ERR_CLASS_CALC);
    checkErrorClass(ERR_UNDEFINED, ERR_CLASS_CALC);
    checkErrorClass(ERR_OVERFLOW, ERR_CLASS_CALC);
    checkErrorClass(ERR_OUT_OF_MEMORY, ERR_CLASS_RUNTIME);
    checkErrorClass(ERR_INVALID_ARITY, ERR_CLASS_RUNTIME);
}

int main(void) {
    testIntegers();
    testExactFractions();
    testDecimals();
    testErrors();
    testFloats();
    testPrecisionErrors();
    testPowers();
    testErrorClasses();
    testNullError();
    testOwnership();
    return calcTestReport("test_expr");
}
