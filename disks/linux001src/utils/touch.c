/* touch.c - minimal 'touch' for Linux 0.01
 *
 * touch file - if file exists, update its atime/mtime to now via
 * utime(path, NULL) (sys_utime falls back to CURRENT_TIME when the
 * times pointer is NULL - verified in fs/open.c). If it doesn't exist,
 * create it empty via open(O_CREAT), which also sets a fresh mtime as
 * a side effect of inode creation - no separate utime() call needed
 * in that case.
 *
 * No -t/-d (explicit timestamp) support yet - always "now".
 */
#define __LIBRARY__
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>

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
    int i, fd, status = 0;

    if (argc < 2) {
        put_str(STDERR_FILENO, "usage: touch file [file...]\n");
        return 1;
    }

    for (i = 1; i < argc; i++) {
        struct stat st;

        if (stat(argv[i], &st) == 0) {
            /* Already exists - just bump its timestamps to now. */
            if (utime(argv[i], (struct utimbuf *)0) < 0) {
                put_str(STDERR_FILENO, "touch: cannot update ");
                put_str(STDERR_FILENO, argv[i]);
                put_str(STDERR_FILENO, "\n");
                status = 1;
            }
        } else {
            /* Doesn't exist - create it empty, 0666 & umask handled
               by the kernel the same way open() always does. */
            fd = open(argv[i], O_WRONLY | O_CREAT, 0666);
            if (fd < 0) {
                put_str(STDERR_FILENO, "touch: cannot create ");
                put_str(STDERR_FILENO, argv[i]);
                put_str(STDERR_FILENO, "\n");
                status = 1;
                continue;
            }
            close(fd);
        }
    }

    return status;
}
