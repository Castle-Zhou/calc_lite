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

// get the error string of the spcific error kind.
const char *calcErrorStr(CalcErrorKind kind);

// pos is -1(ERR_POS_NONE) stands that the error do not care the pos.
// pos is -2(ERR_POS_UNKNOWN) stands that the error's causer do not know the pos,
//        you should re-call this fn with the right pos later.
void setError(CalcError *err, CalcErrorKind kind, int pos);

#endif // UTIL_ERROR_H
