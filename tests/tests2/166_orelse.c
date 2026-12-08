#include <stdio.h>
#include <stdlib.h>

static void *maybe(int ok) { return ok ? "value" : NULL; }
static int count(int n) { return n; }

static int load(int ok)
{
    char *s = maybe(ok) orelse return -1;
    printf("loaded %s\n", s);
    return 1;
}

static int load2(int ok)
{
    defer printf("cleanup %d\n", ok);
    char *s = maybe(ok) orelse {
        printf("failed\n");
        return -2;
    };
    printf("got %s\n", s);
    return 2;
}

static int first_zero(int *v, int n)
{
    int i, found = -1;
    for (i = 0; i < n; i++) {
        count(v[i]) orelse { found = i; break; };
    }
    return found;
}

int main(void)
{
    int v[] = {3, 1, 0, 7};
    int n = count(0) orelse 42;
    int m = count(5) orelse 42;
    const char *d = (char *)maybe(0) orelse "default";
    int chain = count(0) orelse count(0) orelse 9;
    printf("%d %d %s %d\n", n, m, d, chain);
    printf("%d %d\n", load(1), load(0));
    printf("%d %d\n", load2(1), load2(0));
    printf("%d\n", first_zero(v, 4));
    printf("%d\n", 0 orelse 0 orelse 0 orelse 5);
    printf("%g\n", 0.0 orelse 2.5);
    return 0;
}
