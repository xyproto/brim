# Changes from C

* Array indexes known at compile time are checked against the array length.
* Array and VLA indexes are checked at run time, with a panic that names the file and line.
* Local variables without an initializer start out zeroed, unless marked `__attribute__((uninitialized))`.
* Returning the address of a local variable, or a slice of a local array, is an error.
* Storing the address of a local variable in a global or `static` is an error, except in `main`.
* Calling an undeclared function is an error.
* Pointer/integer conversions without a cast, incompatible pointer types, mismatched `return`, falling off the end of a non-`void` function and implicit `int` are errors; `-Wno-error=<name>` makes one a warning.
* printf/scanf format strings are checked against their arguments, also for functions with `__attribute__((format))`; `%n` in printf, unbounded `%s` in scanf and non-literal formats without arguments are errors.
* `defer stmt;` and `defer { ... }` run at scope exit, in reverse order, on every path out.
* `defer` cannot `return` or `goto`, and nothing may jump past a `defer` into its scope.
* `a orelse b` gives `a` unless it is zero, null or an empty slice, else `b`; `b` may also be `return`, `break`, `continue`, `goto` or a block that does not fall through.
* `T name[:]` declares a slice: a pointer and a length, with `.ptr` and `.len` members.
* Arrays and VLAs have a `.len` member with their element count, just like slices.
* Slice indexes are checked at run time, and arrays convert to slices implicitly.
* `x[lo:hi]`, `x[lo:]`, `x[:hi]` and `x[:]` slice arrays, slices and pointers, with checked bounds.
* `for (T x : xs)` loops over an array, VLA or slice; with `T *x`, `x` points at each element.
* `+` and `*` on `size_t` values that involve `sizeof` are checked for overflow, at compile time when constant and with a panic at run time.
* A run-time panic flushes standard output before it aborts.
* `-fno-safe` turns off run-time checks and zeroing.
* Source files may use the `.b` extension.
