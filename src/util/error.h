#ifndef UTIL_ERROR_H
#define UTIL_ERROR_H

#define ERR_POS_NONE    (-1)
#define ERR_POS_UNKNOWN (-2)

/**
 * Broad category of an error kind.
 */
typedef enum CalcErrorClass {
    ERR_CLASS_NONE    = 0,
    ERR_CLASS_INPUT   = 1,
    ERR_CLASS_CALC    = 2,
    ERR_CLASS_RUNTIME = 3,
} CalcErrorClass;

typedef enum CalcErrorKind {
    ERR_NO_ERR = 0,

    /** Input errors: the expression is malformed or missing (codes 100-199). */
    ERR_INVALID_CHARACTER = 101,
    ERR_SYNTAX            = 102,
    ERR_TOO_LONG          = 103,
    ERR_NO_OPERAND        = 104,

    /** Calculation errors: the expression is valid but has no value (200-299). */
    ERR_DIV_BY_ZERO = 201,
    ERR_UNDEFINED   = 202,
    ERR_OVERFLOW    = 203,

    /** Runtime errors: resource failure or API misuse (codes 300-399). */
    ERR_OUT_OF_MEMORY = 301,
    ERR_INVALID_ARITY = 302,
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
 * Get the class an error kind belongs to.
 * @param kind The error kind.
 * @return ERR_CLASS_NONE for ERR_NO_ERR and unknown values, otherwise the
 *     category the kind belongs to.
 */
CalcErrorClass calcErrorClass(CalcErrorKind kind);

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
