#if defined test_return_local_address
int *f(void) { int x = 1; return &x; }

#elif defined test_return_local_array
char *f(void) { char buf[16] = "brim"; return buf; }

#elif defined test_return_param_address
int *f(int x) { return &x; }

#elif defined test_return_member_address
struct S { int a, b; };
int *f(void) { struct S s = {1, 2}; return &s.b; }

#elif defined test_return_cast_address
void *f(void) { long x = 0; return (char *)&x + 1; }

#elif defined test_return_compound_literal
int *f(void) { return (int[]){1, 2, 3}; }

#elif defined test_return_local_slice
typedef int ints[:];
ints f(void) { int a[4] = {1, 2, 3, 4}; return a[1:3]; }

#elif defined test_return_array_as_slice
typedef int ints[:];
ints f(void) { int a[4] = {0}; return a; }

#elif defined test_return_vla_slice
typedef int ints[:];
ints f(int n) { int a[n]; return a[:]; }

#elif defined test_global_stores_local
int *gp;
void f(void) { int x = 1; gp = &x; }

#elif defined test_static_stores_local
void f(void) { static char *last; char buf[8]; last = buf; }

#elif defined test_global_member_stores_local
struct { int *p; } g;
void f(void) { int x = 1; g.p = &x; }

#elif defined test_global_slice_stores_local
int gs[:];
void f(void) { int a[4] = {0}; gs = a; }

#elif defined test_dangling_downgrade
#pragma comment(option, "-Wno-error=dangling-pointer")
int *gp;
void f(void) { int x = 1; gp = &x; gp = 0; }

#elif defined test_size_overflow
unsigned long f(void) { return sizeof(double) * (~0UL / 4); }

#elif defined test_size_overflow_sum
unsigned long f(void) { return sizeof(int) + ~0UL; }

#elif defined test_implicit_declaration
int f(void) { return undeclared(42); }

#elif defined test_valid
int g[4];
int *f1(void) { static int s; return &s; }
int *f2(int *p) { int *q = p; return q; }
int *f3(void) { return &g[2]; }
const char *f4(void) { return "literal"; }
int f5(void) { int x = 1, *p = &x; return *p; }
typedef int ints[:];
int *gp, gs[:];
ints f6(ints s) { return s[1:]; }
ints f7(void) { return g; }
ints f8(void) { static int a[3]; return a[:]; }
void f9(int *p) { gp = p; }
void f10(void) { static int a[2]; gs = a; gp = &a[1]; }
ints f11(void) { int a[2] = {0}, n = a[:].len; return g[:n]; }
int main(void) { int x = 1, a[4] = {0}; gp = &x; gs = a; return 0; }
#endif
