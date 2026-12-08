typedef struct {
    int a;
} S;
extern int unk[];

#if defined test_not_iterable
void f(int *p) { for (int x : p) ; }

#elif defined test_static_variable
void f(int a[:]) { for (static int x : a) ; }

#elif defined test_array_variable
void f(int g[2][2]) { for (int r[2] : g) ; }

#elif defined test_discards_const
const int c[2];
void f(void) { for (int *p : c) *p = 0; }

#elif defined test_unknown_size
void f(void) { for (int x : unk) ; }

#elif defined test_element_mismatch
void f(S s[:]) { for (int x : s) ; }

#elif defined test_variable_scope
int f(int a[:]) { for (int x : a) ; return x; }

#elif defined test_old_for
int f(int a[:]) { int x; for (x : a) ; return x; }

#elif defined test_two_variables
void f(int a[:]) { for (int i = 0, x : a) ; }

#endif
