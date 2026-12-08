#include <stdio.h>

struct S { int n; int x[4]; };

int vla_sum(int n, int i)
{
    int v[n];
    int k;
    for (k = 0; k < n; k++)
        v[k] = k;
    return v[i];
}

int main(void)
{
    int a[5], m[3][4], k, *p;
    struct S s;
    volatile int i = 4, j = 3, neg = -1;

    for (k = 0; k < 5; k++)
        a[k] = k * k;
    for (p = a; p != &a[5]; p++)
        ;
    m[2][j] = 7;
    s.x[j] = 9;
    printf("%d %d %d %d %d\n", a[i], m[2][j], s.x[j], vla_sum(3, 2), (int)(p - a));
    printf("%d\n", j[a]);
    fflush(stdout);
    printf("%d\n", a[i + neg + 2]);
    return 0;
}
