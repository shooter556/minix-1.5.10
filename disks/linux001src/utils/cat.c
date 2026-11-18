/* cat.c - minimal 'cat' for Linux 0.01
 *
 * Concatenates one or more files to stdout, or copies stdin to stdout
 * if no filename is given. Talks directly to the four syscalls we just
 * confirmed exist in lib.a: open(), read(), write(), close() - no stdio
 * buffering layer, since we don't have one yet.
 */
#define __LIBRARY__
#include <unistd.h>
#include <fcntl.h>

#define BUFSIZE 1024

/* Minimal strlen - avoids pulling in more of <string.h> than needed here */
static int my_strlen(const char *s)
{
    int n = 0;
    while (*s++)
        n++;
    return n;
}

/* Write a NUL-terminated string to a given fd (for error messages) */
static void put_str(int fd, const char *s)
{
    write(fd, s, my_strlen(s));
}

/* Copy one already-open file descriptor to stdout */
static int copy_fd(int fd)
{
    char buf[BUFSIZE];
    int n;

    while ((n = read(fd, buf, BUFSIZE)) > 0) {
        if (write(STDOUT_FILENO, buf, n) != n) {
            put_str(STDERR_FILENO, "cat: write error\n");
            return -1;
        }
    }
    if (n < 0) {
        put_str(STDERR_FILENO, "cat: read error\n");
        return -1;
    }
    return 0;
}

int main(int argc, char **argv)
{
    int i, fd, status = 0;

    if (argc < 2) {
        /* No filename given: just copy stdin to stdout */
        return copy_fd(STDIN_FILENO) ? 1 : 0;
    }

    for (i = 1; i < argc; i++) {
        fd = open(argv[i], O_RDONLY);
        if (fd < 0) {
            put_str(STDERR_FILENO, "cat: cannot open ");
            put_str(STDERR_FILENO, argv[i]);
            put_str(STDERR_FILENO, "\n");
            status = 1;
            continue;
        }
        if (copy_fd(fd) < 0)
            status = 1;
        close(fd);
    }
    return status;
}
