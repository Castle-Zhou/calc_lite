#ifndef NUM_BIGINT_H
#define NUM_BIGINT_H

#include <util/error.h>

#include <stdlib.h>
#include <stdint.h>

typedef enum RoundDirection {
    /** Round to nearest; ties go to the value with an even last digit. */
    RD_NEAREST_EVEN,
    /** Round toward negative infinity. */
    RD_DOWN,
    /** Round toward positive infinity. */
    RD_UP,
    /** Round toward zero. */
    RD_TOWARD_ZERO,
} RoundDirection;

/**
 * Relative order of two values, as returned by bigIntCmp.
 */
typedef enum CompareResult {
    CMP_LT = -1,
    CMP_EQ = 0,
    CMP_GT = 1,
} CompareResult;

/**
 * @brief Storage invariant of the two representations.
 *
 * capability == 0  =>  limbs == &small and n == 0; the value is either zero
 *                      (small == 0, sign == 0) or fits in small.
 * capability != 0  =>  0 <= n <= capability, limbs is heap allocated.
 * sign == 0  <=>  the value is zero, in either storage form.
 */
typedef struct BigInt {
    int       sign;
    size_t    n;
    size_t    capability;
    uint32_t  small;
    uint32_t *limbs;
} BigInt;

/**
 * Add two integers.
 * @param l Left operand.
 * @param r Right operand.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL when out of memory.
 */
BigInt *bigIntAdd(const BigInt *l, const BigInt *r, CalcError *err);

/**
 * Subtract r from l.
 * @param l Left operand.
 * @param r Right operand.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL when out of memory.
 */
BigInt *bigIntSub(const BigInt *l, const BigInt *r, CalcError *err);

/**
 * Multiply two integers.
 * @param l Left operand.
 * @param r Right operand.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL when out of memory.
 */
BigInt *bigIntMul(const BigInt *l, const BigInt *r, CalcError *err);

/**
 * Divide l by r, truncating the quotient toward zero.
 * @param l Dividend.
 * @param r Divisor.
 * @param err Receives the error; may be NULL.
 * @return The quotient, or NULL. A zero divisor fails with ERR_DIV_BY_ZERO.
 */
BigInt *bigIntDiv(const BigInt *l, const BigInt *r, CalcError *err);

/**
 * Compute the remainder of l / r, which takes the sign of l.
 * @param l Dividend.
 * @param r Divisor.
 * @param err Receives the error; may be NULL.
 * @return The remainder, or NULL. A zero divisor fails with ERR_DIV_BY_ZERO.
 */
BigInt *bigIntMod(const BigInt *l, const BigInt *r, CalcError *err);

/**
 * Divide l by r, truncating toward zero, and keep both results.
 * @param l Dividend.
 * @param r Divisor.
 * @param err Receives the error; may be NULL. A zero divisor fails with
 *     ERR_DIV_BY_ZERO.
 * @return A heap-allocated 2-element array at which [0] = quotient,
 *     [1] = remainder, or NULL. The array and both BigInts are separate
 *     allocations; the caller owns all of them and must call
 *     freeBigInt(res[0]), freeBigInt(res[1]) and free(res).
 */
BigInt **bigIntDivMod(const BigInt *l, const BigInt *r, CalcError *err);

/**
 * Compute the greatest common divisor of |l| and |r|.
 * @param l First value.
 * @param r Second value.
 * @param err Receives the error; may be NULL.
 * @return A non-negative value, or NULL when out of memory; gcd(0, 0) is 0.
 */
BigInt *bigIntGcd(const BigInt *l, const BigInt *r, CalcError *err);

/**
 * Multiply l by a 32-bit unsigned value.
 * @param l Left operand.
 * @param r Right operand.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL when out of memory.
 */
BigInt *bigIntMulU32(const BigInt *l, const uint32_t r, CalcError *err);

/**
 * Raise x to the power n.
 * @param x Base.
 * @param n Exponent.
 * @param maxBits Upper bound on the bit length of the result; a larger power
 *     is rejected before allocating.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL. 0^0 fails with ERR_UNDEFINED and a result
 *     that would exceed maxBits fails with ERR_OVERFLOW.
 */
BigInt *bigIntPowU32(const BigInt *x, const uint32_t n, const size_t maxBits, CalcError *err);

/**
 * Compute the floor of the n-th root of a non-negative value.
 * @param x Value whose root is wanted; its sign must be non-negative.
 * @param n Root degree; must be at least 1.
 * @param err Receives the error; may be NULL.
 * @return floor(x^(1/n)), or NULL. A negative x or n == 0 fails with
 *     ERR_UNDEFINED.
 */
BigInt *bigIntRootFloor(const BigInt *x, uint32_t n, CalcError *err);

/**
 * Multiply x by 10^k.
 * @param x Value to scale.
 * @param k Number of decimal zeros to append.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL when out of memory.
 */
BigInt *bigIntScale10(const BigInt *x, const uint32_t k, CalcError *err);

/**
 * Shift x left by bits, multiplying it by 2^bits.
 * @param x Value to shift.
 * @param bits Number of bit positions to shift.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL when out of memory or the result is too
 *     large to address.
 */
