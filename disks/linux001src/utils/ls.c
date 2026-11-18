/* ls.c - 'ls' for Linux 0.01
 *
 * ls [-a] [-l] [path]
 *
 * Without path, lists the current directory (.).
 * With a file path, lists just that file (no directory traversal).
 * With a directory path, lists contents of that directory.
 *
 * -a : show entries whose name starts with '.' (hidden by default)
 * -l : long format - mode, link count, uid, gid, size, mtime, name
 * -a and -l can be combined in any order/grouping: -al, -la, -a -l
 *
 * Reads directories as raw 16-byte struct dir_entry records, since
 * Linux 0.01 has no opendir()/readdir() library call.
 *
 * mtime formatting relies on / and % (division) - verified after the
 * kernel_mktime() year-underflow fix, so should be trustworthy for
 * any date from 1970 up to the normal 32-bit time_t range.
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
    while (*s++)
        n++;
    return n;
}

static void put_str(int fd, const char *s)
{
    write(fd, s, my_strlen(s));
}

/* Right-justify an unsigned value in a field of `width` chars, space-padded.
   Used for the nlink/uid/gid/size columns and for the day-of-month. */
static void put_uint_padded(int fd, unsigned long v, int width)
{
    char buf[12];
    int i = 0, pad;

    if (v == 0) {
        buf[i++] = '0';
    } else {
        while (v > 0) {
            buf[i++] = '0' + (v % 10);
            v /= 10;
        }
    }
    for (pad = width - i; pad > 0; pad--)
        put_str(fd, " ");
    while (i > 0)
        write(fd, &buf[--i], 1);
}

/* Zero-pad an unsigned value to exactly `width` digits - used only for
   the hour:minute part of the timestamp. */
static void put_uint_zeropad(int fd, unsigned long v, int width)
{
    char buf[12];
    int i = 0;

    if (v == 0) {
        buf[i++] = '0';
    } else {
        while (v > 0) {
            buf[i++] = '0' + (v % 10);
            v /= 10;
        }
    }
    while (i < width) {
        buf[i++] = '0';
    }
    while (i > 0)
        write(fd, &buf[--i], 1);
}

static void mode_to_str(umode_t mode, char *buf)
{
    static const char perm_chars[3] = {'r', 'w', 'x'};
    int i;

    if (S_ISDIR(mode))
        buf[0] = 'd';
    else if (S_ISCHR(mode))
        buf[0] = 'c';
    else if (S_ISBLK(mode))
        buf[0] = 'b';
    else if (S_ISFIFO(mode))
        buf[0] = 'p';
    else
        buf[0] = '-';

    for (i = 0; i < 9; i++) {
        int bit = 1 << (8 - i);
        buf[1 + i] = (mode & bit) ? perm_chars[i % 3] : '-';
    }
    buf[10] = '\0';
}

