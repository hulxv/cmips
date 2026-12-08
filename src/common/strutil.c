#include "common/strutil.h"

#include <ctype.h>
#include <string.h>

char *trim(char *s)
{
    char *end;
    while (isspace((unsigned char)*s)) s++;
    end = s + strlen(s);
    while (end > s && isspace((unsigned char)end[-1])) end--;
    *end = '\0';
    return s;
}

void strip_comment(char *s)
{
    int in_str = 0;
    for (; *s; s++) {
        if (in_str && *s == '\\' && s[1]) { s++; continue; }
        if (*s == '"') in_str = !in_str;
        else if (*s == '#' && !in_str) { *s = '\0'; return; }
    }
}

int is_number(const char *s, long long *value)
{
    int neg = 0, base = 10;
    long long v = 0;

    if (*s == '-' || *s == '+') { neg = (*s == '-'); s++; }
    if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) { base = 16; s += 2; }
    if (*s == '\0') return 0;

    for (; *s; s++) {
        int d;
        if (isdigit((unsigned char)*s)) d = *s - '0';
        else if (base == 16 && isxdigit((unsigned char)*s)) d = tolower((unsigned char)*s) - 'a' + 10;
        else return 0;
        v = v * base + d;
        if (v > 0xFFFFFFFFLL) return 0;
    }
    *value = neg ? -v : v;
    return 1;
}

int fits16(long long v)
{
    return v >= -32768LL && v <= 65535LL;
}

/* 1 or 2 digits, value <= max */
static int small_number(const char *s, int max)
{
    int v = 0, n = 0;
    for (; *s; s++, n++) {
        if (!isdigit((unsigned char)*s) || n >= 2) return 0;
        v = v * 10 + (*s - '0');
    }
    return n > 0 && v <= max;
}

int is_register(const char *s)
{
    static const char *const names[] = { "zero", "at", "gp", "sp", "fp", "ra" };
    size_t i;

    if (s[0] != '$' || s[1] == '\0') return 0;
    s++;
    if (isdigit((unsigned char)*s)) return small_number(s, 31);
    for (i = 0; i < sizeof names / sizeof names[0]; i++)
        if (strcmp(s, names[i]) == 0) return 1;
    if (s[1] == '\0' || s[2] != '\0' || !isdigit((unsigned char)s[1])) return 0;
    switch (s[0]) {
    case 'v': case 'k': return s[1] <= '1';
    case 'a':           return s[1] <= '3';
    case 's':           return s[1] <= '7';
    case 't':           return 1;
    default:            return 0;
    }
}

int is_freg(const char *s)
{
    return s[0] == '$' && s[1] == 'f' && small_number(s + 2, 31);
}

int is_name(const char *s)
{
    if (!(isalpha((unsigned char)*s) || *s == '_')) return 0;
    for (s++; *s; s++)
        if (!(isalnum((unsigned char)*s) || *s == '_')) return 0;
    return 1;
}
