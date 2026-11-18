/* argctest.c - print argc as a decimal number and nothing else,
 * to isolate whether the value itself is wrong before touching
 * argv[] at all. */
#define __LIBRARY__
#include <unistd.h>

static void put_str(int fd, const char *s)
{
    int n = 0;
    while (s[n]) n++;
    write(fd, s, n);
}

static void put_int(int fd, int v)
{
    char buf[12];
    int i = 0;

    if (v == 0) {
        put_str(fd, "0");
        return;
    }
    while (v > 0) {
        buf[i++] = '0' + (v % 10);
        v /= 10;
    }
    while (i > 0)
        write(fd, &buf[--i], 1);
}

int main(int argc, char **argv)
{
    put_str(STDOUT_FILENO, "argc=");
    put_int(STDOUT_FILENO, argc);
    put_str(STDOUT_FILENO, "\n");
    return 0;
}
