#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <ctype.h>

#include <num/calcnum.h>
#include <util/error.h>
#include <calc.h>
#include <num/bigint.h>

/**
 * Evaluate one expression, print the result on stdout and report a failure on
 * stderr.
 * @param input NUL-terminated expression to evaluate.
 * @return 0 when the result was printed, 1 when evaluation or formatting
 *     failed.
 */
static int runOnce(const char *input);

static int runOnce(const char *input) {
    CalcError err = { .kind = ERR_NO_ERR, .pos = ERR_POS_UNKNOWN };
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
    calcNumFree(res);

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
