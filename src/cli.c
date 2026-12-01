#include <stdio.h>
#include <stdlib.h>

#include <util/error.h>
#include <num/calcnum.h>
#include <calc.h>
#include <cli.h>

int runOnce(const char *input, FILE *out, FILE *errStream) {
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
        return 1;
    }

    char *s = format(res, &err);
    calcNumFree(res);

    if (s) {
        fprintf(out, "%s\n", s);
    } else {
        fprintf(errStream, "error: %s\n", calcErrorStr(err.kind));
        return 1;
    }

    free(s);
    return 0;
}
