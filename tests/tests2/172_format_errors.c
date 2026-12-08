#include <stdarg.h>
#include <stdio.h>

void logf(int level, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
int s[:];

#if defined test_int_for_long
void f(long n) { printf("%d\n", n); }

#elif defined test_int_for_string
void f(int n) { printf("%s\n", n); }

#elif defined test_slice_for_string
void f(void) { printf("%s\n", s); }

#elif defined test_unsigned_for_long_long
void f(unsigned long long n) { printf("%u\n", n); }

#elif defined test_too_few
void f(int a) { printf("%d %d\n", a); }

#elif defined test_too_many
void f(int a, int b) { printf("%d\n", a, b); }

#elif defined test_percent_n
void f(int *n) { printf("abc%n\n", n); }

#elif defined test_not_literal
void f(char *msg) { printf(msg); }

#elif defined test_not_literal_array
char buf[64];
void f(void) { fprintf(stderr, buf); }

#elif defined test_unknown
void f(int a) { printf("%k\n", a); }

#elif defined test_trailing
void f(void) { printf("100%"); }

#elif defined test_star_width
void f(long w, int a) { printf("%*d\n", w, a); }

#elif defined test_scanf_unbounded
void f(char *name) { scanf("%s", name); }

#elif defined test_scanf_set_unbounded
void f(char *line) { sscanf("x", "%[^\n]", line); }

#elif defined test_scanf_not_pointer
void f(int n) { scanf("%d", n); }

#elif defined test_scanf_float
void f(double *d) { scanf("%f", d); }

#elif defined test_scanf_short
void f(int *h) { scanf("%hd", h); }

#elif defined test_attribute
void f(void) { logf(1, "%s", 42); }

#elif defined test_long_double
void f(double d) { printf("%Lf\n", d); }

#elif defined test_downgrade
#pragma comment(option, "-Wno-error=format")
void f(long n) { printf("%d\n", n); }

#elif defined test_valid
#include <stddef.h>
#include <inttypes.h>
struct P {
    char name[16];
};
void vlog(const char *fmt, va_list ap) { vprintf(fmt, ap); }
void f(int i, long l, long long ll, unsigned char uc, short sh, float fl,
       double d, long double ld, void *p, char *str, struct P *ps, ptrdiff_t pd,
       intmax_t im, uint64_t u64, _Bool b) {
    char word[32], *dyn, c;
    int n;
    unsigned char hh;
    double dd;
    long double ldd;
    printf("%d %i %u %x %X %o %c %hhd %hd %d %d\n", i, i, i, i, i, i, i, uc, sh,
           sh, b);
    printf("%ld %lu %lld %llu %Ld %zu %td %jd\n", l, l, ll, ll, ll, sizeof p, pd,
           im);
    printf("%f %e %g %a %5.2f %-8.3G %Lf\n", fl, d, d, d, d, d, ld);
    printf("%s %.3s %.*s %*d %p %% %" PRIu64 "\n", str, str, i, str, i, i, p,
           u64);
    printf("%s %-16s|\n", ps->name, word);
    printf(i ? "yes\n" : "no\n");
    printf("%1$d %1$d\n", i);
    printf("%m\n");
    fputs(str, stdout);
    logf(1, "%s=%d\n", str, i);
    scanf("%31s %d %hhu %lf %Lf %c %n", word, &n, &hh, &dd, &ldd, &c, &n);
    sscanf(str, "%99[^\n] %ms %*s %*d", word, &dyn);
    sscanf(str, "%15[a-z]%x", ps->name, &n);
}
#endif
