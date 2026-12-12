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
    testErrorClasses();
    testNullError();
    testOwnership();
    return calcTestReport("test_expr");
}
