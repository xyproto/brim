#include <stdio.h>
#include <stdlib.h>

typedef struct { float x, y; } Vec2;

static float sum(const float v[:])
{
    float t = 0;
    for (size_t i = 0; i < v.len; i++)
        t += v[i];
    return t;
}

static int ints(int s[:]) { return s.len ? s[s.len - 1] : -1; }

static Vec2 centroid(Vec2 pts[:])
{
    Vec2 c = {0, 0};
    for (size_t i = 0; i < pts.len; i++) {
        c.x += pts[i].x;
        c.y += pts[i].y;
    }
    c.x /= pts.len;
    c.y /= pts.len;
    return c;
}

static char word[:] = {0};
int table[4] = {7, 8, 9, 10};
int all[:] = table;
const int some[:] = {table + 1, 2};
typedef char str[:];
struct Mesh { const char *name; float verts[:]; };
int pick(int s[:][:], int i, int j) { return s[i][j]; }
str hello(void) { static char h[] = "hi!"; return h[:3]; }
int total(int s[:]);
int (*fp)(int s[:]) = total;
int total(int s[:]) { int t = 0; for (size_t i = 0; i < s.len; i++) t += s[i]; return t; }

static void more(void)
{
    float v[3] = {1, 2, 3};
    struct Mesh m = { "tri", v };
    int r0[2] = {1, 2}, r1[3] = {3, 4, 5};
    int rows[:][2];
    int grid[:] [:] = { 0 };
    int x[:] = table[1:];
    str h = hello();
    printf("%zu %d %zu %d\n", all.len, all[3], some.len, some[1]);
    printf("%s %zu %g\n", m.name, m.verts.len, m.verts[2]);
    printf("%zu %.*s\n", h.len, (int)h.len, h.ptr);
    printf("%d %zu %d\n", (int)(sizeof(int[:]) / sizeof(void *)), x.len, x[0]);
    (void)rows; (void)grid; (void)r0; (void)r1;
    int a_[4] = {1, 2, 3, 4};
    printf("%d %d\n", total(a_), fp(a_[2:]));
}


int main(int argc, char **argv)
{
    float f[5] = {1, 2, 3, 4, 5};
    int a[6] = {10, 20, 30, 40, 50, 60};
    Vec2 pts[3] = {{0, 0}, {3, 0}, {0, 3}};
    int n = argc + 3, vla[n];
    int *heap = malloc(4 * sizeof *heap);
    int s[:] = a, t[:], *p;
    const char msg[:] = "hello";

    for (int i = 0; i < n; i++) vla[i] = i * i;
    for (int i = 0; i < 4; i++) heap[i] = 100 + i;

    printf("%g %g %g\n", sum(f), sum(f[1:4]), sum(f[:2]));
    printf("%d %d %d\n", ints(a), ints(a[1:3]), ints(a[3:3]));
    t = s[2:];
    t[0] = 33;
    printf("%d %zu %d %zu\n", a[2], t.len, t[t.len - 1], s.len);
    printf("%d %d\n", ints(vla), ints(heap[1:3]));
    Vec2 c = centroid(pts);
    printf("%g %g\n", c.x, c.y);
    printf("%zu %s\n", msg.len, msg.ptr);
    p = &s[6];
    printf("%d %d %zu\n", (int)(p - a), (int)(sizeof s / sizeof(void *)), word.len);
    printf("%d\n", s[1:][1:][1:][0]);
    int lo = argc + 1, hi = argc;
    more();
    printf("%zu\n", s[lo:hi].len);
    return 0;
}
