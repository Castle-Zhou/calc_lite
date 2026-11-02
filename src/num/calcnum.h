#ifndef NUM_CALCNUM_H
#define NUM_CALCNUM_H

#include <util/error.h>

typedef double CalcNum;
CalcNum *opAdd(CalcNum **nums, int arity, CalcError *err);
CalcNum *opSub(CalcNum **nums, int arity, CalcError *err);
CalcNum *opMul(CalcNum **nums, int arity, CalcError *err);
CalcNum *opDiv(CalcNum **nums, int arity, CalcError *err);
CalcNum *clone(CalcNum *num, CalcError *err);
int isZero(const CalcNum *num);
CalcNum *parseFromStr(const char *s, CalcError *err);
char *format(CalcNum *num, CalcError *err);

#endif // NUM_CALCNUM_H
