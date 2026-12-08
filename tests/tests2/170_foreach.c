#include <stdio.h>

typedef struct {
  float x, y;
} Vec2;

static int calls;

static int (*pick(int (*xs)[5]))[5] {
  calls++;
  return xs;
}

int sum(int xs[:]) {
  int t = 0;
  for (int x : xs)
    t += x;
  return t;
}

int first_even(int xs[:]) {
  for (int *p : xs) {
    int v = *p orelse continue;
    if (v % 2 == 0)
      return v;
  }
  return -1;
}

int main(void) {
  int a[5] = {1, 2, 3, 4, 5};
  for (int x : a)
    printf("%d ", x);
  printf("\n%d %d\n", sum(a), sum(a [1:3]));

  Vec2 ps[3] = {{1, 2}, {3, 4}, {5, 6}};
  for (Vec2 *p : ps)
    p->x += 10;
  for (Vec2 v : ps) {
    v.y = 0;
    printf("%g,%g ", v.x, v.y);
  }
  printf("%g\n", ps[0].y);

  char *names[] = {"ann", "bo", "cy", "di"};
  for (char *s : names) {
    if (s[0] == 'b')
      continue;
    if (s[0] == 'd')
      break;
    printf("%s ", s);
  }
  printf("\n");

  int n = 4, vla[n];
  for (int *q : vla)
    *q = n--;
  for (const int *q : vla)
    printf("%d", *q);
  printf(" %d\n", n);

  for (int x : a [3:]) {
    defer printf("d%d ", x);
    printf("x%d ", x);
  }
  printf("\n");

  int grid[2][3] = {{1, 2, 3}, {4, 5, 6}};
  for (int (*row)[3] : grid)
    for (int v : *row)
      printf("%d", v);
  for (double d : a)
    printf(" %.1f", d);
  printf("\n");

  int x[3] = {7, 8, 9}, m = 0;
  for (int x : x)
    m += x;
  printf("%d\n", m);

  int (*pa)[5] = &a, k = 0;
  for (int v : *pick(pa)) {
    a[4] = 100;
    k += v;
  }
  printf("%d %d\n", k, calls);

  int z[2] = {0, 0}, *nz[] = {z, 0, z + 1};
  printf("%d %d\n", first_even(a), first_even(z));
  for (int *q : nz)
    printf("%d", q != 0);
  printf("\n");

  if (0)
    for (int v : a)
      printf("%d", v);
  return 0;
}
