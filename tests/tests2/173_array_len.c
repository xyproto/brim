#include <stdio.h>

int g[7];
static int doubled[g.len * 2];
_Static_assert(sizeof doubled / sizeof doubled[0] == 14, "len");

struct S {
    char name[16];
    int v[3];
} s, *ps = &s;

static int calls;

static struct S *get(void) {
    calls++;
    return ps;
}

int total(int xs[:]) {
    int t = 0;
    for (size_t i = 0; i < xs.len; i++)
        t += xs[i];
    return t;
}

int main(int argc, char **argv) {
    int n = argc + 2, vla[n], m[2][n];
    double d[4][3];
    int (*pa)[5] = 0;

    printf("%zu %zu %zu %d\n", g.len, s.name.len, ps->v.len, sizeof g.len == sizeof(size_t));
    printf("%zu %zu %zu\n", vla.len, m.len, m[0].len);
    printf("%zu %zu %zu\n", d.len, d[1].len, pa->len);
    for (size_t i = 0; i < s.v.len; i++)
        s.v[i] = (int)i + 1;
    printf("%d %zu %d\n", total(s.v), get()->name.len, calls);
    switch (argc + 6) {
    case g.len:
        puts("seven");
        break;
    default:
        puts("other");
    }
    return 0;
}
