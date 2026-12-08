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

#elif defined test_implicit_declaration
int f(void) { return undeclared(42); }

#elif defined test_valid
int g[4];
int *f1(void) { static int s; return &s; }
int *f2(int *p) { int *q = p; return q; }
int *f3(void) { return &g[2]; }
const char *f4(void) { return "literal"; }
int f5(void) { int x = 1, *p = &x; return *p; }
#endif
