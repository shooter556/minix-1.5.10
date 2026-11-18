/* head.c - minimal 'head' for Linux 0.01
 *
 * head [-n lines] [file...]
 *
 * Displays the first N lines of files. Default is 10 lines.
 * -n lines : specify the number of lines to display
 *
 * Examples:
 *   head file.txt           # show first 10 lines
 *   head -n 5 file.txt      # show first 5 lines
 *   head -n 20 file1 file2  # show first 20 lines of both files
 *
 * Multiple files are displayed in sequence, with no separator.
 */
#define __LIBRARY__
#include <unistd.h>
#include <fcntl.h>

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

/* Parse a decimal number string. Returns -1 on error. */
static int parse_int(const char *str)
{
    int result = 0;
    int i = 0;

    if (!str[0])
        return -1;

    while (str[i]) {
        char c = str[i];
        if (c < '0' || c > '9')
            return -1;
        result = result * 10 + (c - '0');
        i++;
    }
    return result;
}

/* Display the first `max_lines` lines from the file. */
static int head_file(const char *path, int max_lines)
{
    int fd;
    int n;
    char buf[BUFSIZE];
    int lines = 0;
    int i, printed = 0;

    fd = open(path, O_RDONLY);
    if (fd < 0) {
        put_str(STDERR_FILENO, "head: cannot open ");
        put_str(STDERR_FILENO, path);
        put_str(STDERR_FILENO, "\n");
        return 1;
    }

    while ((n = read(fd, buf, BUFSIZE)) > 0) {
        for (i = 0; i < n; i++) {
            write(STDOUT_FILENO, &buf[i], 1);
            printed++;

            if (buf[i] == '\n') {
                lines++;
                if (lines >= max_lines) {
                    close(fd);
                    return 0;
                }
            }
        }
    }

    close(fd);

    if (n < 0) {
        put_str(STDERR_FILENO, "head: read error on ");
        put_str(STDERR_FILENO, path);
        put_str(STDERR_FILENO, "\n");
        return 1;
    }

    return 0;
}

int main(int argc, char **argv)
{
    int i, status = 0;
    int max_lines = 10;
    int any_file = 0;
    int j;

    /* Parse arguments. */
    for (i = 1; i < argc; i++) {
        if (argv[i][0] == '-') {
            if (argv[i][1] == 'n') {
                /* -n can be "-n 10" or "-n10" */
                if (argv[i][2]) {
                    /* "-n10" style */
                    max_lines = parse_int(argv[i] + 2);
                    if (max_lines < 0) {
                        put_str(STDERR_FILENO, "head: invalid line count\n");
                        return 1;
                    }
                } else if (i + 1 < argc) {
                    /* "-n 10" style */
                    max_lines = parse_int(argv[i + 1]);
                    if (max_lines < 0) {
                        put_str(STDERR_FILENO, "head: invalid line count\n");
                        return 1;
                    }
                    i++;
                } else {
                    put_str(STDERR_FILENO, "head: -n requires a number\n");
                    return 1;
                }
            }
        }
    }

    /* Process files. */
    for (i = 1; i < argc; i++) {
        if (argv[i][0] == '-') {
            /* Skip flag and its argument if it's -n */
            if (argv[i][1] == 'n' && !argv[i][2])
                i++;
            continue;
        }
        any_file = 1;

        if (head_file(argv[i], max_lines) != 0)
            status = 1;
    }

    /* If no files given, read from stdin (not implemented yet). */
    if (!any_file) {
        put_str(STDERR_FILENO, "usage: head [-n lines] file...\n");
        return 1;
    }

    return status;
}
