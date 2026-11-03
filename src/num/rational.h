#ifndef NUM_RATIONAL_H
#define NUM_RATIONAL_H

#include <num/bigint.h>

// Invariant:
//     p != NULL.
//     p == 0     => q == NULL.
//     q != 1.
//     q != NULL  <=> q > 1 && gcd(abs(num), den) == 1, this number is p/q.
//     q == NULL  <=> this number is an integer.
typedef struct Rational {
    BigInt *p;
    BigInt *q;
} Rational;

Rational *rationalAdd(const Rational *l, const Rational *r, CalcError *err);
Rational *rationalSub(const Rational *l, const Rational *r, CalcError *err);
Rational *rationalMul(const Rational *l, const Rational *r, CalcError *err);
Rational *rationalDiv(const Rational *l, const Rational *r, CalcError *err);
Rational *rationalNeg(const Rational *x, CalcError *err);
Rational *rationalAbs(const Rational *x, CalcError *err);

// CMP_EQ is returned with err set when the internal multiplication fails,
// the caller must check err.
CompareResult rationalCmp(const Rational *l, const Rational *r, CalcError *err);
int           rationalIsZero(const Rational *x);
int           rationalIsInteger(const Rational *x);

Rational *cloneRational(const Rational *x, CalcError *err);
void      freeRational(Rational *x);

Rational *rationalFromBigInt(const BigInt *x, CalcError *err);
Rational *rationalFromI32(int32_t x, CalcError *err);
Rational *rationalFromU32(uint32_t x, CalcError *err);
Rational *rationalFrom(const BigInt *p, const BigInt *q, CalcError *err);
Rational *rationalFromStr(const char *s, CalcError *err);
char     *rationalToStr(const Rational *x, CalcError *err);

#endif // NUM_RATIONAL_H