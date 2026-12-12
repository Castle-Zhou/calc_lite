#include <string.h>

#include <calc/ops.h>

// The single source of truth for operator spelling, precedence and evaluation.
// The lexer and the parser learn every operator from this table, so supporting
// a new one means adding an entry here and its OpFn.
static const OpDef opTable[] = {
    // raw  fixity            assoc           priority  arity  fn
    { "+",  OP_FIXITY_INFIX,  OP_ASSOC_LEFT,  1,        2,     opAdd },
    { "-",  OP_FIXITY_INFIX,  OP_ASSOC_LEFT,  1,        2,     opSub },
    { "*",  OP_FIXITY_INFIX,  OP_ASSOC_LEFT,  2,        2,     opMul },
    { "/",  OP_FIXITY_INFIX,  OP_ASSOC_LEFT,  2,        2,     opDiv },
    { "^",  OP_FIXITY_INFIX,  OP_ASSOC_RIGHT, 4,        2,     opPow },
    { "+",  OP_FIXITY_PREFIX, OP_ASSOC_RIGHT, 3,        1,     opAdd },
    { "-",  OP_FIXITY_PREFIX, OP_ASSOC_RIGHT, 3,        1,     opSub },
};

#define OP_TABLE_LEN (sizeof(opTable) / sizeof(opTable[0]))

const OpDef *opsFind(const char *raw, OpFixity fixity) {
    if (!raw) return NULL;

    for (size_t i = 0; i < OP_TABLE_LEN; i++) {
        if (opTable[i].fixity == fixity && strcmp(opTable[i].raw, raw) == 0) {
            return &opTable[i];
        }
    }

    return NULL;
}

size_t opsMatch(const char *s, const OpDef **out) {
    size_t best = 0;
    if (out) *out = NULL;

    for (size_t i = 0; i < OP_TABLE_LEN; i++) {
        size_t len = strlen(opTable[i].raw);
        if (len > best && strncmp(s, opTable[i].raw, len) == 0) {
            best = len;
            if (out) *out = &opTable[i];
        }
    }

    return best;
}
