#include <stdio.h>

const WIDTH = 620, HEIGHT = 388, FRAMES = 300;
const PI = 3.14159, HALF = 0.5f, BIG = 5000000000LL, MASK = 0xffu;
const AREA = WIDTH * HEIGHT, TAU = 2 * PI;

static int rows[HEIGHT / 97];
static int area = AREA;
static double tau = TAU;
static cstr names[] = {"red", "green"};

static cstr pick(cstr *list, int i) { return list[i]; }

int main(void) {
  const HALF_W = WIDTH / 2;
  switch (HALF_W) {
  case WIDTH / 2:
    puts("case label");
  }
  {
    const WIDTH = 1;
    printf("inner %d\n", WIDTH);
  }
  printf("%d %d %d %d %d\n", WIDTH, HEIGHT, FRAMES, HALF_W, area);
  printf("%zu %zu %zu\n", sizeof rows / sizeof *rows, sizeof HALF, sizeof PI);
  printf("%.5f %.5f %g %lld %u\n", PI, tau, HALF, BIG, MASK);
  printf("%d\n", _Generic(MASK, unsigned: 1, default: 0));

  cstr s = "text";
  cstr *p = &s;
  cstr const k = names[1];
  printf("%s %s %s %s\n", *p, k, pick(names, 0), pick((cstr[]){"x", "y"}, 1));
  return 0;
}
