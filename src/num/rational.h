#ifndef NUM_RATIONAL_H
#define NUM_RATIONAL_H

#include <num/bigint.h>

/**
 * @brief Canonical form of a rational number.
 *
 * p is never NULL.
 * q == NULL  <=>  the value is the integer p.
 * q != NULL  <=>  q > 1, gcd(|p|, q) == 1, and the value is p/q with the sign
 *                 carried by p.
 * A zero value has q == NULL.
 */
typedef struct Rational {
    BigInt *p;
    BigInt *q;
} Rational;

/**
 * Add two rationals.
 * @param l Left operand.
 * @param r Right operand.
 * @param err Receives the error; may be NULL.
 * @return The reduced sum, or NULL when out of memory.
 */
Rational *rationalAdd(const Rational *l, const Rational *r, CalcError *err);

/**
 * Subtract r from l.
 * @param l Left operand.
 * @param r Right operand.
 * @param err Receives the error; may be NULL.
 * @return The reduced difference, or NULL when out of memory.
 */
Rational *rationalSub(const Rational *l, const Rational *r, CalcError *err);

/**
 * Multiply two rationals.
 * @param l Left operand.
 * @param r Right operand.
 * @param err Receives the error; may be NULL.
 * @return The reduced product, or NULL when out of memory.
 */
Rational *rationalMul(const Rational *l, const Rational *r, CalcError *err);

/**
 * Divide l by r.
 * @param l Dividend.
 * @param r Divisor.
 * @param err Receives the error; may be NULL.
 * @return The reduced quotient, or NULL. A zero divisor fails with
 *     ERR_DIV_BY_ZERO.
 */
Rational *rationalDiv(const Rational *l, const Rational *r, CalcError *err);

/**
 * Negate x.
 * @param x Operand.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL when out of memory.
 */
Rational *rationalNeg(const Rational *x, CalcError *err);

/**
 * Compute the absolute value of x.
 * @param x Operand.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL when out of memory.
 */
Rational *rationalAbs(const Rational *x, CalcError *err);

/**
 * Compare two rationals by value without a common denominator: (a/b) vs (c/d)
 * reduces to a*d vs c*b, and both denominators are positive.
 * @param l Left operand.
 * @param r Right operand.
 * @param err Set when an internal multiplication fails; the caller must check
 *     it whenever CMP_EQ is returned.
 * @return CMP_LT, CMP_EQ or CMP_GT.
 */
CompareResult rationalCmp(const Rational *l, const Rational *r, CalcError *err);

/**
 * Report whether x is zero.
 * @param x Operand.
 * @return Non-zero when x is zero, 0 otherwise.
 */
int rationalIsZero(const Rational *x);

/**
 * Report whether x is an integer.
 * @param x Operand.
 * @return Non-zero when x has no denominator, 0 otherwise.
 */
int rationalIsInteger(const Rational *x);

/**
 * Deep-copy x.
 * @param x Value to copy.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL when out of memory.
 */
Rational *cloneRational(const Rational *x, CalcError *err);

/**
 * Free a Rational and its limbs.
 * @param x Value to free; NULL is ignored.
 */
void freeRational(Rational *x);

/**
 * Wrap a BigInt value as an integer.
 * @param x Value to wrap; it is copied.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL when out of memory.
 */
Rational *rationalFromBigInt(const BigInt *x, CalcError *err);

/**
 * Build a value from a signed 32-bit integer.
 * @param x Value to wrap.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL when out of memory.
 */
Rational *rationalFromI32(int32_t x, CalcError *err);

/**
 * Build a value from an unsigned 32-bit integer.
 * @param x Value to wrap.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL when out of memory.
 */
Rational *rationalFromU32(uint32_t x, CalcError *err);

/**
 * Build the reduced value p/q.
 * @param p Numerator; must not be NULL.
 * @param q Denominator; NULL means the integer p.
 * @param err Receives the error; may be NULL. A zero q fails with
 *     ERR_DIV_BY_ZERO.
 * @return The reduced value, or NULL when out of memory. The sign is kept on p
 *     (q > 0) and a denominator of 1 is dropped.
 */
Rational *rationalFrom(const BigInt *p, const BigInt *q, CalcError *err);

/**
 * Parse a decimal literal.
 * @param s Optional sign, then digits and at most one '.', with at least one
 *     digit in total.
 * @param err Receives the error; may be NULL.
 * @return The reduced value, or NULL. A second '.', an exponent or any other
 *     character fails with ERR_SYNTAX.
 */
Rational *rationalFromStr(const char *s, CalcError *err);

/**
 * Format a rational.
 * @param x Value to format.
 * @param err Receives the error; may be NULL.
 * @return A newly allocated string owned by the caller, or NULL when out of
 *     memory. Integers print without a denominator; a denominator made of 2
 *     and 5 only prints as a finite decimal, anything else as "p/q".
 */
char *rationalToStr(const Rational *x, CalcError *err);

#endif // NUM_RATIONAL_H
