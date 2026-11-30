#ifndef CALC_OPS_H
#define CALC_OPS_H

#include <stddef.h>

#include <util/error.h>
#include <num/calcnum.h>

/**
 * Function that evaluates an operator.
 * @param nums Operands in evaluation order.
 * @param arity Number of operands.
 * @param err Receives the error; may be NULL.
 * @return A fresh value owned by the caller, or NULL with err set.
 */
typedef CalcNum *(*OpFn)(CalcNum **nums, int arity, CalcError *err);

/**
 * Position of an operator relative to its operand(s).
 */
typedef enum OpFixity {
    OP_FIXITY_PREFIX,
    OP_FIXITY_INFIX,
} OpFixity;

/**
 * Associativity of an infix operator.
 */
typedef enum OpAssoc {
    OP_ASSOC_LEFT,
    OP_ASSOC_RIGHT,
} OpAssoc;

/**
 * One entry of the symbol table.
 *
 * Symbols that share a spelling but not a position, such as the binary and
 * unary "-", get one entry per fixity. priority is shared across fixities:
 * larger binds tighter, and a prefix operator absorbs the infix operators
 * whose priority is at least its own.
 */
typedef struct OpDef {
    const char *raw;
    OpFixity    fixity;
    OpAssoc     assoc; /**< Only meaningful for infix operators. */
    int         priority;
    int         arity;
    OpFn        fn;
} OpDef;

/**
 * Look a symbol up in the given position.
 * @param raw Symbol spelling, e.g. "+".
 * @param fixity Position the symbol is looked up in.
 * @return The table entry, or NULL when the symbol is unknown there.
 */
const OpDef *opsFind(const char *raw, OpFixity fixity);

/**
 * Find the longest symbol at the start of s, for the lexer.
 * @param s Text to match; only its prefix is examined.
 * @param out When non-NULL, receives the matched entry, or NULL when nothing
 *     matches.
 * @return The matched length, 0 when nothing matches.
 */
size_t opsMatch(const char *s, const OpDef **out);

#endif // CALC_OPS_H
