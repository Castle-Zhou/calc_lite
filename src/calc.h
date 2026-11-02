#ifndef CALC_H
#define CALC_H

#include <util/error.h>
#include <num/calcnum.h>

CalcNum *calculate(const char *expr, CalcError *err);

#endif // CALC_H
