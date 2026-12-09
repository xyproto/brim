# Brim

This is a fork of the Tiny C compiler (`tcc`) + some syntax improvements + some memory safety.

The Tiny C compiler is written by Fabrice Bellard. He also has several other excellent projects.

"The Brim programming languages" is just a dialect of C.

Brim is a dialect of C (ANSI C + most of C99 + some GNUC extensions including inline Assembly + some Brim-specific additions).

The intended use is to distribute the compiler together with the Tiny Hat Linux distro to be used for game and graphics programming.

The safety and syntax might be useful for other purposes too.

### Example programs

Here is a program that demonstrates the use of SDL3 and some features like `defer`, `println`, `or` and additional uses of `const`:

```c
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>

const WIDTH = 620;
const HEIGHT = 387;
const MAX_FRAMES = 300;

static int fail(cstr what) {
  fprintf(stderr, "%s failed: %s\n", what, SDL_GetError());
  return EXIT_FAILURE;
}

int main(void) {
  SDL_Init(SDL_INIT_VIDEO) or return fail("SDL_Init");
  defer SDL_Quit();

  SDL_Window *window = SDL_CreateWindow("Hello World!", WIDTH, HEIGHT, 0) or
      return fail("SDL_CreateWindow");
  defer SDL_DestroyWindow(window);

  SDL_Renderer *renderer = SDL_CreateRenderer(window, NULL) or
      return fail("SDL_CreateRenderer");
  defer SDL_DestroyRenderer(renderer);

  SDL_IOStream *file = SDL_IOFromFile("img/grumpy-cat.bmp", "rb") or
      return fail("SDL_IOFromFile");
  SDL_Surface *bmp = SDL_LoadBMP_IO(file, true) or
      return fail("SDL_LoadBMP_IO");
  defer SDL_DestroySurface(bmp);

  SDL_Texture *tex = SDL_CreateTextureFromSurface(renderer, bmp) or
      return fail("SDL_CreateTextureFromSurface");
  defer SDL_DestroyTexture(tex);

  println("Starting main loop...");
  int frames = 0;
  for (bool running = true; running;) {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
      if (event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_KEY_DOWN) {
        running = false;
      }
    }

    SDL_RenderClear(renderer);
    SDL_RenderTexture(renderer, tex, NULL, NULL);
    SDL_RenderPresent(renderer);
    SDL_Delay(16);

    if (++frames % 60 == 0) {
      println("Frame: {{frames}}");
    }
    if (frames >= MAX_FRAMES) {
      println("Max frames reached");
      running = false;
    }
  }
  println("Exited after {{frames}} frames");
  return EXIT_SUCCESS;
}
```

And here is a program that demonstrates some of the differences from regular C:

```c
#include <stdio.h>
#include <stdlib.h>

typedef struct { float x, y; } Vec2;

const MAX_LIVES = 9, SCALE = 2.0;                    // named constants: the type comes from the value

// static int *dangling(void) { int x; return &x; }   error: function returns address of local variable
// static int lucky(int n) { if (n == 7) return 1; }  error: control reaches end of non-void function 'lucky'

static float total(const float v[:])                 // a slice: .ptr and .len
{
    float sum;                                       // locals start out zeroed
    for (float s : v)                                // for-each over arrays and slices
        sum += s;
    return sum;
}

static int first_line(cstr path, char out[:])        // cstr is const char *
{
    FILE *f = fopen(path, "r") or return -1;         // or: bail out on NULL or 0
    defer fclose(f);                                 // runs on every way out
    fgets(out.ptr, (int)out.len, f) or return 0;
    return 1;
}

int main(void)
{
    float speeds[5] = {1, 2, 3, 4, 5};
    char line[64] __attribute__((uninitialized));    // opt out of zeroing

    Vec2 *player = calloc(1, sizeof *player) or {
        println("out of memory");
        return EXIT_FAILURE;                         // an or block may not fall through
    };
    defer free(player);
    defer println("bye");                           // defers run in reverse order

    for (float *s : speeds)                          // a pointer to the element edits in place
        *s *= SCALE;
    int lives = atoi(getenv("LIVES") or "3");        // or with a fallback value
    if (lives > MAX_LIVES)
        lives = MAX_LIVES;
    Vec2 *trail = malloc(lives * sizeof *trail) or   // overflow checked: LIVES=-1 panics
        return EXIT_FAILURE;
    defer free(trail);
    println("lives: {{lives}} of {{speeds.len}}",    // print and println format by type
            ", speed: {{total(speeds)}}",            // arrays have .len and become slices
            ", middle: {{total(speeds[1:4])}}");

    if (first_line("/etc/hostname", line) > 0)
        print("host: ", line);

    // speeds[5] = 0;     error: array index 5 is past the end of an array of 5 elements
    // speeds[lives] = 0; with LIVES=5: panic: index 5 out of bounds for length 5
    // speeds[2:9];       error: slice end 9 is past the length 5
    // undeclared();      error: implicit declaration of function 'undeclared'
    // printf("%s", lives); error: format '%s' expects 'char *', but argument 2 has type 'int'
    // defer { return; }  error: 'return' inside 'defer'
    return EXIT_SUCCESS;                             // build with -fno-safe to drop run-time checks
}
```

