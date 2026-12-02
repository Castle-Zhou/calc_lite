#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <ctype.h>

#include <cli.h>
#include <util/debug.h>

int main(int argc, char **argv) {
    TRACE_IN();
    if (argc > 1) {
        for (int i = 1; i < argc; i++) {
            RunStatus code = runOnce(argv[i], stdout, stderr);
            if (code != RUN_OK) {
                fprintf(stderr, "at argument #%d\n", i);
                return code;
            }
        }
        return 0;
    } else {
        // repl mode.
        int interactive = isatty(STDIN_FILENO);
        char *line = NULL;
        size_t bufsize = 0;
        RunStatus code = RUN_OK;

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

            code = runOnce(p, stdout, stderr);
        }

        free(line);
        if (interactive) {
            puts("");
        }
        return code;
    }

    return 0;
}
