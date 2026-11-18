/* chmod.c - minimal 'chmod' for Linux 0.01
 *
 * chmod mode file [file...]
 *
 * Changes the permission bits of one or more files. The mode argument
 * is interpreted as an octal number (classic Unix convention):
 *   owner:  400(r) 200(w) 100(x)
 *   group:  040(r) 020(w) 010(x)
 *   other:  004(r) 002(w) 001(x)
 *
 * Examples: chmod 644 file (rw-r--r--), chmod 755 file (rwxr-xr-x)
 *
 * No symbolic mode support (u+x, g-w, etc.) yet - octal only.
 * No -R (recursive) yet.
 */
#define __LIBRARY__
#include <unistd.h>

static int my_strlen(const char *s)
{
    int n = 0;
    while (*s++) n++;
    return n;
}

static void put_str(int fd, const char *s)
{
    write(fd, s, my_strlen(s));
}

/* Parse a 3 or 4 digit octal string into a mode_t value.
   Returns -1 on error. */
static int octal_to_mode(const char *str)
{
    int mode = 0;
    int i = 0;

    while (str[i]) {
        char c = str[i];
        if (c < '0' || c > '7')
            return -1;
        mode = (mode << 3) | (c - '0');
        i++;
    }
    return mode;
}

int main(int argc, char **argv)
{
    int i, status = 0;
    int mode;

    if (argc < 3) {
        put_str(STDERR_FILENO, "usage: chmod mode file [file...]\n");
        return 1;
    }

    mode = octal_to_mode(argv[1]);
    if (mode < 0) {
        put_str(STDERR_FILENO, "chmod: invalid mode\n");
        return 1;
    }

    for (i = 2; i < argc; i++) {
        if (chmod(argv[i], mode) < 0) {
            put_str(STDERR_FILENO, "chmod: cannot change ");
            put_str(STDERR_FILENO, argv[i]);
            put_str(STDERR_FILENO, "\n");
            status = 1;
        }
    }

    return status;
}
