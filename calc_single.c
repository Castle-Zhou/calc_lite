// A light calculator cli app.
// Valid characters: 0123456789()+-*/.
// Precision:        f64, 1e-12
// Author:           Zhou Chenyu
// C standard:       C11
// Note:             historical single-file reference, the maintained
//                   implementation lives in src/.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <ctype.h>
#include <unistd.h>

#define CALC_MAX_TOKENS 2048

/// error definition&implement starts here.
typedef enum CalcErrorKind {
    ERR_NO_ERR = 0,
    ERR_DIV_BY_ZERO,
    ERR_INVALID_ARITY,
    ERR_INVALID_CHARACTER,
    ERR_TOO_LONG,
    ERR_SYNTAX,
    ERR_OUT_OF_MEMORY,
    ERR_NO_OPERAND,
} CalcErrorKind;

typedef struct CalcError {
    CalcErrorKind kind;
    int pos;
} CalcError;

static const char *calcErrorStr(CalcErrorKind kind) {
    switch (kind) {
    case ERR_NO_ERR:            return "no error";
    case ERR_DIV_BY_ZERO:       return "division by zero";
    case ERR_INVALID_ARITY:     return "invalid arity";
    case ERR_INVALID_CHARACTER: return "invalid character";
    case ERR_TOO_LONG:          return "expression is too long";
    case ERR_SYNTAX:            return "syntax error";
    case ERR_OUT_OF_MEMORY:     return "out of memory";
    case ERR_NO_OPERAND:        return "no operand";
    default:                    return "unknown error";
    }
}

// pos is -1 stands that the error do not care the pos.
// pos is -2 stands that the error's causer do not know the pos,
//        you should re-call this fn with the right pos later.
//        Unfortunately, some error might never know their pos :(
static void setError(CalcError *err, CalcErrorKind kind, int pos) {
    if (err) { 
        if (err->kind == ERR_NO_ERR) {
            err->kind = kind;
            err->pos = pos;
        } else if (err->pos == -2 && err->kind == kind) {
            err->pos = pos;
        }
    }
}
/// error definition&implement ends here.

/// number type definition starts here.
typedef double CalcNum;
CalcNum *opAdd(CalcNum **, int,     CalcError *);
CalcNum *opSub(CalcNum **, int,     CalcError *);
CalcNum *opMul(CalcNum **, int,     CalcError *);
CalcNum *opDiv(CalcNum **, int,     CalcError *);
CalcNum *clone(CalcNum *,           CalcError *);
int      isZero(CalcNum *,          CalcError *);
CalcNum *parseFromStr(const char *, CalcError *);
char    *format(CalcNum *,          CalcError *);
/// number type definition ends here.

/// lexer definition starts here.
typedef enum TokenType {
    TK_NULL,
    TK_NUMBER,   // (\d+(\.\d*)?|\.\d+)
    TK_OPERATOR, // +-\*/
    TK_LBRACKET, // \(
    TK_RBRACKET, // \)
} TokenType;

typedef struct LexerNode {
    char     *raw;
    int       pos;
    TokenType type;
} LexerNode;

LexerNode *lex(const char *expr, CalcError *err);
static void freeLexerNode(LexerNode *);
/// lexer definition ends here.

/// parser definition starts here.
typedef struct CSTNode {
    char            *raw;
    int              pos;
    int              arity;
    struct CSTNode **children;
} CSTNode;

static CSTNode *newCSTNode(const LexerNode *, int, CalcError *);
static void freeCSTNode(CSTNode *);
CSTNode *parse(LexerNode *, CalcError *);
/// parser definition ends here.

/// AST definition starts here.
typedef CalcNum *(*OpFn)(CalcNum **, int, CalcError *);
static OpFn opFromRaw(const char *);

typedef struct ASTNode {
    // as is a CalcNum* or a OpFn.
    // when type is ATOM,     as is a CalcNum *.
    // when type is OPERATOR, as is a OpFn.
    union {
        CalcNum *num;
        OpFn     op;
    } as;
    // arity is the operator number of the node.
    // when arity is 0,              this node is an atom.
    // when arity is greater than 0, this node is an operator with the given number of children.
    int arity;
    // the length of this ASTNode* array is arity.
    struct ASTNode **children;
    // the token's position.
    int pos;
} ASTNode;

ASTNode *buildAST(CSTNode *, CalcError *);
CalcNum *evaluate(ASTNode *, CalcError *);