static const int days_in_month[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
static const char *month_names[12] = {
    "Jan","Feb","Mar","Apr","May","Jun",
    "Jul","Aug","Sep","Oct","Nov","Dec"
};

static int is_leap(int y)
{
    return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
}

static void epoch_to_ymdhm(long t, int *year, int *mon, int *mday,
                            int *hour, int *min)
{
    long days = t / 86400;
    long rem  = t % 86400;
    int y = 1970, m;

    *hour = rem / 3600;
    *min  = (rem % 3600) / 60;

    for (;;) {
        int dy = is_leap(y) ? 366 : 365;
        if (days < dy)
            break;
        days -= dy;
        y++;
    }
    *year = y;

    for (m = 0; ; m++) {
        int dm = days_in_month[m];
        if (m == 1 && is_leap(y))
            dm = 29;
        if (days < dm)
            break;
        days -= dm;
    }
    *mon = m;
    *mday = days + 1;
}

static void put_mtime(int fd, long t)
{
    int year, mon, mday, hour, min;

    epoch_to_ymdhm(t, &year, &mon, &mday, &hour, &min);

    put_str(fd, month_names[mon]);
    put_str(fd, " ");
    put_uint_padded(fd, mday, 2);
    put_str(fd, " ");
    put_uint_zeropad(fd, hour, 2);
    put_str(fd, ":");
    put_uint_zeropad(fd, min, 2);
}

/* Print one file in long format (-l mode). Called for both directory
   entries and single files. */
static void print_long_entry(const char *name, struct stat *st)
{
    char modebuf[11];

    mode_to_str(st->st_mode, modebuf);
    put_str(STDOUT_FILENO, modebuf);
    put_str(STDOUT_FILENO, " ");
    put_uint_padded(STDOUT_FILENO, st->st_nlink, 3);
    put_str(STDOUT_FILENO, " ");
    put_uint_padded(STDOUT_FILENO, st->st_uid, 4);
    put_str(STDOUT_FILENO, " ");
    put_uint_padded(STDOUT_FILENO, st->st_gid, 4);
    put_str(STDOUT_FILENO, " ");
    put_uint_padded(STDOUT_FILENO, st->st_size, 7);
    put_str(STDOUT_FILENO, " ");
    put_mtime(STDOUT_FILENO, st->st_mtime);
    put_str(STDOUT_FILENO, " ");
    put_str(STDOUT_FILENO, name);
    put_str(STDOUT_FILENO, "\n");
}

int main(int argc, char **argv)
{
    const char *path = ".";
    int show_all = 0, long_fmt = 0;
    int i, fd;
    struct dir_entry de;
    struct stat st;
    char namebuf[NAME_LEN + 1];

    for (i = 1; i < argc; i++) {
        if (argv[i][0] == '-') {
            int j;
            for (j = 1; argv[i][j]; j++) {
                if (argv[i][j] == 'a') show_all = 1;
                else if (argv[i][j] == 'l') long_fmt = 1;
            }
        } else {
            path = argv[i];
        }
    }

    /* Check what kind of path this is. */
    if (stat(path, &st) < 0) {
        put_str(STDERR_FILENO, "ls: cannot stat ");
        put_str(STDERR_FILENO, path);
        put_str(STDERR_FILENO, "\n");
        return 1;
    }

    /* If it's a plain file (not a directory), just list that one file. */
    if (!S_ISDIR(st.st_mode)) {
        if (long_fmt) {
            const char *name = path;
            int k;
            /* Extract just the basename for display. */
            for (k = my_strlen(path) - 1; k >= 0; k--) {
                if (path[k] == '/') {
                    name = path + k + 1;
                    break;
                }
            }
            print_long_entry(name, &st);
        } else {
            put_str(STDOUT_FILENO, path);
            put_str(STDOUT_FILENO, "\n");
        }
        return 0;
    }

    /* It's a directory - open it and list its contents. */
    fd = open(path, O_RDONLY);
    if (fd < 0) {
        put_str(STDERR_FILENO, "ls: cannot open ");
        put_str(STDERR_FILENO, path);
        put_str(STDERR_FILENO, "\n");
        return 1;
    }

    while (read(fd, (char *)&de, sizeof(de)) == sizeof(de)) {
        int k;

        if (de.inode == 0)
            continue;
        if (!show_all && de.name[0] == '.')
            continue;

        for (k = 0; k < NAME_LEN && de.name[k]; k++)
            namebuf[k] = de.name[k];
        namebuf[k] = '\0';

        if (long_fmt) {
            /* For directory listing in -l mode, we need the full stat info.
               Build the full path and stat it. */
            char full[128];
            int j;
            j = 0;
            while (path[j]) { full[j] = path[j]; j++; }
            if (j > 0 && full[j - 1] != '/')
                full[j++] = '/';
            { int m = 0; while (namebuf[m]) full[j++] = namebuf[m++]; }
            full[j] = '\0';

            if (stat(full, &st) == 0) {
                print_long_entry(namebuf, &st);
            } else {
                put_str(STDERR_FILENO, "ls: cannot stat ");
                put_str(STDERR_FILENO, full);
                put_str(STDERR_FILENO, "\n");
            }
        } else {
            put_str(STDOUT_FILENO, namebuf);
            put_str(STDOUT_FILENO, "\n");
        }
    }

    close(fd);
    return 0;
}
