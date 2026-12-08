# Changes from C

* Array indexes known at compile time are checked against the array length.
* Array and VLA indexes are checked at run time, with a panic that names the file and line.
* Local variables without an initializer start out zeroed, unless marked `__attribute__((uninitialized))`.
* Returning the address of a local variable is an error.
* Calling an undeclared function is an error.
* `defer stmt;` and `defer { ... }` run at scope exit, in reverse order, on every path out.
* `defer` cannot `return` or `goto`, and nothing may jump past a `defer` into its scope.
* `a orelse b` gives `a` unless it is zero or null, else `b`; `b` may also be `return`, `break`, `continue`, `goto` or a block that does not fall through.
* `-fno-safe` turns off run-time checks and zeroing.
