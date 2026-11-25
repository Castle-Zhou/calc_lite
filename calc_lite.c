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

#define CALC_STACK_LENGTH 2048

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

typedef double CalcNum;

static int parseNumberToken(const char *expr, const char **pp, CalcNum *out, CalcError *err) {
    const char *start = *pp;
    const char *p = start;

    if (*p == '.') {
        if (*(++p) == '.') {
            setError(err, ERR_SYNTAX, p - expr);
            return 1;
        }
        while (isdigit((unsigned char)*p)) p++;
    } else {
        while (isdigit((unsigned char)*p)) p++;
        if (*p == '.') {
            p++;
            while (isdigit((unsigned char)*p)) p++;
        }
    }

    char *s = strSliceDup(start, p, err);
    if (!s) return 1;

    char *end = NULL;
    CalcNum value = strtod(s, &end);
    int invalid = (end == s || *end != '\0');
    free(s);

    if (invalid) {
        setError(err, ERR_SYNTAX, p - expr);
        return 1;
    }

    *out = value;
    *pp = p;
    return 0;
}

static int opPriority(char op) {
    switch (op) {
    case '+':
    case '-':
        return 1;
    case '*':
    case '/':
        return 2;
    default:
        return 0;
    }
}

int calcOnce(const char *symbolStack, const int *symbolPosStack, int *symbolTop,
             CalcNum *numberStack, int *numberTop, CalcError *err) {
    if (*symbolTop <= 0) {
        goto syntax_err;
    }

    if (*numberTop < 2) {
        goto syntax_err;
    }

    char op = symbolStack[*symbolTop - 1];
    int opPos = symbolPosStack[*symbolTop - 1];
    if (op == '(' || op == ')') {
        goto syntax_err;
    }
    (*symbolTop)--;

    CalcNum b = numberStack[--(*numberTop)];
    CalcNum a = numberStack[--(*numberTop)];
    CalcNum res;

    switch(op) {
    case '+':
        res = a + b;
        break;
    case '-':
        res = a - b;
        break;
    case '*':
        res = a * b;
        break;
    case '/':
        if (fabs(b) < 1e-12) {
            setError(err, ERR_DIV_BY_ZERO, opPos);
            return 1;
        }
        res = a / b;
        break;
    default:
        setError(err, ERR_SYNTAX, opPos);
        return 1;
    }

    numberStack[(*numberTop)++] = res;
    return 0;

syntax_err:
    setError(err, ERR_SYNTAX, -2);
    return 1;
}

CalcNum calculate(const char *expr, CalcError *err) {
    char *symbolStack = malloc(CALC_STACK_LENGTH * sizeof(char));
    int *symbolPosStack = malloc(CALC_STACK_LENGTH * sizeof(int));
    int symbolTop = 0;
    if (!symbolStack || !symbolPosStack) {
        setError(err, ERR_OUT_OF_MEMORY, -1);
        free(symbolStack);
        free(symbolPosStack);
        return 0;
    }

    CalcNum *numberStack = malloc(CALC_STACK_LENGTH * sizeof(CalcNum));
    int numberTop = 0;
    if (!numberStack) {
        setError(err, ERR_OUT_OF_MEMORY, -1);
        free(symbolStack);
        free(symbolPosStack);
        return 0;
    }

    const char *p = expr;
    CalcNum res = 0;
    int wantANumber = 1;
    int sign = 1;

    while (*p) {
        // 一轮循环最多压 1 个数字、2 个符号（负号 + 括号）。
        if (numberTop + 1 > CALC_STACK_LENGTH || symbolTop + 2 > CALC_STACK_LENGTH) {
            setError(err, ERR_TOO_LONG, -1);
            goto cleanup;
        }

        if (isspace((unsigned char)*p)) {
            p++;
            continue;
        } else if (isdigit((unsigned char)*p) || *p == '.') {
            if (!wantANumber) {
                setError(err, ERR_SYNTAX, p - expr);
                goto cleanup;
            }

            CalcNum value;
            if (parseNumberToken(expr, &p, &value, err)) {
                goto cleanup;
            }

            numberStack[numberTop++] = value * sign;
            wantANumber = 0;
            sign = 1;
        } else if (*p == '+' || *p == '-' || *p == '*' || *p == '/') {
            if (wantANumber) {
                if (*p == '*' || *p == '/') {
                    setError(err, ERR_SYNTAX, p - expr);
                    goto cleanup;
                }

                // as negative.
                if (*p == '-') {
                    sign *= -1;
                }

                p++;
                continue;
            }

            while (symbolTop && opPriority(symbolStack[symbolTop - 1]) >= opPriority(*p)) {
                if (calcOnce(symbolStack, symbolPosStack, &symbolTop, numberStack, &numberTop, err)) {
                    setError(err, err->kind, p - expr);
                    goto cleanup;
                }
            }

            symbolPosStack[symbolTop] = p - expr;
            symbolStack[symbolTop++] = *p;
            wantANumber = 1;
            p++;
        } else if (*p == '(') {
            if (!wantANumber) {
                setError(err, ERR_SYNTAX, p - expr);
                goto cleanup;
            }

            if (sign == -1) {
                numberStack[numberTop++] = -1;
                symbolPosStack[symbolTop] = p - expr;
                symbolStack[symbolTop++] = '*';
                sign = 1;
            }

            symbolPosStack[symbolTop] = p - expr;
            symbolStack[symbolTop++] = *p;
            p++;
            wantANumber = 1;
        } else if (*p == ')') {
            if (wantANumber) {
                setError(err, ERR_SYNTAX, p - expr);
                goto cleanup;
            }

            while (symbolTop && symbolStack[symbolTop - 1] != '(') {
                if (calcOnce(symbolStack, symbolPosStack, &symbolTop, numberStack, &numberTop, err)) {
                    setError(err, err->kind, p - expr);
                    goto cleanup;
                }
            }

            if (symbolTop == 0) {
                setError(err, ERR_SYNTAX, p - expr);
                goto cleanup;
            }

            symbolTop--;
            p++;
            wantANumber = 0;
        } else {
            setError(err, ERR_INVALID_CHARACTER, p - expr);
            goto cleanup;
        }
    }

    while (symbolTop && numberTop >= 2) {
        if (calcOnce(symbolStack, symbolPosStack, &symbolTop, numberStack, &numberTop, err)) {
            setError(err, err->kind, p - expr);
            goto cleanup;
        }
    }

    if (numberTop == 0) {
        setError(err, ERR_NO_OPERAND, p - expr);
        goto cleanup;
    }

    if (wantANumber || symbolTop || numberTop >= 2) {
        setError(err, ERR_SYNTAX, p - expr);
        goto cleanup;
    }

    res = numberStack[0];

cleanup:
    free(symbolStack);
    free(symbolPosStack);
    free(numberStack);
    return res;
}

int runOnce(const char *input) {
    CalcError err = { .kind = ERR_NO_ERR, .pos = -1 };
    CalcNum res = calculate(input, &err);

    if (err.kind != ERR_NO_ERR) {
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

    printf("%.15g\n", res);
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