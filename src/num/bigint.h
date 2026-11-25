#ifndef NUM_BIGINT_H
#define NUM_BIGINT_H

#include <util/error.h>

#include <stdlib.h>
#include <stdint.h>

typedef enum RoundDirection {
    RD_NEAREST_EVEN,
    RD_DOWN,
    RD_UP,
    RD_TOWARD_ZERO,
} RoundDirection;

// bigIntCmp returns the relative order of its operands.
typedef enum CompareResult {
    CMP_LT = -1,
    CMP_EQ = 0,
    CMP_GT = 1,
} CompareResult;

// Invariant:
//     capability == 0  =>  limbs == &small and n == 0; the value is either
//                          zero (small == 0, sign == 0) or fits in `small`.
//     capability != 0  =>  0 <= n <= capability, limbs is heap allocated.
//     sign == 0  <=>  the value is zero, in either storage form.
typedef struct BigInt {
    int       sign;
    size_t    n;
    size_t    capability;
    uint32_t  small;
    uint32_t *limbs;
} BigInt;

BigInt *bigIntAdd(const BigInt *l, const BigInt *r, CalcError *err);
BigInt *bigIntSub(const BigInt *l, const BigInt *r, CalcError *err);
BigInt *bigIntMul(const BigInt *l, const BigInt *r, CalcError *err);
BigInt *bigIntDiv(const BigInt *l, const BigInt *r, CalcError *err);
BigInt *bigIntMod(const BigInt *l, const BigInt *r, CalcError *err);

// returns a heap-allocated 2-element array at which [0] = quotient, [1] = remainder.
// The array and both BigInts are separate allocations; the caller owns all of
// them and must freeBigInt(res[0])/freeBigInt(res[1]) and free(res).
BigInt **bigIntDivMod(const BigInt *l, const BigInt *r, CalcError *err);

BigInt *bigIntGcd(const BigInt *l, const BigInt *r, CalcError *err);

BigInt *bigIntMulU32(const BigInt *l, const uint32_t r, CalcError *err);
BigInt *bigIntPowU32(const BigInt *x, const uint32_t n, const size_t maxBits, CalcError *err);
BigInt *bigIntScale10(const BigInt *x, const uint32_t k, CalcError *err);

BigInt *bigIntNeg(const BigInt *x, CalcError *err);
BigInt *bigIntAbs(const BigInt *x, CalcError *err);

CompareResult bigIntCmp(const BigInt *l, const BigInt *r);
CompareResult bigIntCmpU32(const BigInt *l, const uint32_t r);
CompareResult bigIntCmpI32(const BigInt *l, const int32_t r);
int           bigIntIsEven(const BigInt *x);
int           bigIntTestBit(const BigInt *x, size_t bit);
int           bigIntIsZero(const BigInt *x);

size_t bigIntBitLen(const BigInt *x);

void    initBigInt(BigInt *x);
void    freeBigInt(BigInt *x);
BigInt *cloneBigInt(const BigInt *x, CalcError *err);
void    cleanBigInt(BigInt *x);
void    moveBigInt(BigInt *dst, BigInt *src);

BigInt *bigIntFromStr(const char *s, CalcError *err);
char   *bigIntToStr(const BigInt *x, CalcError *err);
BigInt *bigIntFromI32(int32_t num, CalcError *err);
BigInt *bigIntFromU32(uint32_t num, CalcError *err);
BigInt *bigIntFromArr(const uint32_t *limb, size_t n, int sign, CalcError *err);

#endif // NUM_BIGINT_H