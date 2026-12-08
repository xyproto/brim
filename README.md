# Brim

This is a fork of the C compiler `tcc` + some syntax improvements + some memory safety.

TCC is written by Fabrice Bellard. He also have several other excellent projects.

This dialect of C is the Brim programming language.
Brim is ANSI C + most of C99 + some GNUC extensions including inline Assembly + Brim additions.

The intended use is to distribute it together with the Tiny Hat Linux distro to be used for game and graphics programming.

The safety and syntax might be useful for someone else too.

### Example program

This example program demonstrates the differences from regular C:

```c
#include <stdio.h>
#include <stdlib.h>

typedef struct { float x, y; } Vec2;

// static int *dangling(void) { int x; return &x; }   error: function returns address of local variable
// static int lucky(int n) { if (n == 7) return 1; }  error: control reaches end of non-void function 'lucky'

static float total(const float v[:])                 // a slice: .ptr and .len
{
    float sum;                                       // locals start out zeroed
    for (float s : v)                                // for-each over arrays and slices
        sum += s;
    return sum;
}

static int first_line(const char *path, char out[:])
{
    FILE *f = fopen(path, "r") orelse return -1;     // orelse: handle NULL or 0
    defer fclose(f);                                 // runs on every way out
    fgets(out.ptr, (int)out.len, f) orelse return 0;
    return 1;
}

int main(void)
{
    float speeds[5] = {1, 2, 3, 4, 5};
    char line[64] __attribute__((uninitialized));    // opt out of zeroing

    Vec2 *player = calloc(1, sizeof *player) orelse {
        puts("out of memory");
        return EXIT_FAILURE;                         // an orelse block may not fall through
    };
    defer free(player);
    defer puts("bye");                               // defers run in reverse order

    for (float *s : speeds)                          // a pointer to the element edits in place
        *s *= 2;
    int lives = atoi(getenv("LIVES") orelse "3");    // orelse with a fallback value
    Vec2 *trail = malloc(lives * sizeof *trail)      // overflow checked: LIVES=-1 panics
        orelse return EXIT_FAILURE;
    defer free(trail);
    printf("lives: %d of %zu, speed: %g, middle: %g\n", lives, speeds.len,
           total(speeds), total(speeds[1:4]));       // arrays have .len and become slices

    if (first_line("/etc/hostname", line) > 0)
        printf("host: %s", line);

    // speeds[5] = 0;     error: array index 5 is past the end of an array of 5 elements
    // speeds[lives] = 0; with LIVES=5: panic: index 5 out of bounds for length 5
    // speeds[2:9];       error: slice end 9 is past the length 5
    // undeclared();      error: implicit declaration of function 'undeclared'
    // printf("%s", lives); error: format '%s' expects 'char *', but argument 2 has type 'int'
    // defer { return; }  error: 'return' inside 'defer'
    return EXIT_SUCCESS;                             // build with -fno-safe to drop run-time checks
}
```

### General info

* Version: 1.0.0
* License: LGPL-2.0-or-later
