#include <assert.h>
#include <ctype.h>
#include <stdlib.h>

#include <util/error.h>
#include <util/str.h>
#include <calc/lexer.h>
#include <calc/ops.h>
#include <util/debug.h>

#define CALC_MAX_TOKENS 2048

LexerNode *lex(const char *expr, CalcError *err) {
    TRACE_IN();
    TRACE_VALUES("expr=%s", expr ? expr : "(null)");
    assert(expr);

    // dynamic array.
    int capability = 32, length = 0;
    LexerNode *nodes = malloc(capability * sizeof(LexerNode));
    if (!nodes) {
        goto memfail;
    }

    const char *p = expr;
    while (*p) {
        if (length >= CALC_MAX_TOKENS) {
            setError(err, ERR_TOO_LONG, p - expr);
            goto fail_cleanup;
        }

        if (isspace((unsigned char)*p)) {
            p++;
            continue;
        } else if (isdigit((unsigned char)*p)) {
            const char *start = p;

            while (isdigit((unsigned char)*p)) {
                p++;
            }

            if (*p == '.') {
                p++;
                while (isdigit((unsigned char)*p)) {
                    p++;
                }
            }

            LexerNode node;
            node.pos = start - expr;
            node.type = TK_NUMBER;
            node.raw = malloc((p - start + 1) * sizeof(char));
            if (!node.raw) goto memfail;
            strSliceCpy(start, p, node.raw);

            nodes[length++] = node;
            goto expand;
        } else if (*p == '.') {
            const char *start = p;

            if (!isdigit((unsigned char)*(++p))) {
                // single dot, syntax error.
                p--;
                setError(err, ERR_SYNTAX, p - expr);
                goto fail_cleanup;
            }

            while (isdigit((unsigned char)*p)) {
                p++;
            }

            LexerNode node;
            node.pos = start - expr;
            node.type = TK_NUMBER;
            node.raw = malloc((p - start + 1) * sizeof(char));
            if (!node.raw) goto memfail;
            strSliceCpy(start, p, node.raw);

            nodes[length++] = node;
            goto expand;
        } else if (*p == '(' || *p == ')') {
            LexerNode node;
            node.pos = p - expr;
            node.type = *p == '(' ? TK_LBRACKET : TK_RBRACKET;
            node.raw = malloc(2 * sizeof(char));
            if (!node.raw) goto memfail;
            strSliceCpy(p, p + 1, node.raw);

            p++;
            nodes[length++] = node;
            goto expand;
        } else {
            // operators come from the symbol table and match greedily, so a
            // multi-character symbol needs no lexer change.
            size_t len = opsMatch(p, NULL);
            if (!len) {
                setError(err, ERR_INVALID_CHARACTER, p - expr);
                goto fail_cleanup;
            }

            LexerNode node;
            node.pos = p - expr;
            node.type = TK_OPERATOR;
            node.raw = malloc((len + 1) * sizeof(char));
            if (!node.raw) goto memfail;
            strSliceCpy(p, p + len, node.raw);

            p += len;
            nodes[length++] = node;
            goto expand;
        }

    expand:
        if (length + 2 > capability) {
            capability *= 2;
            LexerNode *newNodes = realloc(nodes, capability * sizeof(LexerNode));
            if (!newNodes) {
                goto memfail;
            } else {
                nodes = newNodes;
            }
        }

        continue;

    memfail:
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);

    fail_cleanup:
        for (int i = 0; i < length; i++) {
            free(nodes[i].raw);
        }
        free(nodes);
        return NULL;
    }

    LexerNode end = { .pos = p - expr, .raw = NULL, .type = TK_NULL };
    nodes[length++] = end;
    return nodes;
}

void freeLexerNode(LexerNode *nodes) {
    TRACE_IN();
    if (!nodes) return;

    for (LexerNode *p = nodes; p->type != TK_NULL; p++) {
        free(p->raw);
    }
    free(nodes);
}
