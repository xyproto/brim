#if defined test_int_from_pointer
long f(int *p) { long x = p; return x; }

#elif defined test_pointer_from_int
int *f(long x) { return x; }

#elif defined test_incompatible_pointers
float *f(int *p) { return p; }

#elif defined test_return_without_value
int f(void) { return; }

#elif defined test_void_returns_value
void f(int x) { return x; }

#elif defined test_implicit_int
static n;

#elif defined test_reports_every_error
void g(int *);
void f(float *fp, long n) {
  int *ip = fp;
  g(n);
  g(fp);
}

#elif defined test_missing_return
int f(int x) {
    if (x)
        return 1;
}
int g(int x) {
    switch (x) {
    case 1:
        return 1;
    }
}

#elif defined test_downgrade
#pragma comment(option, "-Wno-error=incompatible-pointer-types")
float *f(int *p) { return p; }

#elif defined test_valid
#include <stddef.h>
void *v(int *p) { return p; }
int *w(void *p) { return p; }
int *n(void) { return NULL; }
long c(int *p) { return (long)p; }
float *d(int *p) { return (float *)p; }
void e(void) { return; }
int s(int x) {
    switch (x) {
    case 1:
        return 1;
    default:
        return 0;
    }
}
int l(int x) {
    for (;;)
        if (x)
            return x;
}
int main(void) {}
#endif
