#include <util/error.h>
#include <util/debug.h>

const char *calcErrorStr(CalcErrorKind kind) {
    TRACE_IN();
    switch (kind) {
    case ERR_NO_ERR:            return "no error";
    case ERR_DIV_BY_ZERO:       return "division by zero";
    case ERR_INVALID_ARITY:     return "invalid arity";
    case ERR_INVALID_CHARACTER: return "invalid character";
    case ERR_TOO_LONG:          return "expression is too long";
    case ERR_SYNTAX:            return "syntax error";
    case ERR_OUT_OF_MEMORY:     return "out of memory";
    case ERR_NO_OPERAND:        return "no operand";
    case ERR_UNDEFINED:         return "undefined result";
    case ERR_OVERFLOW:          return "result overflow";
    default:                    return "unknown error";
    }
}

CalcErrorClass calcErrorClass(CalcErrorKind kind) {
    TRACE_IN();
    switch (kind) {
    case ERR_INVALID_CHARACTER:
    case ERR_SYNTAX:
    case ERR_TOO_LONG:
    case ERR_NO_OPERAND:
        return ERR_CLASS_INPUT;
    case ERR_DIV_BY_ZERO:
    case ERR_UNDEFINED:
    case ERR_OVERFLOW:
        return ERR_CLASS_CALC;
    case ERR_OUT_OF_MEMORY:
    case ERR_INVALID_ARITY:
        return ERR_CLASS_RUNTIME;
    case ERR_NO_ERR:
    default:
        return ERR_CLASS_NONE;
    }
}

void setError(CalcError *err, CalcErrorKind kind, int pos) {
    TRACE_IN();
    TRACE_VALUES("kind=%d pos=%d", (int)kind, pos);
    if (err) {
        if (err->kind == ERR_NO_ERR) {
            err->kind = kind;
            err->pos = pos;
        } else if (err->pos == ERR_POS_UNKNOWN && err->kind == kind) {
            err->pos = pos;
        }
    }
}