static ASTNode *newAtomNode(CalcNum *, int, CalcError *);
static ASTNode *newOpNode(OpFn, int, int, CalcError *);
static void freeASTNode(ASTNode *);
/// AST definition ends here.

CalcNum *calculate(const char *expr, CalcError *err) {
    if (err) {
        err->kind = ERR_NO_ERR;
        err->pos = -1;
    }

    LexerNode *lexNodes = lex(expr, err);
    if (!lexNodes) {
        return NULL;
    }

    CSTNode *cstHead = parse(lexNodes, err);
    freeLexerNode(lexNodes);
    if (!cstHead) {
        return NULL;
    }

    ASTNode *astHead = buildAST(cstHead, err);
    freeCSTNode(cstHead);
    if (!astHead) {
        return NULL;
    }

    CalcNum *res = evaluate(astHead, err);
    freeASTNode(astHead);
    return res;
}

static int runOnce(const char *input) {
    CalcError err = { .kind = ERR_NO_ERR, .pos = -1 };
    CalcNum *res = calculate(input, &err);
    if (!res) {
        if (err.pos >= 0) {
            fprintf(stderr, "error at %d: %s\n", err.pos, calcErrorStr(err.kind));
            fprintf(stderr, " |\t%s\n", input);
            fprintf(stderr, " |\t");
            for (int i = 0; i < err.pos; i++) {
                fprintf(stderr, " ");
            }
            fprintf(stderr, "^\n");
        } else {
            fprintf(stderr, "error: %s\n", calcErrorStr(err.kind));
        }
        return 1;
    }

    char *s = format(res, &err);
    free(res);

    if (s) {
        printf("%s\n", s);
    } else {
        fprintf(stderr, "error: %s\n", calcErrorStr(err.kind));
        return 1;
    }

    free(s);
    return 0;
}

int main(int argc, char **argv) {
    if (argc > 1) {
        // cli mode.
        for (int i = 1; i < argc; i++) {
            int code = runOnce(argv[i]);
            if (code == 1) {
                fprintf(stderr, "at argument #%d\n", i);
                return 1;
            }
        }
        return 0;
    } else {
        // repl mode.
        int interactive = isatty(STDIN_FILENO);
        char *line = NULL;
        size_t bufsize = 0;
        int code = 0;

        for (;;) {
            if (interactive) {
                printf("> ");
            }

            int n = getline(&line, &bufsize, stdin);
            if (n < 0) break;

            while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r')) {
                line[--n] = '\0';
            }
            const char *p = line;

            // skip the void line.
            while (*p && isspace((unsigned char)*p)) {
                p++;
            }
            if (!*p) continue;

            code = runOnce(p);
        }

        free(line);
        if (interactive) {
            puts("");
        }
        return code;
    }

    return 0;
}

/// number type inplement starts here.
CalcNum *opAdd(CalcNum **nums, int arity, CalcError *err) {
    if (arity <= 0) {
        setError(err, ERR_INVALID_ARITY, -2);
        return NULL;
    }

    CalcNum *res = malloc(sizeof(CalcNum));
    if (!res) {
        setError(err, ERR_OUT_OF_MEMORY, -1);
        return NULL;
    }

    *res = 0;
    for (int i = 0; i < arity; i++) {
        *res += *nums[i];
    }
    return res;
}

CalcNum *opSub(CalcNum **nums, int arity, CalcError *err) {
    if (arity <= 0) {
        setError(err, ERR_INVALID_ARITY, -2);
        return NULL;
    }

    CalcNum *res = malloc(sizeof(CalcNum));
    if (!res) {
        setError(err, ERR_OUT_OF_MEMORY, -1);
        return NULL;
    }

    if (arity == 1) {
        *res = -*nums[0];
        return res;
    }

    *res = *nums[0];
    for (int i = 1; i < arity; i++) {
        *res -= *nums[i];
    }

    return res;
}

CalcNum *opMul(CalcNum **nums, int arity, CalcError *err) {
    if (arity <= 0) {
        setError(err, ERR_INVALID_ARITY, -2);
        return NULL;
    }

    CalcNum *res = malloc(sizeof(CalcNum));
    if (!res) {
        setError(err, ERR_OUT_OF_MEMORY, -1);
        return NULL;
    }

    *res = 1;
    for (int i = 0; i < arity; i++) {
        *res *= *nums[i];
    }
    return res;
}

