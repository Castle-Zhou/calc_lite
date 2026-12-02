#ifndef UTIL_DEBUG_H
#define UTIL_DEBUG_H

#include <stdio.h>

#ifndef DEBUG
#define DEBUG 0
#endif

#if DEBUG
/**
 * Scope marker that prints the end of a function. Declared as a local by
 * TRACE_IN, so it runs on every return path, including early returns.
 */
typedef struct CalcTraceScope {
    const char *func;
} CalcTraceScope;

static inline void calcTraceExit(CalcTraceScope *scope) {
    fprintf(stderr, "%s ends.\n", scope->func);
}

/**
 * Trace the entry of a function and arrange for its exit to be traced too.
 * Must be the first statement of the function body.
 */
#define TRACE_IN()                                                          \
    CalcTraceScope calcTraceScope                                           \
        __attribute__((cleanup(calcTraceExit), unused)) = { __func__ };     \
    fprintf(stderr, "%s begins:\n", __func__)

/**
 * Print extra values on their own line, tagged with the function name.
 */
#define TRACE_VALUES(...)                                                   \
    do {                                                                    \
        fprintf(stderr, "  %s: ", __func__);                                \
        fprintf(stderr, __VA_ARGS__);                                       \
        fputc('\n', stderr);                                                \
    } while (0)
#else
#define TRACE_IN() ((void)0)
#define TRACE_VALUES(...) ((void)0)
#endif

#endif // UTIL_DEBUG_H
