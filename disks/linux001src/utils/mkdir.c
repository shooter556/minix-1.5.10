/* mkdir.c - minimal 'mkdir' for Linux 0.01, with -p and -v
 *
 * mkdir [-p] [-v] dir...
 *
 * -p : create intermediate parent directories as needed, and treat
 *      "already exists" as success (same semantics as GNU mkdir -p).
 * -v : print a message for each directory actually created.
 *
 * NOTE: sys_mkdir() in this kernel requires the caller to be root
 * (verified in fs/namei.c - same restriction as sys_rmdir). It also
 * hard-codes the new directory's initial size to 32 bytes (just "."
 * and ".." entries). The mode argument is still honoured for the
 * permission bits, subject to the process umask.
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

/* Make exactly one directory - no parent creation, no -p logic. */
static int make_one(const char *path, int verbose)
{
    if (mkdir(path, 0777) < 0)
        return -1;
    if (verbose) {
        put_str(STDOUT_FILENO, "mkdir: created directory ");
        put_str(STDOUT_FILENO, path);
        put_str(STDOUT_FILENO, "\n");
    }
    return 0;
}

/* Walk path left-to-right, creating each component that is missing.
   Works on a private copy of the path so we can temporarily NUL-
   terminate at each '/' boundary without touching the caller's string. */
static int make_parents(const char *path, int verbose)
{
    char buf[128];
    int i, len;
    struct stat st;

    len = my_strlen(path);
    if (len >= 128) {
        put_str(STDERR_FILENO, "mkdir: path too long\n");
        return 1;
    }

    /* Copy path into writable buffer. */
    for (i = 0; i <= len; i++)
        buf[i] = path[i];

    /* Walk forward, temporarily terminating at each '/' to try
       creating the prefix up to that component. Skip the very first
       character so a leading '/' in absolute paths isn't treated as a
       component to create. */
    for (i = 1; i <= len; i++) {
        if (buf[i] == '/' || buf[i] == '\0') {
            char saved = buf[i];
            buf[i] = '\0';

            if (stat(buf, &st) < 0) {
                /* Component doesn't exist yet - create it. */
                if (make_one(buf, verbose) < 0) {
                    put_str(STDERR_FILENO, "mkdir: cannot create ");
                    put_str(STDERR_FILENO, buf);
                    put_str(STDERR_FILENO, "\n");
                    return 1;
                }
            } else if (!S_ISDIR(st.st_mode)) {
                /* Something exists but it's not a directory. */
                put_str(STDERR_FILENO, "mkdir: ");
                put_str(STDERR_FILENO, buf);
                put_str(STDERR_FILENO, " exists but is not a directory\n");
                return 1;
            }
            /* else: already a directory, silently skip (-p semantics) */

            buf[i] = saved;
        }
    }
    return 0;
}

int main(int argc, char **argv)
{
    int i, status = 0;
    int parents = 0, verbose = 0, any_path = 0;

    for (i = 1; i < argc; i++) {
        if (argv[i][0] == '-') {
            int j;
            for (j = 1; argv[i][j]; j++) {
                if (argv[i][j] == 'p') parents = 1;
                else if (argv[i][j] == 'v') verbose = 1;
            }
        }
    }

    for (i = 1; i < argc; i++) {
        if (argv[i][0] == '-')
            continue;
        any_path = 1;

        if (parents) {
            if (make_parents(argv[i], verbose) != 0)
                status = 1;
        } else {
            if (make_one(argv[i], verbose) < 0) {
                put_str(STDERR_FILENO, "mkdir: cannot create ");
                put_str(STDERR_FILENO, argv[i]);
                put_str(STDERR_FILENO, "\n");
                status = 1;
            }
        }
    }

    if (!any_path) {
        put_str(STDERR_FILENO, "usage: mkdir [-p] [-v] dir...\n");
        return 1;
    }

    return status;
}