CalcNum *opDiv(CalcNum **nums, int arity, CalcError *err) {
    if (arity <= 0) {
        setError(err, ERR_INVALID_ARITY, -2);
        return NULL;
    }

    CalcNum *res = malloc(sizeof(CalcNum));
    if (!res) {
        setError(err, ERR_OUT_OF_MEMORY, -1);
        return NULL;
    }

    if (arity == 1) {
        if (isZero(nums[0], err)) {
            setError(err, ERR_DIV_BY_ZERO, -2);
            goto fail;
        }
        
        *res = 1.0 / *nums[0];
        return res;
    }

    *res = *nums[0];
    for (int i = 1; i < arity; i++) {
        if (isZero(nums[i], err)) {
            setError(err, ERR_DIV_BY_ZERO, -2);
            goto fail;
        }

        *res /= *nums[i];
    }

    return res;

fail:
    free(res);
    return NULL;
}

CalcNum *clone(CalcNum *num, CalcError *err) {
    if (!num) {
        setError(err, ERR_NO_OPERAND, -1);
        return NULL;
    }

    CalcNum *res = malloc(sizeof(CalcNum));
    if (!res) {
        setError(err, ERR_OUT_OF_MEMORY, -1);
        return NULL;
    }

    *res = *num;
    return res;
}

int isZero(CalcNum *num, CalcError *err) {
    if (!num) {
        setError(err, ERR_NO_OPERAND, -1);
        return 1;
    }
    return fabs(*num) < 1e-12;
}

CalcNum *parseFromStr(const char *s, CalcError *err) {
    CalcNum *num = malloc(sizeof(CalcNum));
    if (!num) {
        setError(err, ERR_OUT_OF_MEMORY, -1);
        return NULL;
    }

    char *end = NULL;
    *num = strtod(s, &end);
    if (end == s || *end != '\0') {
        free(num);
        setError(err, ERR_SYNTAX, -2);
        return NULL;
    }

    return num;
}

char *format(CalcNum *num, CalcError *err) {
    if (!num) {
        setError(err, ERR_NO_OPERAND, -1);
        return NULL;
    }

    char buf[128];
    snprintf(buf, sizeof(buf), "%.15g", *num);

    int n = strlen(buf);
    char *s = malloc(n + 1);
    if (!s) {
        setError(err, ERR_OUT_OF_MEMORY, -1);
        return NULL;
    }

    memcpy(s, buf, n + 1);
    return s;
}
/// number type implements ends here.

/// lexer implement starts here.
static void strSliceCpy(const char *from, const char *to, char *out) {
    memcpy(out, from, to - from);
    out[to - from] = '\0';
}

static char *strSliceDup(const char *from, const char *to, CalcError *err) {
    char *s = malloc((to - from + 1) * sizeof(char));
    if (!s) {
        setError(err, ERR_OUT_OF_MEMORY, -1);
        return NULL;
    }

    strSliceCpy(from, to, s);
    return s;
}