### Changes from C

Safety:

* Array indexes known at compile time are checked against the array length.
* Array, VLA and slice indexes are checked at run time, with a panic that names the file and line.
* `+` and `*` on `size_t` values that involve `sizeof` are checked for overflow, at compile time when constant and with a panic at run time.
* A run-time panic flushes standard output before it aborts.
* Local variables without an initializer start out zeroed, unless marked `__attribute__((uninitialized))`.
* Returning the address of a local variable, or a slice of a local array, is an error.
* Storing the address of a local variable in a global or `static` is an error, except in `main`.
* Calling an undeclared function is an error.
* Pointer/integer conversions without a cast, incompatible pointer types, mismatched `return`, falling off the end of a non-`void` function and implicit `int` are errors. `-Wno-error=<name>` makes one a warning.
* printf/scanf format strings are checked against their arguments, also for functions with `__attribute__((format))`. `%n` in printf, unbounded `%s` in scanf and non-literal formats without arguments are errors.
* `-fno-safe` turns off run-time checks and zeroing.

Language:

* `T name[:]` declares a slice: a pointer and a length, with `.ptr` and `.len` members. Arrays convert to slices implicitly.
* `x[lo:hi]`, `x[lo:]`, `x[:hi]` and `x[:]` slice arrays, slices and pointers, with checked bounds.
* Arrays and VLAs have a `.len` member with their element count, just like slices.
* `for (T x : xs)` loops over an array, VLA or slice. With `T *x`, `x` points at each element.
* `defer stmt;` and `defer { ... }` run at scope exit, in reverse order, on every path out. A `defer` cannot `return` or `goto`, and nothing may jump past a `defer` into its scope.
* `a or b` gives `a` unless it is zero, null or an empty slice, else `b`. `b` may also be `return`, `break`, `continue`, `goto` or a block that does not fall through.
* `const NAME = value;` declares a named integer or floating constant, typed by its value and usable wherever a constant is.
* `cstr` is a built-in type for `const char *`.
* `struct Name { ... }`, `union Name { ... }` and `enum Name { ... }` without a trailing `;` also declare `Name` as a type, as with `typedef`. The C syntax, with `;`, is unchanged.
* A `case` in a `switch` ends with an implicit `break`. `fallthrough;` as the last statement of a case continues into the next case. Case labels with nothing between them share the code that follows them. `-ffallthrough` gives the C behaviour.
* `break NAME;` and `continue NAME;` leave or continue the enclosing loop or `switch` labeled `NAME:`.
* `print(...)` and `println(...)` print strings and values to standard output. `{{expr}}` in a string prints `expr`, formatted by its type, and `{{expr:spec}}` takes printf flags, width, precision and conversion.
* Source files may use the `.b` extension.

### Keywords that may collide with C code

Brim adds five keywords that existing C code may already use. Each one is only special where it could not have meant anything else in C:

* `const`: `const NAME = value;`, without a type, declares a named constant. In C this would be an implicit `int`, which is an error in Brim. `const int n = 1;` is an ordinary variable, as in C.
* `or`: only an operator directly after an expression, so variables and functions named `or` still work. This might collide with `<iso646.h>`, which defines `or` as `||`, but `brim` (and `tcc`) does not come with `iso646.h` in the first place. It's a design decision to reserve `or` for Brim.
* `cstr`: a built-in `typedef const char *cstr;` at file scope. A local variable named `cstr` shadows it, and a global variable named `cstr` is a redefinition of it.
* `defer`: only starts a statement when followed by `{` or a name, so `defer = 1;` and `defer(x);` are still an assignment and a call. A deferred statement that starts with something else needs braces, as in `defer { *p = 0; }`.
* `fallthrough`: only a statement when followed by `;`. Elsewhere it is an ordinary identifier.

### General info

* Version: 1.1.1
* License: LGPL-2.1-or-later
