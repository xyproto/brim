struct S {
  int a;
};
void f(void) {}

#if defined test_struct
void t(struct S s) { println("{{s}}"); }

#elif defined test_int_slice
void t(int s[:]) { println("{{s}}"); }

#elif defined test_int_array
void t(void) { int a[2]; println("{{a}}"); }

#elif defined test_void
void t(void) { println("{{f()}}"); }

#elif defined test_unterminated
void t(int x) { println("{{x"); }

#elif defined test_empty
void t(void) { println("{{ }}"); }

#elif defined test_bad_spec
void t(int x) { println("{{x:%d}}"); }

#elif defined test_spec_mismatch
void t(cstr s) { println("{{s:d}}"); }

#elif defined test_slice_precision
void t(char s[:]) { println("{{s:.3}}"); }

#elif defined test_undeclared
void t(void) { println("{{nope}}"); }

#elif defined test_bad_expression
void t(void) { println("{{1 +}}"); }

#elif defined test_string_then_tokens
void t(void) { println("a" + 1); }

#endif
