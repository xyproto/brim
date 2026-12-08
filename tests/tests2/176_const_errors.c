int n;

#if defined test_not_constant
const A = n;

#elif defined test_string
const S = "text";

#elif defined test_pointer
const P = (void *)0;

#elif defined test_redeclared
const A = 1;
const A = 2;

#elif defined test_assign
const A = 1;
void f(void) { A = 2; }

#elif defined test_address
const A = 1;
const int *p = &A;

#elif defined test_no_value
const x;

#elif defined test_trailing_comma
const A = 1, ;

#endif
