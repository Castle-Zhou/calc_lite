#ifndef NUM_CALCNUM_H
#define NUM_CALCNUM_H

#include <util/error.h>
#include <num/rational.h>
#include <num/bigfloat.h>

/**
 * Kind of value held by the evaluation layer.
 */
typedef enum CalcNumKind {
    CALC_NUM_RATIONAL,
    CALC_NUM_FLOAT,
} CalcNumKind;

/**
 * @brief The value of the evaluation layer.
 *
 * An exact rational or a binary floating-point value. Operations keep the
 * exact path exact when every operand is rational; any float promotes the
 * whole operation to float.
 *
 * Ownership follows the rest of the library: every function returns a fresh
 * value owned by the caller, or NULL with err set.
 */
typedef struct CalcNum {
    CalcNumKind kind;
    union {
        Rational *rational;
        BigFloat *flt;
    } as;
} CalcNum;

/**
 * Wrap a rational value.
 * @param value Value to adopt; freed when construction fails.
 * @param err Receives the error; may be NULL.
 * @return The new wrapper, or NULL when out of memory.
 */
CalcNum *calcNumFromRational(Rational *value, CalcError *err);

/**
 * Wrap a floating-point value.
 * @param value Value to adopt; freed when construction fails.
 * @param err Receives the error; may be NULL.
 * @return The new wrapper, or NULL when out of memory.
 */
CalcNum *calcNumFromFloat(BigFloat *value, CalcError *err);

/**
 * Parse a decimal literal into an exact value.
 * @param s Literal text; see rationalFromStr for the accepted syntax.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL. Malformed input fails with ERR_SYNTAX.
 */
CalcNum *parseFromStr(const char *s, CalcError *err);

/**
 * Parse a decimal literal into a floating-point value.
 * @param s Literal text; see bigFloatFromStr for the accepted syntax.
 * @param prec Number of significant bits.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL.
 */
CalcNum *parseFloatFromStr(const char *s, uint32_t prec, CalcError *err);

/**
 * Sum the operands left to right.
 * @param nums Operands in evaluation order; every entry must be non-NULL.
 * @param arity Number of operands; must be at least 1.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL. A malformed operand list fails with
 *     ERR_INVALID_ARITY or ERR_NO_OPERAND.
 */
CalcNum *opAdd(CalcNum **nums, int arity, CalcError *err);

/**
 * Subtract the later operands from the first one, or negate the single
 * operand.
 * @param nums Operands in evaluation order; every entry must be non-NULL.
 * @param arity Number of operands; must be at least 1.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL. A malformed operand list fails with
 *     ERR_INVALID_ARITY or ERR_NO_OPERAND.
 */
CalcNum *opSub(CalcNum **nums, int arity, CalcError *err);

/**
 * Multiply the operands left to right.
 * @param nums Operands in evaluation order; every entry must be non-NULL.
 * @param arity Number of operands; must be at least 1.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL. A malformed operand list fails with
 *     ERR_INVALID_ARITY or ERR_NO_OPERAND.
 */
CalcNum *opMul(CalcNum **nums, int arity, CalcError *err);

/**
 * Divide the first operand by the later ones, or compute 1/x for a single
 * operand.
 * @param nums Operands in evaluation order; every entry must be non-NULL.
 * @param arity Number of operands; must be at least 1.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL. A malformed operand list fails with
 *     ERR_INVALID_ARITY or ERR_NO_OPERAND, a zero divisor with
 *     ERR_DIV_BY_ZERO.
 */
CalcNum *opDiv(CalcNum **nums, int arity, CalcError *err);

/**
 * Raise the first operand to the second one.
 *
 * This first implementation supports integer Rational exponents exactly. A
 * non-integer exponent currently fails with ERR_UNDEFINED.
 *
 * @param nums Operands in evaluation order; every entry must be non-NULL.
 * @param arity Number of operands; must be 2.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL.
 */
CalcNum *opPow(CalcNum **nums, int arity, CalcError *err);

/**
 * Deep-copy a value.
 * @param num Value to copy.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL when out of memory.
 */
CalcNum *calcNumClone(const CalcNum *num, CalcError *err);

/**
 * Free a value.
 * @param num Value to free; NULL is ignored.
 */
void calcNumFree(CalcNum *num);

/**
 * Report whether a value is zero.
 * @param num Operand.
 * @return Non-zero when num is zero, 0 otherwise.
 */
int calcNumIsZero(const CalcNum *num);

/**
 * Format a value for display.
 * @param num Value to format.
 * @param err Receives the error; may be NULL.
 * @return A newly allocated string owned by the caller, or NULL when out of
 *     memory. Float values carry a trailing 'd'.
 */
char *format(const CalcNum *num, CalcError *err);

#endif // NUM_CALCNUM_H
