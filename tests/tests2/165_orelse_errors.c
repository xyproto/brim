int f(int);
struct S { int a; };
struct S g(void);

#if defined test_falls_through
int h(void) { int x = f(1) orelse { f(2); }; return x; }

#elif defined test_maybe_falls_through
int h(int c) { int x = f(1) orelse { if (c) return 0; }; return x; }

#elif defined test_struct_operand
int h(void) { struct S s = g() orelse g(); return s.a; }

#elif defined test_return_inside_defer
int h(void) { defer { f(1) orelse return 0; }; return 1; }

#elif defined test_slice_fallback_type
typedef int ints[:];
float fl[2];
int h(ints s) { ints t = s orelse fl; return t.len; }

#elif defined test_valid
void stop(void) __attribute__((noreturn));
int h(int c) {
  int x = f(1) orelse { if (c) return 0; else return 1; };
  int y = f(2) orelse { stop(); };
  long long z = (long long)f(3) orelse 4LL;
  int w = (f(4) < 5) orelse return 7;
  for (;;) { f(x) orelse continue; f(y) orelse break; }
  return x + y + (int)z + w + (int)sizeof(f(5) orelse 2);
}
#endif
