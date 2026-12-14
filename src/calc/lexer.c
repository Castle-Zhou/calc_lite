#include <assert.h>
#include <ctype.h>
#include <stdlib.h>

#include <util/error.h>
#include <util/str.h>
#include <calc/lexer.h>
#include <calc/ops.h>

#define CALC_MAX_TOKENS 2048

/** Scan a number or float literal; the lexeme excludes a trailing 'd'. */
static int scanNumber(const char *expr, const char **pp, LexerNode *node,
                      CalcError *err);

static int scanNumber(const char *expr, const char **pp, LexerNode *node,
                      CalcError *err) {
    const char *start = *pp;
    const char *p     = start;

    if (*p == '.') {
        if (!isdigit((unsigned char)*(p + 1))) {
            setError(err, ERR_SYNTAX, p - expr);
            return 0;
        }
        p++;
        while (isdigit((unsigned char)*p)) {
            p++;
        }
    } else {
        while (isdigit((unsigned char)*p)) {
            p++;
        }
        if (*p == '.') {
            p++;
            while (isdigit((unsigned char)*p)) {
                p++;
            }
        }
    }

    // An exponent is part of the literal only when the suffix follows it.
    if (*p == 'e' || *p == 'E') {
        const char *q      = p + 1;
        if (*q == '+' || *q == '-') q++;
        const char *digits = q;
        while (isdigit((unsigned char)*q)) {
            q++;
        }
        if (q > digits && *q == 'd') {
            p = q;
        }
    }

    const char *numEnd = p;
    int         isFloat = 0;
    if (*p == 'd') {
        isFloat = 1;
        p++;
    }

    node->pos  = start - expr;
    node->type = isFloat ? TK_FLOAT : TK_NUMBER;
    node->lexeme  = malloc((size_t)(numEnd - start) + 1);
    if (!node->lexeme) {
        setError(err, ERR_OUT_OF_MEMORY, ERR_POS_NONE);
        return 0;
    }
    strSliceCpy(start, numEnd, node->lexeme);

    *pp = p;
    return 1;
}

LexerNode *lex(const char *expr, CalcError *err) {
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
        } else if (isdigit((unsigned char)*p) || *p == '.') {
            LexerNode node;
            if (!scanNumber(expr, &p, &node, err)) {
                goto fail_cleanup;
            }

            nodes[length++] = node;
            goto expand;
        } else if (*p == '(' || *p == ')') {
            LexerNode node;
            node.pos = p - expr;
            node.type = *p == '(' ? TK_LBRACKET : TK_RBRACKET;
            node.lexeme = malloc(2 * sizeof(char));
            if (!node.lexeme) goto memfail;
            strSliceCpy(p, p + 1, node.lexeme);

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
            node.lexeme = malloc((len + 1) * sizeof(char));
            if (!node.lexeme) goto memfail;
            strSliceCpy(p, p + len, node.lexeme);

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
            free(nodes[i].lexeme);
        }
        free(nodes);
        return NULL;
    }

    LexerNode end = { .pos = p - expr, .lexeme = NULL, .type = TK_NULL };
    nodes[length++] = end;
    return nodes;
}

void freeLexerNode(LexerNode *nodes) {
    if (!nodes) return;

    for (LexerNode *p = nodes; p->type != TK_NULL; p++) {
        free(p->lexeme);
    }
    free(nodes);
}
