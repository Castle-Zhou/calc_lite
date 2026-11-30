#ifndef UTIL_ERROR_H
#define UTIL_ERROR_H

#define ERR_POS_NONE    (-1)
#define ERR_POS_UNKNOWN (-2)

typedef enum CalcErrorKind{
    ERR_NO_ERR = 0,
    ERR_DIV_BY_ZERO,
    ERR_INVALID_ARITY,
    ERR_INVALID_CHARACTER,
    ERR_TOO_LONG,
    ERR_SYNTAX,
    ERR_OUT_OF_MEMORY,
    ERR_NO_OPERAND,
    ERR_UNDEFINED,
    ERR_OVERFLOW,
} CalcErrorKind;

typedef struct CalcError {
    CalcErrorKind kind;
    int pos;
} CalcError;

/**
 * Get the message of an error kind.
 * @param kind The error kind.
 * @return A static string; the caller must not free it.
 */
const char *calcErrorStr(CalcErrorKind kind);

/**
 * Record an error, keeping the first one: the kind is only stored while err is
 * still ERR_NO_ERR, and a position of ERR_POS_UNKNOWN is only refined by a
 * later error of the same kind.
 * @param err Error slot to fill; may be NULL.
 * @param kind Error kind to record.
 * @param pos Byte offset of the error, ERR_POS_NONE when the position does not
 *     matter, or ERR_POS_UNKNOWN when the causer cannot tell the position yet.
 */
void setError(CalcError *err, CalcErrorKind kind, int pos);

#endif // UTIL_ERROR_H
