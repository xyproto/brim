int a[4];
int *p;

#if defined test_start_after_end
int f(void) { return a[3:1].len; }

#elif defined test_end_past_length
int f(void) { return a[1:5].len; }

#elif defined test_pointer_needs_end
int f(void) { return p[2:].len; }

#elif defined test_not_sliceable
int f(int x) { return x[1:2].len; }

#elif defined test_element_mismatch
float g[2];
void f(void) { int s[:] = g; }

#elif defined test_discards_const
void f(void) { const int c[:] = a; int s[:] = c; }

#elif defined test_index_not_integer
int f(int s[:]) { return s[1.5]; }

#elif defined test_void_slice
void f(void) { void v[:]; }

#elif defined test_vla_elements
void f(int n) { int s[:][n]; }

#elif defined test_valid
int all[:] = a;
const int part[:] = {a + 1, 2};
typedef char str[:];
struct Mesh { const char *name; float verts[:]; };
str word(char s[:]) { return s[1:3]; }
int sum(int s[:][:]) { return s[0][0] + (int)s.len; }
void f(void) {
  const int c[:] = a;
  int s[:] = a[:], t[:] = s[1:][1:];
  int *q = &s[4];
  (void)c; (void)t; (void)q; (void)p[0:2];
}
#elif defined test_len_unknown_size
extern int u[];
unsigned long f(void) { return u.len; }

#elif defined test_array_other_member
unsigned long f(void) { return a.size; }

#elif defined test_len_flexible_member
struct F { int n; int items[]; };
unsigned long f(struct F *p) { return p->items.len; }

#endif