BigInt *bigIntShiftLeft(const BigInt *x, size_t bits, CalcError *err);

/**
 * Shift x right by bits, dividing it by 2^bits and truncating toward zero.
 * @param x Value to shift.
 * @param bits Number of bit positions to shift.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL when out of memory.
 */
BigInt *bigIntShiftRight(const BigInt *x, size_t bits, CalcError *err);

/**
 * Negate x.
 * @param x Operand.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL when out of memory.
 */
BigInt *bigIntNeg(const BigInt *x, CalcError *err);

/**
 * Compute the absolute value of x.
 * @param x Operand.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL when out of memory.
 */
BigInt *bigIntAbs(const BigInt *x, CalcError *err);

/**
 * Compare l and r by value.
 * @param l Left operand.
 * @param r Right operand.
 * @return CMP_LT, CMP_EQ or CMP_GT.
 */
CompareResult bigIntCmp(const BigInt *l, const BigInt *r);

/**
 * Compare l with an unsigned 32-bit value.
 * @param l Left operand.
 * @param r Right operand.
 * @return CMP_LT, CMP_EQ or CMP_GT.
 */
CompareResult bigIntCmpU32(const BigInt *l, const uint32_t r);

/**
 * Read x as an unsigned 32-bit value.
 * @param x Operand.
 * @param out Receives the value on success; untouched on failure.
 * @return 1 when x is non-negative and fits in uint32_t, 0 otherwise.
 */
int bigIntToU32(const BigInt *x, uint32_t *out);

/**
 * Compare l with a signed 32-bit value.
 * @param l Left operand.
 * @param r Right operand.
 * @return CMP_LT, CMP_EQ or CMP_GT.
 */
CompareResult bigIntCmpI32(const BigInt *l, const int32_t r);

/**
 * Report whether x is even.
 * @param x Operand.
 * @return Non-zero when x is even (zero included), 0 otherwise.
 */
int bigIntIsEven(const BigInt *x);

/**
 * Test a bit of the magnitude of x.
 * @param x Operand.
 * @param bit Bit index, 0 being the least significant.
 * @return 1 when the bit is set, 0 otherwise (including out-of-range bits).
 */
int bigIntTestBit(const BigInt *x, size_t bit);

/**
 * Test whether any set bit of the magnitude of x has an index below bit.
 * @param x Operand.
 * @param bit Exclusive upper bound on the bit indices.
 * @return Non-zero when some bit below bit is set.
 */
int bigIntTestAnyBitBelow(const BigInt *x, size_t bit);

/**
 * Report whether x is zero.
 * @param x Operand.
 * @return Non-zero when x is zero, 0 otherwise.
 */
int bigIntIsZero(const BigInt *x);

/**
 * Return the number of significant bits in |x|.
 * @param x Operand.
 * @return The bit length; 0 for zero.
 */
size_t bigIntBitLen(const BigInt *x);

/**
 * Initialize an already-allocated BigInt to zero without allocating.
 * @param x Storage to initialize.
 */
void initBigInt(BigInt *x);

/**
 * Free a heap-allocated BigInt, including its limb storage.
 * @param x Value to free; NULL is ignored.
 */
void freeBigInt(BigInt *x);

/**
 * Deep-copy x.
 * @param x Value to copy.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL when out of memory.
 */
BigInt *cloneBigInt(const BigInt *x, CalcError *err);

/**
 * Release the limb storage of an initialized BigInt and reset it to zero.
 * Unlike freeBigInt it keeps the struct itself, so x stays usable.
 * @param x Value to reset.
 */
void cleanBigInt(BigInt *x);

/**
 * Move the value of src into dst and leave src as zero.
 * @param dst Initialized destination, distinct from src.
 * @param src Initialized source.
 */
void moveBigInt(BigInt *dst, BigInt *src);

/**
 * Parse a decimal integer.
 * @param s Optional leading '+' or '-' followed by one or more digits.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL. Malformed input fails with ERR_SYNTAX.
 */
BigInt *bigIntFromStr(const char *s, CalcError *err);

/**
 * Format x in base 10.
 * @param x Value to format.
 * @param err Receives the error; may be NULL.
 * @return A newly allocated string owned by the caller, or NULL when out of
 *     memory.
 */
char *bigIntToStr(const BigInt *x, CalcError *err);

/**
 * Build a value from a signed 32-bit integer.
 * @param num Value to wrap.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL when out of memory.
 */
BigInt *bigIntFromI32(int32_t num, CalcError *err);

/**
 * Build a value from an unsigned 32-bit integer.
 * @param num Value to wrap.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL when out of memory.
 */
BigInt *bigIntFromU32(uint32_t num, CalcError *err);

/**
 * Build a value from little-endian 32-bit limbs.
 * @param limb Limbs, least significant first; trailing zero limbs are ignored.
 * @param n Number of limbs.
 * @param sign 1 for a non-negative value, -1 for a negative one.
 * @param err Receives the error; may be NULL.
 * @return A fresh value, or NULL when out of memory.
 */
BigInt *bigIntFromArr(const uint32_t *limb, size_t n, int sign, CalcError *err);

#endif // NUM_BIGINT_H
