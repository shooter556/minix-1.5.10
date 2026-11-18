/* keyprobe.c - dumps the raw byte value of each key you type
 *
 * Bypasses everything - no echo, no line buffering assumptions.
 * Just reads one byte at a time from stdin and prints its decimal
 * and hex value. Press Ctrl-D (or whatever generates EOF) to stop,
 * or just kill the VM once you've seen what you need.
 */
#define __LIBRARY__
#include <unistd.h>

static void put_str(int fd, const char *s)
{
    int n = 0;
    while (s[n]) n++;
    write(fd, s, n);
}

static void put_hexbyte(int fd, unsigned char v)
{
    char buf[2];
    int hi = (v >> 4) & 0xf;
    int lo = v & 0xf;
    buf[0] = (hi < 10) ? ('0' + hi) : ('a' + hi - 10);
    buf[1] = (lo < 10) ? ('0' + lo) : ('a' + lo - 10);
    write(fd, buf, 2);
}

static void put_uint(int fd, unsigned long v)
{
    char buf[4];
    int i = 0;

    if (v == 0) {
        write(fd, "0", 1);
        return;
    }
    while (v > 0) {
        buf[i++] = '0' + (v % 10);
        v /= 10;
    }
    while (i > 0)
        write(fd, &buf[--i], 1);
}

int main(void)
{
    unsigned char c;
    int n;

    put_str(STDOUT_FILENO, "keyprobe: press keys, each byte shown as dec/hex\n");

    for (;;) {
        n = read(STDIN_FILENO, &c, 1);
        if (n <= 0)
            break;

        put_str(STDOUT_FILENO, "byte: dec=");
        put_uint(STDOUT_FILENO, (unsigned long)c);
        put_str(STDOUT_FILENO, " hex=0x");
        put_hexbyte(STDOUT_FILENO, c);
        put_str(STDOUT_FILENO, "\n");
    }

    return 0;
}