LexerNode *lex(const char *expr, CalcError *err) {
    if (!expr) {
        setError(err, ERR_NO_OPERAND, -1);
        return NULL;
    }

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
        } else if (*p == '+' || *p == '-' || *p == '*' || *p == '/') {
            LexerNode node;
            node.pos = p - expr;
            node.type = TK_OPERATOR;
            node.raw = malloc(2 * sizeof(char));
            if (!node.raw) goto memfail;
            strSliceCpy(p, p + 1, node.raw);

            p++;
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
            setError(err, ERR_INVALID_CHARACTER, p - expr);
            goto fail_cleanup;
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
        setError(err, ERR_OUT_OF_MEMORY, -1);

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

static void freeLexerNode(LexerNode *nodes) {
    if (!nodes) return;

    for (LexerNode *p = nodes; p->type != TK_NULL; p++) {
        free(p->raw);
    }
    free(nodes);
}
/// lexer implement ends here.

/// parser implement starts here.
typedef struct Parser {
    LexerNode *tokens;
    int        index;
} Parser;

static OpFn opFromRaw(const char *raw) {
    if (!raw || raw[1] != '\0') {
        return NULL;
    }
    
    switch (raw[0]) {
    case '+': return opAdd;
    case '-': return opSub;
    case '*': return opMul;
    case '/': return opDiv;
    default:  return NULL;
    }
}

static CSTNode *newCSTNode(const LexerNode *token, int arity, CalcError *err) {
    CSTNode *node = malloc(sizeof(CSTNode));
    if (!node) {
        setError(err, ERR_OUT_OF_MEMORY, -1);
        return NULL;
    }

    node->raw = strSliceDup(token->raw, token->raw + strlen(token->raw), err);
    if (!node->raw) {
        free(node);
        return NULL;
    }

    node->pos = token->pos;
    node->arity = arity;
    node->children = arity ? calloc(arity, sizeof(CSTNode *)) : NULL;
    if (arity && !node->children) {
        free(node->raw);
        free(node);
        setError(err, ERR_OUT_OF_MEMORY, -1);
        return NULL;
    }

    return node;
}

static LexerNode *peekToken(Parser *parser) {
    return &parser->tokens[parser->index];
}

static void consumeToken(Parser *parser) {
    if (peekToken(parser)->type != TK_NULL) {
        parser->index++;
    }
}

static int isMatchOperator(LexerNode *token, const char *ops) {
    return token->type == TK_OPERATOR && token->raw && strchr(ops, token->raw[0]);
}

// expr    := term  (('+'|'-') term ))*
static CSTNode *parseExpr(Parser *, CalcError *);
// term    := unary (('*'|'/') unary))*
static CSTNode *parseTerm(Parser *, CalcError *);
// unary   := ('+'|'-') unary | primary
static CSTNode *parseUnary(Parser *, CalcError *);
// primary := number | '(' expr ')'
static CSTNode *parsePrimary(Parser *, CalcError *);

static void freeCSTNode(CSTNode *node) {
    if (!node) return;
    for (int i = 0; i < node->arity; i++) {
        freeCSTNode(node->children[i]);
    }

    free(node->children);
    free(node->raw);
    free(node);
}

CSTNode *parse(LexerNode *tokens, CalcError *err) {
    if (!tokens) {
        setError(err, ERR_NO_OPERAND, -1);
        return NULL;
    }

    Parser parser = {
        .tokens = tokens,
        .index  = 0,
    };

    CSTNode *root = parseExpr(&parser, err);
    if (!root) {
        return NULL;
    }

    if (peekToken(&parser)->type != TK_NULL) {
        setError(err, ERR_SYNTAX, peekToken(&parser)->pos);
        freeCSTNode(root);
        return NULL;
    }

    return root;
}

static CSTNode *parseExpr(Parser *parser, CalcError *err) {
    CSTNode *acc = parseTerm(parser, err);
    if (!acc) return NULL;

    while (isMatchOperator(peekToken(parser), "+-")) {
        LexerNode *opToken = peekToken(parser);
        consumeToken(parser);

        CSTNode *rhs = parseTerm(parser, err);
        if (!rhs) {
            freeCSTNode(acc);
            return NULL;
        }

        CSTNode *node = newCSTNode(opToken, 2, err);
        if (!node) {
            freeCSTNode(acc);
            freeCSTNode(rhs);
            return NULL;
        }

        // left associate
        node->children[0] = acc;
        node->children[1] = rhs;
        acc = node;
    }

    return acc;
}

static CSTNode *parseTerm(Parser *parser, CalcError *err) {
    CSTNode *acc = parseUnary(parser, err);
    if (!acc) return NULL;

    while (isMatchOperator(peekToken(parser), "*/")) {
        LexerNode *opToken = peekToken(parser);
        consumeToken(parser);

        CSTNode *rhs = parseUnary(parser, err);
        if (!rhs) {
            freeCSTNode(acc);
            return NULL;
        }

        CSTNode *node = newCSTNode(opToken, 2, err);
        if (!node) {
            freeCSTNode(acc);
            freeCSTNode(rhs);
            return NULL;
        }

        // left associate
        node->children[0] = acc;
        node->children[1] = rhs;
        acc = node;
    }

    return acc;
}

static CSTNode *parseUnary(Parser *parser, CalcError *err) {
    LexerNode *token = peekToken(parser);

    if (!isMatchOperator(token, "+-")) {
        // not prefix + or -.
        return parsePrimary(parser, err);
    }

    consumeToken(parser);

    CSTNode *operand = parseUnary(parser, err);
    if (!operand) return NULL;

    if (token->raw[0] == '+') {
        return operand;
    }

    CSTNode *node = newCSTNode(token, 1, err);
    if (!node) {
        freeCSTNode(operand);
        return NULL;
    }

    node->children[0] = operand;
    return node;
}

static CSTNode *parsePrimary(Parser *parser, CalcError *err) {
    LexerNode *token = peekToken(parser);

    if (token->type == TK_NUMBER) {
        CSTNode *node = newCSTNode(token, 0, err);
        if (!node) {
            return NULL;
        }

        consumeToken(parser);
        return node;
    } else if (token->type == TK_LBRACKET) {
        int start = token->pos;
        consumeToken(parser);

        CSTNode *exprNode = parseExpr(parser, err);
        if (!exprNode) {
            return NULL;
        }

        if (peekToken(parser)->type != TK_RBRACKET) {
            setError(err, ERR_SYNTAX, start);
            freeCSTNode(exprNode);
            return NULL;
        }

        // bracket ends here, take off the brackets.
        consumeToken(parser);
        return exprNode;
    }

    setError(err, ERR_SYNTAX, token->pos);
    return NULL;
}
/// parser implement ends here.

/// AST implement starts here.
ASTNode *buildAST(CSTNode *cstNode, CalcError *err) {
    if (!cstNode) {
        setError(err, ERR_NO_OPERAND, -1);
        return NULL;
    }

    if (cstNode->arity == 0) {
        CalcNum *num = parseFromStr(cstNode->raw, err);
        if (!num) {
            setError(err, err->kind, cstNode->pos);
            return NULL;
        }

        ASTNode *node = newAtomNode(num, cstNode->pos, err);
        if (!node) {
            free(num);
            setError(err, ERR_SYNTAX, cstNode->pos);
            return NULL;
        }

        return node;
    } else {
        OpFn fn = opFromRaw(cstNode->raw);
        if (!fn) {
            setError(err, ERR_SYNTAX, cstNode->pos);
            return NULL;
        }

        ASTNode *node = newOpNode(fn, cstNode->arity, cstNode->pos, err);
        if (!node) {
            return NULL;
        }

        for (int i = 0; i < cstNode->arity; i++) {
            node->children[i] = buildAST(cstNode->children[i], err);
            if (!node->children[i]) {
                freeASTNode(node);
                return NULL;
            }
        }

        return node;
    }
}

CalcNum *evaluate(ASTNode *curr, CalcError *err) {
    if (!curr) {
        setError(err, ERR_NO_OPERAND, -1);
        return NULL;
    }

    if (curr->arity == 0) {
        return clone(curr->as.num, err);
    } else {
        CalcNum **nums = malloc(curr->arity * sizeof(CalcNum *));
        if (!nums) {
            setError(err, ERR_OUT_OF_MEMORY, -1);
            return NULL;
        }

        for (int i = 0; i < curr->arity; i++) {
            nums[i] = evaluate(curr->children[i], err);
            if (!nums[i]) {
                for (int j = 0; j < i; j++) {
                    free(nums[j]);
                }
                free(nums);
                return NULL;
            }
        }

        CalcNum *res = curr->as.op(nums, curr->arity, err);
        if (!res) {
            setError(err, err->kind, curr->pos);
        }

        for (int i = 0; i < curr->arity; i++) {
            free(nums[i]);
        }
        free(nums);
        return res;
    }
}

static ASTNode *newAtomNode(CalcNum *num, int pos, CalcError *err) {
    ASTNode *n = malloc(sizeof(ASTNode));
    if (!n) {
        setError(err, ERR_OUT_OF_MEMORY, -1);
        return NULL;
    }

    n->arity = 0;
    n->as.num = num;
    n->children = NULL;
    n->pos = pos;
    return n;
}

static ASTNode *newOpNode(OpFn fn, int arity, int pos, CalcError *err) {
    if (arity <= 0) {
        setError(err, ERR_INVALID_ARITY, -2);
        return NULL;
    }

    ASTNode *n = malloc(sizeof(ASTNode));
    if (!n) {
        setError(err, ERR_OUT_OF_MEMORY, -1);
        return NULL;
    }

    n->children = calloc(arity, sizeof(ASTNode *));
    if (!n->children) {
        setError(err, ERR_OUT_OF_MEMORY, -1);
        free(n);
        return NULL;
    }

    n->arity = arity;
    n->as.op = fn;
    n->pos = pos;
    return n;
}

static void freeASTNode(ASTNode *node) {
    if (!node) return;

    for (int i = 0; i < node->arity; i++) {
        freeASTNode(node->children[i]);
    }
    free(node->children);

    if (node->arity == 0) {
        free(node->as.num);
    }

    free(node);
}
/// AST implement ends here.
