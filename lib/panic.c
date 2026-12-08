#ifdef _WIN32
#define write _write
#endif

extern int write(int, const void *, unsigned);
extern void abort(void);

static char *put(char *p, const char *s)
{
    while (*s)
        *p++ = *s++;
    return p;
}

static char *putu(char *p, __SIZE_TYPE__ v)
{
    char buf[24], *q = buf + sizeof buf;
    do
        *--q = '0' + v % 10;
    while (v /= 10);
    while (q < buf + sizeof buf)
        *p++ = *q++;
    return p;
}

static void panic(const char *file, int line, const char *msg,
                  __SIZE_TYPE__ a, const char *mid, __SIZE_TYPE__ b)
{
    char buf[1400], *p = buf;
    int n = 0;
    while (file[n] && n < 1024)
        n++;
    while (n--)
        *p++ = *file++;
    *p++ = ':';
    p = putu(p, line);
    p = put(p, ": panic: ");
    p = put(p, msg);
    if (a > (__SIZE_TYPE__)-1 / 2) {
        *p++ = '-';
        a = (__SIZE_TYPE__)-a;
    }
    p = putu(p, a);
    p = put(p, mid);
    p = putu(p, b);
    *p++ = '\n';
    write(2, buf, p - buf);
    abort();
}

void __brim_panic_bounds(const char *file, int line, __SIZE_TYPE__ idx, __SIZE_TYPE__ len)
{
    panic(file, line, "index ", idx, " out of bounds for length ", len);
}
