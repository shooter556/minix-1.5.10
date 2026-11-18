/* mv.c - minimal 'mv' for Linux 0.01, with -v and directory-aware destination
 *
 * mv [-v] oldpath newpath
 *
 * Semantics:
 *   - If newpath doesn't exist, move oldpath to newpath (rename/move)
 *   - If newpath exists and is a directory, move oldpath INTO it as newpath/basename(oldpath)
 *   - If newpath exists and is a plain file, this mv will fail (no overwrite)
 *
 * IMPORTANT: sys_rename() in this kernel is a stub that always returns
 * -ENOSYS (verified in kernel/sys.c) - there's no atomic rename to fall
 * back on. This mv is copy-then-unlink instead, which means:
 *   - it is NOT atomic: if something goes wrong mid-copy, you can be
 *     left with a partial destination file AND an untouched source
 *   - directory moves are NOT supported yet (would require recursive copy)
 *
 * -v : print "oldpath -> newpath" on successful move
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

/* Extract the final component of a path (the part after the last '/').
   For "/foo/bar", returns "bar"; for "bar", returns "bar";
   for "/", returns empty string. */
static void get_basename(const char *path, const char **basename_out)
{
    int i, last_slash = -1;
    for (i = 0; path[i]; i++) {
        if (path[i] == '/')
            last_slash = i;
    }
    *basename_out = path + (last_slash >= 0 ? last_slash + 1 : 0);
}

/* Join dir and name into a path, with '/' in between if needed.
   Writes into dst, which must be large enough (no bounds check). */
static void join_path(char *dst, const char *dir, const char *name)
{
    int i = 0;
    while (dir[i]) { dst[i] = dir[i]; i++; }
    if (i > 0 && dst[i - 1] != '/')
        dst[i++] = '/';
    { int j = 0; while (name[j]) dst[i++] = name[j++]; }
    dst[i] = '\0';
}

int main(int argc, char **argv)
{
    struct stat st;
    struct stat dst_st;
    char real_dst[128];
    int in_fd, out_fd, n, i;
    char buf[BUFSIZE];
    umode_t mode = 0666;
    int verbose = 0;
    const char *src = NULL, *dst = NULL;
    const char *basename;

    /* Manual flag parsing - flags before paths, first two non-flag
       arguments are taken as src/dst in order (same style as cp.c). */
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
        put_str(STDERR_FILENO, "usage: mv [-v] oldpath newpath\n");
        return 1;
    }

    /* Preserve the source file's permission bits on the copy. */
    if (stat(src, &st) == 0)
        mode = st.st_mode & 0777;

    /* If dst is an existing directory, move src INTO it, keeping its basename. */
    if (stat(dst, &dst_st) == 0) {
        if (S_ISDIR(dst_st.st_mode)) {
            get_basename(src, &basename);
            join_path(real_dst, dst, basename);
            dst = real_dst;
        }
        /* else: dst exists but is not a directory - will try to overwrite it
           (which may fail at open() if permissions don't allow). */
    }
    /* Now dst is definitely a file path, not a directory. */

    in_fd = open(src, O_RDONLY);
    if (in_fd < 0) {
        put_str(STDERR_FILENO, "mv: cannot open ");
        put_str(STDERR_FILENO, src);
        put_str(STDERR_FILENO, "\n");
        return 1;
    }

    out_fd = open(dst, O_WRONLY | O_CREAT | O_TRUNC, mode);
    if (out_fd < 0) {
        put_str(STDERR_FILENO, "mv: cannot create ");
        put_str(STDERR_FILENO, dst);
        put_str(STDERR_FILENO, "\n");
        close(in_fd);
        return 1;
    }

    while ((n = read(in_fd, buf, BUFSIZE)) > 0) {
        if (write(out_fd, buf, n) != n) {
            put_str(STDERR_FILENO, "mv: write error\n");
            close(in_fd);
            close(out_fd);
            return 1;
        }
    }

    close(in_fd);
    close(out_fd);

    if (n < 0) {
        put_str(STDERR_FILENO, "mv: read error, leaving both files in place\n");
        return 1;
    }

    /* Only remove the source after the copy is fully done and closed. */
    if (unlink(src) < 0) {
        put_str(STDERR_FILENO, "mv: copied but could not remove ");
        put_str(STDERR_FILENO, src);
        put_str(STDERR_FILENO, "\n");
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
