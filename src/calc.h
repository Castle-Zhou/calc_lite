#ifndef CALC_H
#define CALC_H

#include <util/error.h>
#include <num/calcnum.h>

/**
 * Evaluate an expression end to end: lex, parse into an abstract syntax tree
 * and evaluate it.
 * @param expr NUL-terminated expression.
 * @param err Receives the error; may be NULL. It is reset on entry.
 * @return A fresh value, or NULL. A NULL expr fails with ERR_NO_OPERAND.
 */
CalcNum *calculate(const char *expr, CalcError *err);

#endif // CALC_H
