#include <stdio.h>

static void show(int x) {
  switch (x) {
  case 1:
    printf("one ");
  case 2:
    printf("two ");
  case 3:
  case 4:
    printf("three-or-four ");
    fallthrough;
  case 5:
    printf("five ");
    break;
  default:
    printf("other ");
  }
  printf("|");
}

static int duff(int n) {
  int count = 0;
  switch (n % 3) {
  case 0:
    do {
      count++;
    case 2:
      count++;
    case 1:
      count++;
    } while (--n > 0);
  }
  return count;
}

int main(void) {
  for (int i = 0; i <= 6; i++)
    show(i);
  printf("\nduff %d %d\n", duff(5), duff(6));

  int grid[3][3] = {{1, 2, 3}, {4, -5, 6}, {7, 8, 9}};
OUT:
  for (int i = 0; i < 3; i++) {
    for (int j = 0; j < 3; j++) {
      if (grid[i][j] < 0) {
        printf("negative at %d,%d\n", i, j);
        break OUT;
      }
    }
  }

  int sum = 0;
rows:
  for (int i = 0; i < 3; i++) {
    for (int v : grid[i]) {
      if (v % 2 == 0)
        continue rows;
      sum += v;
    }
  }
  printf("odd prefixes %d\n", sum);

  int k = 0;
loop:
  while (1) {
    switch (k++) {
    case 3:
      break loop;
    default:
      printf("k=%d ", k);
    }
  }

sw:
  switch (k) {
  case 4:
    for (;;) {
      defer printf("deferred ");
      break sw;
    }
    printf("not reached ");
  }

  int m = 0;
outer:
  do {
    m++;
    for (;;) {
      if (m < 3)
        continue outer;
      break outer;
    }
  } while (1);
  printf("m=%d\n", m);

  int fallthrough = 1;
  return fallthrough - 1;
}
