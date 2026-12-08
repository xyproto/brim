#include <stdbool.h>
#include <stddef.h>

#define TWICE(x) ((x) * 2)
const PI = 3.14159;

static int calls;
static int next_id(void) { return ++calls; }

int main(void) {
  cstr name = "Ada";
  int age = 36;
  unsigned u = 7;
  long long big = 1LL << 40;
  char c = 'x';
  signed char sc = -3;
  unsigned char uc = 200;
  short sh = -5;
  bool ok = true;
  float f = 1.5f;
  double d = 2.25;
  long double ld = 3.5L;
  char buf[16] = "buffer";
  char text[] = "hello world";
  char word[:] = text[6:];
  int arr[3] = {1, 2, 3};
  size_t z = sizeof arr;

  println("hi {{name}}, you are {{age}}");
  println("{{u}} {{big}} {{c}} {{sc}} {{uc}} {{sh}} {{ok}}");
  println("{{f}} {{d}} {{ld}} {{PI:.2}} [{{PI:8.3f}}] {{PI:e}}");
  println("{{age:x}} {{big:#X}} {{age:05}} [{{name:-6}}] [{{name:6}}]");
  println("{{buf}} {{word}} [{{word:-8}}] {{z}} {{TWICE(age)}}");
  println("{{(age > 30 ? \"old\" : \"young\")}} {{age > 30 ? 1 : 2:3}}");
  println("100% {{age}}%");
  println("{ single braces } {{arr[1] + arr[2]}}");
  println("x = ", age, ", y = ", d, ", ", name);
  println(name);
  println();
  print("no newline ");
  print("{{next_id()}} {{next_id()}} {{next_id()}}\n");
  int n = println("calls={{calls}}");
  println("printed {{n}}, nested {{println(\"inner\")}}");
  print("con" "cat {{age}}\n");
  return 0;
}
