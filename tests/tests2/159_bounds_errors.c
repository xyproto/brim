#if defined test_past_end
int a[3];
int f(void) { return a[3]; }

#elif defined test_negative
int a[3];
int f(void) { return a[-1]; }

#elif defined test_address_past_end
int a[3];
int *f(void) { return &a[4]; }

#elif defined test_inner_dimension
int m[2][3];
int f(void) { return m[1][3]; }

#elif defined test_reversed
int a[3];
int f(void) { return 3 [a]; }

#elif defined test_member
struct S {
  int x[4];
  int y;
};
int f(struct S *s) { return s->x[4]; }

#elif defined test_static_init
int a[3];
int *p = &a[4];

#elif defined test_valid
struct H {
  int n;
  char d[1];
};
int a[3], m[2][3];
int *end = &a[3];
int f(struct H *h, int *p) {
  return a[2] + m[1][2] + h->d[7] + (int)sizeof a[9] + (int)(&m[2] - m) + p[5];
}
#endif
