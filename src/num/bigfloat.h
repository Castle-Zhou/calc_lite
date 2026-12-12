#ifndef NUM_BIGFLOAT_H
#define NUM_BIGFLOAT_H

#include <util/error.h>
#include <num/bigint.h>
#include <num/rational.h>

/** Default number of significant bits of a BigFloat. */
#define BIGFLOAT_DEFAULT_PREC 256u
/** Smallest accepted number of significant bits. */
#define BIGFLOAT_MIN_PREC 2u
/** Largest accepted number of significant bits. */
#define BIGFLOAT_MAX_PREC 1000000u

/**
 * @brief Binary floating-point value with runtime precision.
 *
 * value = sign * mantissa * 2^exp.
 *
 * For a non-zero value, mantissa is positive and has exactly prec significant
 * bits (its highest bit is 1). Zero has sign 0, exp 0 and a zero mantissa.
 * The precision is carried by each value, so values of different precision can
 * coexist; binary operations use the larger precision.
 */
typedef struct BigFloat {
    int sign;
    uint32_t prec;
    int64_t exp;
    BigInt *mantissa;
} BigFloat;

/**
 * Build a value from a signed 32-bit integer.
 * @param x Value to convert.
 * @param prec Number of significant bits, within
 *     [BIGFLOAT_MIN_PREC, BIGFLOAT_MAX_PREC].
 * @param err Receives the error; may be NULL.
 * @return The new value rounded to prec bits, or NULL.
 */
BigFloat *bigFloatFromI32(int32_t x, uint32_t prec, CalcError *err);

/**
 * Build a value from an arbitrary integer.
 * @param x Value to convert; it stays owned by the caller.
 * @param prec Number of significant bits, within
 *     [BIGFLOAT_MIN_PREC, BIGFLOAT_MAX_PREC].
 * @param err Receives the error; may be NULL.
 * @return The new value rounded to prec bits, or NULL.
 */
BigFloat *bigFloatFromBigInt(const BigInt *x, uint32_t prec, CalcError *err);

/**
 * Build a value from an exact rational.
 * @param x Value to convert; it stays owned by the caller.
 * @param prec Number of significant bits, within
 *     [BIGFLOAT_MIN_PREC, BIGFLOAT_MAX_PREC].
 * @param err Receives the error; may be NULL.
 * @return The new value rounded to prec bits, or NULL.
 */
BigFloat *bigFloatFromRational(const Rational *x, uint32_t prec, CalcError *err);

/**
 * Parse a decimal floating-point literal.
 *
 * The accepted form is an optional sign, digits with at most one '.', and an
 * optional decimal exponent introduced by 'e' or 'E'. The suffix used by the
 * expression language is not part of this string.
 *
 * @param s Literal text.
 * @param prec Number of significant bits, within
 *     [BIGFLOAT_MIN_PREC, BIGFLOAT_MAX_PREC].
 * @param err Receives the error; may be NULL.
 * @return The new value rounded to prec bits, or NULL with ERR_SYNTAX for a
 *     malformed literal or ERR_OVERFLOW for an exponent outside the supported
 *     range.
 */
BigFloat *bigFloatFromStr(const char *s, uint32_t prec, CalcError *err);

/**
 * Deep-copy a value.
 * @param x Value to copy.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL when out of memory.
 */
BigFloat *cloneBigFloat(const BigFloat *x, CalcError *err);

/**
 * Free a value and its mantissa.
 * @param x Value to free; NULL is ignored.
 */
void freeBigFloat(BigFloat *x);

/**
 * Report whether x is zero.
 * @param x Value to inspect.
 * @return Non-zero when x is zero.
 */
int bigFloatIsZero(const BigFloat *x);

/**
 * Negate x.
 * @param x Operand.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL when out of memory.
 */
BigFloat *bigFloatNeg(const BigFloat *x, CalcError *err);

/**
 * Compute the absolute value of x.
 * @param x Operand.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL when out of memory.
 */
BigFloat *bigFloatAbs(const BigFloat *x, CalcError *err);

/**
 * Add two values. The result uses the larger of the two precisions.
 * @param l Left operand.
 * @param r Right operand.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL.
 */
BigFloat *bigFloatAdd(const BigFloat *l, const BigFloat *r, CalcError *err);

/**
 * Subtract r from l. The result uses the larger of the two precisions.
 * @param l Left operand.
 * @param r Right operand.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL.
 */
BigFloat *bigFloatSub(const BigFloat *l, const BigFloat *r, CalcError *err);

/**
 * Multiply two values. The result uses the larger of the two precisions.
 * @param l Left operand.
 * @param r Right operand.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL.
 */
BigFloat *bigFloatMul(const BigFloat *l, const BigFloat *r, CalcError *err);

/**
 * Divide l by r. The result uses the larger of the two precisions.
 * @param l Dividend.
 * @param r Divisor.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL. A zero divisor fails with ERR_DIV_BY_ZERO.
 */
BigFloat *bigFloatDiv(const BigFloat *l, const BigFloat *r, CalcError *err);

/**
 * Round x to a new precision.
 * @param x Value to round; it stays owned by the caller.
 * @param prec Target number of significant bits, within
 *     [BIGFLOAT_MIN_PREC, BIGFLOAT_MAX_PREC].
 * @param dir Rounding direction.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL.
 */
BigFloat *bigFloatRound(const BigFloat *x, uint32_t prec, RoundDirection dir,
                        CalcError *err);

/**
 * Compare two values by value.
 * @param l Left operand.
 * @param r Right operand.
 * @param err Set when an internal shift fails; the caller must check it
 *     whenever CMP_EQ is returned.
 * @return CMP_LT, CMP_EQ or CMP_GT.
 */
CompareResult bigFloatCmp(const BigFloat *l, const BigFloat *r, CalcError *err);

/**
 * Compute the n-th root of x at a target precision.
 * @param x Value whose root is wanted. A negative value is accepted only for
 *     odd n.
 * @param n Root degree; must be at least 1.
 * @param prec Target number of significant bits.
 * @param err Receives the error; may be NULL.
 * @return A fresh value rounded to prec bits, or NULL.
 */
BigFloat *bigFloatRoot(const BigFloat *x, uint32_t n, uint32_t prec,
                       CalcError *err);

/**
 * Raise x to a non-negative integer power.
 * @param x Base.
 * @param n Exponent; 0 is allowed for non-zero x.
 * @param err Receives the error; may be NULL.
 * @return A fresh value at x's precision, or NULL. 0^0 fails with
 *     ERR_UNDEFINED.
 */
BigFloat *bigFloatPowU32(const BigFloat *x, uint32_t n, CalcError *err);

/**
 * Format a value as the shortest decimal string that parses back to the same
 * value at the same precision.
 *
 * The output may use scientific notation and never carries the literal suffix.
 *
 * @param x Value to format.
 * @param err Receives the error; may be NULL.
 * @return A newly allocated string owned by the caller, or NULL.
 */
char *bigFloatToStr(const BigFloat *x, CalcError *err);

#endif // NUM_BIGFLOAT_H
