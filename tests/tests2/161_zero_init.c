#include <stdio.h>
#include <string.h>
struct P {
  char c;
  short s;
  int i;
  double d;
  void *p;
  char tail[3];
};
static void dirty(void) {
  volatile char junk[4096];
  memset((char *)junk, 0x5a, sizeof junk);
}
static int probe(int n) {
  int i;
  double d;
  long double ld;
  char *p;
  const int k;
  _Bool b;
  struct P st;
  char s3[3];
  int big[100];
  char odd[13];
  int v[n];
  __attribute__((uninitialized)) int raw;
  int sum = i + (int)d + (int)ld + (p != 0) + k + b + st.c + st.s + st.i +
            (int)st.d + (st.p != 0) + st.tail[0] + st.tail[1] + st.tail[2] +
            s3[0] + s3[2];
  for (i = 0; i < 100; i++)
    sum += big[i];
  for (i = 0; i < 13; i++)
    sum += odd[i];
  for (i = 0; i < n; i++)
    sum += v[i];
  (void)raw;
  return sum;
}
int main(void) {
  int r = 0, k;
  for (k = 0; k < 3; k++) {
    dirty();
    r += probe(7);
  }
  for (k = 0; k < 3; k++) {
    int x;
    r += x;
    x = 5;
  }
  printf("%d\n", r);
  return 0;
}
