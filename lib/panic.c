#ifdef _WIN32
#define write _write
#endif

extern int write(int, const void *, unsigned);
extern void abort(void);
extern int fflush(void *);

static char *put(char *p, const char *s) {
  while (*s)
    *p++ = *s++;
  return p;
}

static char *putu(char *p, __SIZE_TYPE__ v) {
  char buf[24], *q = buf + sizeof buf;
  do
    *--q = '0' + v % 10;
  while (v /= 10);
  while (q < buf + sizeof buf)
    *p++ = *q++;
  return p;
}

static char *putn(char *p, __SIZE_TYPE__ v) {
  if (v > (__SIZE_TYPE__)-1 / 2) {
    *p++ = '-';
    v = -v;
  }
  return putu(p, v);
}

static char *start(char *p, const char *file, int line) {
  int n = 0;
  while (file[n] && n < 1024)
    *p++ = file[n++];
  *p++ = ':';
  p = putn(p, line);
  return put(p, ": panic: ");
}

static void finish(char *buf, char *p) {
  *p++ = '\n';
  fflush(0);
  write(2, buf, p - buf);
  abort();
}

void __brim_panic_bounds(const char *file, int line, __SIZE_TYPE__ idx,
                         __SIZE_TYPE__ len) {
  char buf[1200], *p = start(buf, file, line);
  p = put(p, "index ");
  p = putn(p, idx);
  p = put(p, " out of bounds for length ");
  finish(buf, putn(p, len));
}

void __brim_panic_slice(const char *file, int line, __SIZE_TYPE__ lo,
                        __SIZE_TYPE__ hi, __SIZE_TYPE__ len) {
  char buf[1200], *p = start(buf, file, line);
  p = put(p, "slice [");
  p = putn(p, lo);
  p = put(p, ":");
  p = putn(p, hi);
  if (lo > hi)
    finish(buf, put(p, "] has its start after its end"));
  p = put(p, "] out of bounds for length ");
  finish(buf, putn(p, len));
}

void __brim_panic_overflow(const char *file, int line, __SIZE_TYPE__ a,
                           __SIZE_TYPE__ b, int op) {
  char buf[1200], *p = start(buf, file, line);
  p = put(p, "size calculation ");
  p = putu(p, a);
  p = put(p, op == '*' ? " * " : " + ");
  p = putu(p, b);
  finish(buf, put(p, " overflows"));
}
