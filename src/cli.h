#ifndef CALC_CLI_H
#define CALC_CLI_H

#include <stdio.h>

/**
 * Evaluate one expression and report it on the given streams.
 * @param input NUL-terminated expression to evaluate; NULL is reported as
 *     ERR_NO_OPERAND.
 * @param out Stream that receives a successful result.
 * @param errStream Stream that receives the error report.
 * @return 0 when the result was printed, 1 when evaluation or formatting
 *     failed.
 */
int runOnce(const char *input, FILE *out, FILE *errStream);

#endif // CALC_CLI_H
