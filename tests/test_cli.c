#include "test.h"

#include <cli.h>

static void readAll(FILE *stream, char *buf, size_t cap) {
    fflush(stream);
    rewind(stream);
    size_t n = fread(buf, 1, cap - 1, stream);
    buf[n] = '\0';
}

// run one expression against a pair of temp streams and read both back.
static int runCaptured(const char *input, char *out, size_t outCap, char *err,
                       size_t errCap) {
    FILE *outStream = tmpfile();
    FILE *errStream = tmpfile();
    CHECK(outStream != NULL);
    CHECK(errStream != NULL);
    if (!outStream || !errStream) {
        if (outStream) fclose(outStream);
        if (errStream) fclose(errStream);
        out[0] = '\0';
        err[0] = '\0';
        return -1;
    }

    RunStatus code = evalAndPrint(input, outStream, errStream);
    readAll(outStream, out, outCap);
    readAll(errStream, err, errCap);
    fclose(outStream);
    fclose(errStream);
    return code;
}

static void testExitCodes(void) {
    CHECK(RUN_OK == 0);
    CHECK(RUN_INPUT_ERROR == 1);
    CHECK(RUN_CALC_ERROR == 2);
    CHECK(RUN_RUNTIME_ERROR == 3);
    CHECK(RUN_UNKNOWN_ERROR == 4);
}

static void testSuccess(void) {
    char out[256];
    char err[256];

    CHECK(runCaptured("1/3 + 1/6", out, sizeof out, err, sizeof err) == RUN_OK);
    CHECK_STR(out, "0.5\n");
    CHECK_STR(err, "");

    CHECK(runCaptured("1/3", out, sizeof out, err, sizeof err) == RUN_OK);
    CHECK_STR(out, "1/3\n");
    CHECK_STR(err, "");

    CHECK(runCaptured("2^3", out, sizeof out, err, sizeof err) == RUN_OK);
    CHECK_STR(out, "8\n");
    CHECK_STR(err, "");

    CHECK(runCaptured("1d + 2d", out, sizeof out, err, sizeof err) == RUN_OK);
    CHECK_STR(out, "3d\n");
    CHECK_STR(err, "");

    CHECK(runCaptured("0.5d", out, sizeof out, err, sizeof err) == RUN_OK);
    CHECK_STR(out, "0.5d\n");
    CHECK_STR(err, "");
}

static void testInputErrors(void) {
    char out[256];
    char err[256];

    CHECK(runCaptured("1+", out, sizeof out, err, sizeof err) == RUN_INPUT_ERROR);
    CHECK_STR(out, "");
    CHECK_STR(err, "error at 2: syntax error\n |\t1+\n |\t  ^\n");

    CHECK(runCaptured("2&3", out, sizeof out, err, sizeof err) == RUN_INPUT_ERROR);
    CHECK_STR(out, "");
    CHECK_STR(err, "error at 1: invalid character\n |\t2&3\n |\t ^\n");

    CHECK(runCaptured(NULL, out, sizeof out, err, sizeof err) == RUN_INPUT_ERROR);
    CHECK_STR(out, "");
    CHECK_STR(err, "error: no operand\n");
}

static void testCalcErrors(void) {
    char out[256];
    char err[256];

    CHECK(runCaptured("1/0", out, sizeof out, err, sizeof err) == RUN_CALC_ERROR);
    CHECK_STR(out, "");
    CHECK_STR(err, "error at 1: division by zero\n |\t1/0\n |\t ^\n");

    CHECK(runCaptured("1d/0d", out, sizeof out, err, sizeof err) == RUN_CALC_ERROR);
    CHECK_STR(out, "");
    CHECK_STR(err, "error at 2: division by zero\n |\t1d/0d\n |\t  ^\n");
}

int main(void) {
    testExitCodes();
    testSuccess();
    testInputErrors();
    testCalcErrors();
    return calcTestReport("test_cli");
}
