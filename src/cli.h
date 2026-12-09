#ifndef CALC_CLI_H
#define CALC_CLI_H

#include <stdio.h>

/**
 * Status of one evalAndPrint call, also used as the process exit code.
 */
typedef enum RunStatus {
    RUN_OK            = 0,
    RUN_INPUT_ERROR   = 1,
    RUN_CALC_ERROR    = 2,
    RUN_RUNTIME_ERROR = 3,
    RUN_UNKNOWN_ERROR = 4,
} RunStatus;

/**
 * Evaluate one expression and report it on the given streams.
 * @param input NUL-terminated expression to evaluate; NULL is reported as
 *     ERR_NO_OPERAND.
 * @param out Stream that receives a successful result.
 * @param errStream Stream that receives the error report.
 * @return RUN_OK when the result was printed, otherwise the status matching
 *     the error class: RUN_INPUT_ERROR, RUN_CALC_ERROR, RUN_RUNTIME_ERROR, or
 *     RUN_UNKNOWN_ERROR when the class is not known.
 */
RunStatus evalAndPrint(const char *input, FILE *out, FILE *errStream);

#endif // CALC_CLI_H
