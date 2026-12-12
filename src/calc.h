#ifndef CALC_H
#define CALC_H

#include <stdint.h>

#include <util/error.h>
#include <num/calcnum.h>

/**
 * Evaluate an expression end to end with the default float precision.
 * @param expr NUL-terminated expression.
 * @param err Receives the error; may be NULL. It is reset on entry.
 * @return A fresh value, or NULL. A NULL expr fails with ERR_NO_OPERAND.
 */
CalcNum *calculate(const char *expr, CalcError *err);

/**
 * Evaluate an expression end to end with an explicit float precision.
 * @param expr NUL-terminated expression.
 * @param floatPrec Number of significant bits used for float literals.
 * @param err Receives the error; may be NULL. It is reset on entry.
 * @return A fresh value, or NULL. A NULL expr fails with ERR_NO_OPERAND.
 */
CalcNum *calculateWithPrec(const char *expr, uint32_t floatPrec, CalcError *err);

#endif // CALC_H
