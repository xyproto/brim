#include <stdio.h>
#include <stdlib.h>

static int depth;

static int f(int mode)
{
    char *p = malloc(8);
    defer { free(p); printf("free p (mode %d)\n", mode); }
    defer printf("second\n");
    if (mode == 1)
        return 10;
    {
        int p = 99;
        defer printf("inner sees p=%d\n", p);
        if (mode == 2)
            return p;
    }
    for (int i = 0; i < 3; i++) {
        defer printf("iter %d\n", i);
        if (i == 1 && mode == 3)
            break;
        if (i == 0)
            continue;
    }
    if (mode == 4)
        goto out;
    printf("body end\n");
out:
    return 0;
}

static int g(int x)
{
    defer x = 100;
    return x;
}

int main(void)
{
    int m;
    for (m = 1; m <= 4; m++)
        printf("-> %d\n", f(m));
    printf("g %d\n", g(5));
    printf("se %d\n", ({ int r = 1; { defer r = 2; } r; }));
    int defer = 3;
    defer += 1;
    printf("defer var %d\n", defer);
    return 0;
}
