# Changes from C

* Array indexes known at compile time are checked against the array length.
* Array and VLA indexes are checked at run time, with a panic that names the file and line.
* Local variables without an initializer start out zeroed, unless marked `__attribute__((uninitialized))`.
* `-fno-safe` turns off run-time checks and zeroing.
