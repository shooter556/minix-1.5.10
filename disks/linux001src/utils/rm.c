/* rm.c - minimal 'rm' for Linux 0.01, with -r
 *
 * rm [-r] path...
 *
 * Without -r: only removes plain files via unlink(). A directory
 * target without -r is reported as an error, same as classic rm.
 *
 * With -r: recursively empties and removes directories. The kernel's
 * own sys_rmdir() already refuses non-empty directories (-ENOTEMPTY)
 * and requires the caller to be root (verified in fs/namei.c) - this
 * program just walks the tree bottom-up so rmdir() is only ever called
 * once a directory is genuinely empty.
 *
 * No -f (ignore missing files silently) yet, no -i (confirm) prompt.
 */
#define __LIBRARY__
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>

#define NAME_LEN 14

struct dir_entry {
    unsigned short inode;
    char name[NAME_LEN];
};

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

static void join_path(char *dst, const char *dir, const char *name)
{
    int i = 0;
    while (dir[i]) { dst[i] = dir[i]; i++; }
    if (i > 0 && dst[i - 1] != '/')
        dst[i++] = '/';
    { int j = 0; while (name[j]) dst[i++] = name[j++]; }
    dst[i] = '\0';
}

static int rm_path(const char *path, int recursive);

/* Recursively empty a directory's contents, then rmdir() it. */
static int rm_dir_contents(const char *path)
{
    int fd;
    struct dir_entry de;
    char namebuf[NAME_LEN + 1];
    char child[128];
    int status = 0;

    fd = open(path, O_RDONLY);
    if (fd < 0) {
        put_str(STDERR_FILENO, "rm: cannot open ");
        put_str(STDERR_FILENO, path);
        put_str(STDERR_FILENO, "\n");
        return 1;
    }

    while (read(fd, (char *)&de, sizeof(de)) == sizeof(de)) {
        int k;

        if (de.inode == 0)
            continue;

        for (k = 0; k < NAME_LEN && de.name[k]; k++)
            namebuf[k] = de.name[k];
        namebuf[k] = '\0';

        if (namebuf[0] == '.' &&
            (namebuf[1] == '\0' ||
             (namebuf[1] == '.' && namebuf[2] == '\0')))
            continue;   /* skip "." and ".." */

        join_path(child, path, namebuf);
        if (rm_path(child, 1) != 0)
            status = 1;
    }

    close(fd);

    if (status)
        return status;   /* don't try rmdir() if a child failed */

    if (rmdir(path) < 0) {
        put_str(STDERR_FILENO, "rm: cannot remove directory ");
        put_str(STDERR_FILENO, path);
        put_str(STDERR_FILENO, "\n");
        return 1;
    }
    return 0;
}

/* Removes one path: a plain unlink() for files, or - if recursive is
   set and it's a directory - empties it first via rm_dir_contents(). */
static int rm_path(const char *path, int recursive)
{
    struct stat st;

    if (stat(path, &st) < 0) {
        put_str(STDERR_FILENO, "rm: cannot stat ");
        put_str(STDERR_FILENO, path);
        put_str(STDERR_FILENO, "\n");
        return 1;
    }

    if (S_ISDIR(st.st_mode)) {
        if (!recursive) {
            put_str(STDERR_FILENO, "rm: ");
            put_str(STDERR_FILENO, path);
            put_str(STDERR_FILENO, " is a directory\n");
            return 1;
        }
        return rm_dir_contents(path);
    }

    if (unlink(path) < 0) {
        put_str(STDERR_FILENO, "rm: cannot remove ");
        put_str(STDERR_FILENO, path);
        put_str(STDERR_FILENO, "\n");
        return 1;
    }
    return 0;
}

int main(int argc, char **argv)
{
    int i, status = 0;
    int recursive = 0;
    int any_path = 0;

    for (i = 1; i < argc; i++) {
        if (argv[i][0] == '-') {
            int j;
            for (j = 1; argv[i][j]; j++) {
                if (argv[i][j] == 'r')
                    recursive = 1;
            }
        }
    }

    for (i = 1; i < argc; i++) {
        if (argv[i][0] == '-')
            continue;
        any_path = 1;
        if (rm_path(argv[i], recursive) != 0)
            status = 1;
    }

    if (!any_path) {
        put_str(STDERR_FILENO, "usage: rm [-r] path...\n");
        return 1;
    }

    return status;
}
