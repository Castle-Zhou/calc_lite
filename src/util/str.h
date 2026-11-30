#ifndef UTIL_STR_H
#define UTIL_STR_H

/**
 * Copy the half-open range [from, to) into out and terminate it.
 * @param from First character of the range.
 * @param to One past the last character of the range.
 * @param out Destination buffer; it must hold at least to - from + 1 bytes.
 */
void strSliceCpy(const char *from, const char *to, char *out);

/**
 * Duplicate the half-open range [from, to) into a new string.
 * @param from First character of the range.
 * @param to One past the last character of the range.
 * @return A NUL-terminated copy owned by the caller, or NULL when out of memory.
 */
char *strSliceDup(const char *from, const char *to);

/**
 * Reverse the characters of the inclusive range [from, to] in place.
 * @param from First character of the range.
 * @param to Last character of the range.
 */
void strReverseInPlace(char *from, char *to);

#endif // UTIL_STR_H
