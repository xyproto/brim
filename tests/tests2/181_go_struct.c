#include <stdio.h>

struct Car {
  int doors;
  cstr name;
}

enum Color { RED, GREEN, BLUE }

union Value {
  int i;
  float f;
}

struct Packed {
  char c;
  int i;
} __attribute__((packed))

struct Garage {
  Car cars[2];
  Color color;
}

struct Old {
  int a;
};

typedef struct T T;
typedef struct T {
  int t;
}
T;

static int doors(Car c) { return c.doors; }

int main(void) {
  Garage g = {{{4, "Volvo"}, {2, "Mini"}}, BLUE};
  Value v = {.f = 1.5f};
  struct Old old = {1};
  T t = {2};
  struct Local {
    int n;
  }
  Local l = {7};
  struct Pair {
    int x, y;
  }
      a = {1, 2},
      b = {3, 4};
  printf("%d %s %d %d\n", doors(g.cars[0]), g.cars[1].name, g.color, (int)sizeof(Packed));
  printf("%g %d %d %d %d %d\n", v.f, old.a, t.t, l.n, a.x + b.y, (int)(sizeof(struct Car) == sizeof(Car)));
  return 0;
}
