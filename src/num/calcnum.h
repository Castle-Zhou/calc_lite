#ifndef NUM_CALCNUM_H
#define NUM_CALCNUM_H

#include <util/error.h>
#include <num/rational.h>

// CalcNum is the value of the evaluation layer. It is an exact rational for
// now; a tagged union over EXACT / FLOAT / ERRFLOAT replaces it once the
// approximate kinds land.
//
// Ownership follows the rest of the library: every function returns a fresh
// value owned by the caller, or NULL with err set.
typedef Rational CalcNum;

CalcNum *opAdd(CalcNum **nums, int arity, CalcError *err);
CalcNum *opSub(CalcNum **nums, int arity, CalcError *err);
CalcNum *opMul(CalcNum **nums, int arity, CalcError *err);
CalcNum *opDiv(CalcNum **nums, int arity, CalcError *err);

CalcNum *calcNumClone(const CalcNum *num, CalcError *err);
void     calcNumFree(CalcNum *num);
int      calcNumIsZero(const CalcNum *num);

CalcNum *parseFromStr(const char *s, CalcError *err);
char    *format(const CalcNum *num, CalcError *err);

#endif // NUM_CALCNUM_H
