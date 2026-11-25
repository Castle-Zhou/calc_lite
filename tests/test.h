#ifndef CALC_TEST_H
#define CALC_TEST_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int calcTestFailures;

#define CHECK(cond)                                                          \
    do {                                                                     \
        if (!(cond)) {                                                       \
            fprintf(stderr, "%s:%d: CHECK(%s) failed\n", __FILE__,           \
                    __LINE__, #cond);                                        \
            calcTestFailures++;                                              \
        }                                                                    \
    } while (0)

#define CHECK_STR(got, want)                                                 \
    do {                                                                     \
        const char *_calcGot  = (got);                                       \
        const char *_calcWant = (want);                                      \
        if (!_calcGot || strcmp(_calcGot, _calcWant) != 0) {                  \
            fprintf(stderr, "%s:%d: got \"%s\", want \"%s\"\n", __FILE__,    \
                    __LINE__, _calcGot ? _calcGot : "(null)", _calcWant);     \
            calcTestFailures++;                                              \
        }                                                                    \
    } while (0)

static int calcTestReport(const char *name) {
    if (calcTestFailures) {
        fprintf(stderr, "%s: %d failure(s)\n", name, calcTestFailures);
        return 1;
    }

    printf("%s: ok\n", name);
    return 0;
}

#endif // CALC_TEST_H
