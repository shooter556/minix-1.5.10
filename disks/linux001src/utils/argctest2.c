/* argctest2.c - print both the raw ESP register and argc,
 * to tell apart "ESP itself is wrong" from "the value at ESP is wrong" */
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

int main(int argc, char **argv)
{
    unsigned long esp_val;

    /* Read the current ESP directly - this is captured AFTER main's own
       prologue runs (which may push a few bytes for locals), so it won't
       be byte-identical to the ESP crt0 saw at process entry, but it
       will still be in the same ballpark - close to the top of the
       stack area if something's wrong, or a low/reasonable value if not. */
    __asm__ __volatile__ ("movl %%esp, %0" : "=r" (esp_val));

    put_str(STDOUT_FILENO, "esp =0x");
    put_hex(STDOUT_FILENO, esp_val);
    put_str(STDOUT_FILENO, "\nargc=0x");
    put_hex(STDOUT_FILENO, (unsigned long)argc);
    put_str(STDOUT_FILENO, "\n");
    return 0;
}
