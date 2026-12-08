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

typedef int ints[:];
int defaults[3] = {7, 8, 9};
static int calls;

ints get(ints s) { calls++; return s; }

int sum(ints s)
{
    int t = 0;
    for (int x : s)
        t += x;
    return t;
}

int first(ints s)
{
    ints t = s orelse return -1;
    return t[0];
}

int tails(ints s)
{
    int n = 0;
    for (int i = 0; i < 3; i++) {
        ints t = s[i:] orelse break;
        n += t.len;
    }
    return n;
}

void slices(void)
{
    int a[4] = {1, 2, 3, 4}, b[2] = {5, 6};
    ints e = a[0:0], s = a;
    printf("%d %d\n", sum(s orelse defaults), sum(e orelse defaults));
    printf("%d %d %d\n", sum(e orelse b), sum(e orelse e orelse b[1:]),
           sum(get(e) orelse get(s)));
    printf("%d %d %d\n", first(s), first(e), calls);
    printf("%d %d %zu\n", tails(s), tails(b), (e orelse a).len);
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
    slices();
    return 0;
}
