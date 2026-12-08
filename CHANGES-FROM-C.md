# Changes from C

* Array indexes known at compile time are checked against the array length.
* Array and VLA indexes are checked at run time, with a panic that names the file and line.
* Local variables without an initializer start out zeroed, unless marked `__attribute__((uninitialized))`.
* Returning the address of a local variable is an error.
* Calling an undeclared function is an error.
* `-fno-safe` turns off run-time checks and zeroing.
