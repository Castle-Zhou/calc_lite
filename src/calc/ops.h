#ifndef CALC_OPS_H
#define CALC_OPS_H

#include <stddef.h>

#include <util/error.h>
#include <num/calcnum.h>

// OpFn receives its operands in evaluation order and returns a fresh value
// owned by the caller, or NULL with err set.
typedef CalcNum *(*OpFn)(CalcNum **nums, int arity, CalcError *err);

// Symbols that share a spelling but not a position, such as the binary and
// unary "-", get one table entry per fixity.
typedef enum OpFixity {
    OP_FIXITY_PREFIX,
    OP_FIXITY_INFIX,
} OpFixity;

typedef enum OpAssoc {
    OP_ASSOC_LEFT,
    OP_ASSOC_RIGHT,
} OpAssoc;

// priority is shared across fixities: larger binds tighter, and a prefix
// operator absorbs the infix operators whose priority is at least its own.
typedef struct OpDef {
    const char *raw;
    OpFixity    fixity;
    OpAssoc     assoc; // only meaningful for infix operators.
    int         priority;
    int         arity;
    OpFn        fn;
} OpDef;

// opsFind looks a symbol up in the given position, NULL when it is unknown.
const OpDef *opsFind(const char *raw, OpFixity fixity);

// opsMatch finds the longest symbol at the start of s, for the lexer.
// It returns the matched length (0 when nothing matches) and stores the entry.
size_t opsMatch(const char *s, const OpDef **out);

#endif // CALC_OPS_H
