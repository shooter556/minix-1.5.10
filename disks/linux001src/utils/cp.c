/* cp.c - minimal 'cp' for Linux 0.01, now with -v
 *
 * cp [-v] oldpath newpath - single file to single destination path only.
 * No "cp file.txt somedir/" directory-target handling yet, no -r for
 * directories, no confirmation before overwriting an existing newpath.
 */
#define __LIBRARY__
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>

#define BUFSIZE 1024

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

int main(int argc, char **argv)
{
    struct stat st;
    int in_fd, out_fd, n, i;
    char buf[BUFSIZE];
    umode_t mode = 0666;
    int verbose = 0;
    const char *src = NULL, *dst = NULL;

    /* Same style of manual flag parsing as ls.c - flags before paths,
       first two non-flag arguments are taken as src/dst in order. */
    for (i = 1; i < argc; i++) {
        if (argv[i][0] == '-') {
            int j;
            for (j = 1; argv[i][j]; j++) {
                if (argv[i][j] == 'v')
                    verbose = 1;
            }
        } else if (!src) {
            src = argv[i];
        } else if (!dst) {
            dst = argv[i];
        }
    }

    if (!src || !dst) {
        put_str(STDERR_FILENO, "usage: cp [-v] oldpath newpath\n");
        return 1;
    }

    if (stat(src, &st) == 0)
        mode = st.st_mode & 0777;

    in_fd = open(src, O_RDONLY);
    if (in_fd < 0) {
        put_str(STDERR_FILENO, "cp: cannot open ");
        put_str(STDERR_FILENO, src);
        put_str(STDERR_FILENO, "\n");
        return 1;
    }

    out_fd = open(dst, O_WRONLY | O_CREAT | O_TRUNC, mode);
    if (out_fd < 0) {
        put_str(STDERR_FILENO, "cp: cannot create ");
        put_str(STDERR_FILENO, dst);
        put_str(STDERR_FILENO, "\n");
        close(in_fd);
        return 1;
    }

    while ((n = read(in_fd, buf, BUFSIZE)) > 0) {
        if (write(out_fd, buf, n) != n) {
            put_str(STDERR_FILENO, "cp: write error\n");
            close(in_fd);
            close(out_fd);
            return 1;
        }
    }

    close(in_fd);
    close(out_fd);

    if (n < 0) {
        put_str(STDERR_FILENO, "cp: read error\n");
        return 1;
    }

    if (verbose) {
        put_str(STDOUT_FILENO, src);
        put_str(STDOUT_FILENO, " -> ");
        put_str(STDOUT_FILENO, dst);
        put_str(STDOUT_FILENO, "\n");
    }

    return 0;
}
