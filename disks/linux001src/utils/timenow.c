/* timenow.c - print the kernel's CURRENT_TIME as raw hex, no decoding.
 * Run this right before and right after a `cp` that reproduces the bug,
 * to see whether the kernel's live clock is already wrong at that moment,
 * or only goes wrong specifically during inode creation. */
#define __LIBRARY__
#include <unistd.h>

static void put_str(int fd, const char *s)
{
    int n = 0;
    while (s[n]) n++;
    write(fd, s, n);
}

static void put_hex(int fd, unsigned long v)
{
    char buf[8];
    int i;
    for (i = 7; i >= 0; i--) {
        int nib = (v >> (i * 4)) & 0xf;
        buf[7 - i] = (nib < 10) ? ('0' + nib) : ('a' + nib - 10);
    }
    write(fd, buf, 8);
}

int main(void)
{
    long t = time((long *)0);

    put_str(STDOUT_FILENO, "time()=0x");
    put_hex(STDOUT_FILENO, (unsigned long)t);
    put_str(STDOUT_FILENO, "\n");
    return 0;
}
