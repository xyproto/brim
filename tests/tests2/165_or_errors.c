int f(int);
struct S { int a; };
struct S g(void);

#if defined test_falls_through
int h(void) { int x = f(1) or { f(2); }; return x; }

#elif defined test_maybe_falls_through
int h(int c) { int x = f(1) or { if (c) return 0; }; return x; }

#elif defined test_struct_operand
int h(void) { struct S s = g() or g(); return s.a; }

#elif defined test_return_inside_defer
int h(void) { defer { f(1) or return 0; }; return 1; }

#elif defined test_slice_fallback_type
typedef int ints[:];
float fl[2];
int h(ints s) { ints t = s or fl; return t.len; }

#elif defined test_valid
void stop(void) __attribute__((noreturn));
int h(int c) {
  int x = f(1) or { if (c) return 0; else return 1; };
  int y = f(2) or { stop(); };
  long long z = (long long)f(3) or 4LL;
  int w = (f(4) < 5) or return 7;
  for (;;) { f(x) or continue; f(y) or break; }
  return x + y + (int)z + w + (int)sizeof(f(5) or 2);
}
#endif
