#include <stdint.h>
#include <stdio.h>

typedef struct {
    float x, y, z;
} V3;

size_t bytes(size_t n) { return n * sizeof(V3); }
size_t grid(size_t w, size_t h) { return sizeof(V3) * w * h; }
size_t with_header(size_t n) { return sizeof(size_t) + n * sizeof(V3); }

int main(void) {
    volatile size_t huge = SIZE_MAX / 8;
    size_t plain = huge * 16;
    printf("%zu %zu %zu\n", bytes(10), grid(3, 4), with_header(10));
    printf("%d\n", plain == (size_t)(huge * 16));
    printf("%d\n", bytes(SIZE_MAX / sizeof(V3)) / sizeof(V3) == SIZE_MAX / sizeof(V3));
    fflush(stdout);
    printf("%zu\n", grid(huge, 2));
    return 0;
}
