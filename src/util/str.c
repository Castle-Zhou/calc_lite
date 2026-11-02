#include <util/str.h>

#include <stdlib.h>
#include <string.h>
#include <stdint.h>

void strSliceCpy(const char *from, const char *to, char *out) {
    memcpy(out, from, to - from);
    out[to - from] = '\0';
}

char *strSliceDup(const char *from, const char *to) {
    char *s = malloc((to - from + 1) * sizeof(char));
    if (!s) {
        return NULL;
    }

    strSliceCpy(from, to, s);
    return s;
}

void strReverseInPlace(char *from, char *to) {
    if ((uint64_t)from >= (uint64_t)to) return;
    char *p = from;
    char *q = to;
    while((uint64_t)p < (uint64_t)q) {
        char pccpy = *p;
        *p = *q;
        *q = pccpy;

        p++;
        q--;
    }
}
