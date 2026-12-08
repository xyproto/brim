void use(int);

#if defined test_return_in_defer
int f(void) { defer { return 1; } return 0; }

#elif defined test_goto_in_defer
void f(void) { defer { goto l; } l:; }

#elif defined test_break_in_defer
void f(void) { for (;;) { defer { break; } } }

#elif defined test_forward_goto_past_defer
void f(int x) { if (x) goto l; defer use(1); l: use(2); }

#elif defined test_backward_goto_into_defer_scope
void f(int x) { { defer use(1); l: use(2); } if (x) goto l; }

#elif defined test_case_past_defer
void f(int x) { switch (x) { case 0: defer use(1); case 1: use(2); } }

#elif defined test_valid
void f(int x) {
  defer use(0);
again:
  {
    defer { for (int i = 0; i < 2; i++) { if (i) break; use(i); } }
    if (x--) goto again;
  }
  switch (x) { case 0: { defer use(1); } case 1: use(2); }
  goto skip;
  { defer use(3); }
skip:
  use(4);
}
#endif
