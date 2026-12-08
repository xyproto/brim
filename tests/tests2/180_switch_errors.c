int x;

#if defined test_fallthrough_last
void f(void) { switch (x) { case 1: x++; fallthrough; } }

#elif defined test_fallthrough_not_last
void f(void) { switch (x) { case 1: fallthrough; x++; case 2: x--; } }

#elif defined test_fallthrough_nested
void f(void) { switch (x) { case 1: if (x) fallthrough; case 2: x--; } }

#elif defined test_fallthrough_outside
void f(void) { for (;;) { fallthrough; } }

#elif defined test_unknown_label
void f(void) { for (;;) break NOPE; }

#elif defined test_continue_switch
void f(void) { S: switch (x) { case 1: for (;;) continue S; } }

#elif defined test_label_not_enclosing
void f(void) { L: for (;;) { } for (;;) break L; }

#elif defined test_label_on_statement
void f(void) { L: x = 1; for (;;) break L; }

#elif defined test_break_in_defer
void f(void) { L: for (;;) { defer { break L; } } }

#endif
