#include <stdio.h>
#include <stdlib.h>

#include <util/error.h>
#include <num/calcnum.h>
#include <calc.h>
#include <cli.h>

/** Map an error kind to the process exit status. */
static RunStatus statusFor(CalcErrorKind kind);

static RunStatus statusFor(CalcErrorKind kind) {
    switch (calcErrorClass(kind)) {
    case ERR_CLASS_INPUT:
        return RUN_INPUT_ERROR;
    case ERR_CLASS_CALC:
        return RUN_CALC_ERROR;
    case ERR_CLASS_RUNTIME:
        return RUN_RUNTIME_ERROR;
    case ERR_CLASS_NONE:
    default:
        return RUN_UNKNOWN_ERROR;
    }
}

RunStatus evalAndPrint(const char *input, FILE *out, FILE *errStream) {
    CalcError err = { .kind = ERR_NO_ERR, .pos = ERR_POS_UNKNOWN };
    CalcNum *res = calculate(input, &err);
    if (!res) {
        if (err.pos >= 0) {
            fprintf(errStream, "error at %d: %s\n", err.pos, calcErrorStr(err.kind));
            fprintf(errStream, " |\t%s\n", input);
            fprintf(errStream, " |\t");
            for (int i = 0; i < err.pos; i++) {
                fprintf(errStream, " ");
            }
            fprintf(errStream, "^\n");
        } else {
            fprintf(errStream, "error: %s\n", calcErrorStr(err.kind));
        }
        return statusFor(err.kind);
    }

    char *s = format(res, &err);
    calcNumFree(res);

    if (s) {
        fprintf(out, "%s\n", s);
    } else {
        fprintf(errStream, "error: %s\n", calcErrorStr(err.kind));
        return statusFor(err.kind);
    }

    free(s);
    return RUN_OK;
}
