/* wc.c - minimal 'wc' for Linux 0.01
 *
 * wc [-l] [-w] [-c] [file...]
 *
 * Counts lines, words, and bytes in files.
 * Without options, displays all three counts.
 * With -l: count only lines (newline characters)
 * With -w: count only words (space/tab/newline separated)
 * With -c: count only bytes
 *
 * Multiple options can be combined: wc -lw file (show lines and words)
 * Multiple files are displayed separately, no total line yet.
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

/* Print an unsigned integer right-aligned in a field of `width` chars. */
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

/* Check if a character is whitespace (space, tab, newline). */
static int is_whitespace(char c)
{
    return c == ' ' || c == '\t' || c == '\n';
}

/* Count lines, words, and bytes in a file. */
static int count_file(const char *path, int count_lines, int count_words,
                       int count_bytes, unsigned long *lines,
                       unsigned long *words, unsigned long *bytes)
{
    int fd;
    int n;
    char buf[BUFSIZE];
    unsigned long line_count = 0, word_count = 0, byte_count = 0;
    int in_word = 0;
    int i;

    fd = open(path, O_RDONLY);
    if (fd < 0) {
        put_str(STDERR_FILENO, "wc: cannot open ");
        put_str(STDERR_FILENO, path);
        put_str(STDERR_FILENO, "\n");
        return 1;
    }

    while ((n = read(fd, buf, BUFSIZE)) > 0) {
        byte_count += n;

        for (i = 0; i < n; i++) {
            char c = buf[i];

            if (c == '\n')
                line_count++;

            if (is_whitespace(c)) {
                in_word = 0;
            } else {
                if (!in_word) {
                    word_count++;
                    in_word = 1;
                }
            }
        }
    }

    close(fd);

    if (n < 0) {
        put_str(STDERR_FILENO, "wc: read error on ");
        put_str(STDERR_FILENO, path);
        put_str(STDERR_FILENO, "\n");
        return 1;
    }

    *lines = line_count;
    *words = word_count;
    *bytes = byte_count;
    return 0;
}

int main(int argc, char **argv)
{
    int i, status = 0;
    int count_lines = 0, count_words = 0, count_bytes = 0;
    int show_all = 1;
    int any_file = 0;
    unsigned long lines, words, bytes;
    int j;

    /* Parse flags. */
    for (i = 1; i < argc; i++) {
        if (argv[i][0] == '-') {
            show_all = 0;
            for (j = 1; argv[i][j]; j++) {
                if (argv[i][j] == 'l') count_lines = 1;
                else if (argv[i][j] == 'w') count_words = 1;
                else if (argv[i][j] == 'c') count_bytes = 1;
            }
        }
    }

    /* If no flags were given, count all three. */
    if (show_all) {
        count_lines = 1;
        count_words = 1;
        count_bytes = 1;
    }

    /* Process each file. */
    for (i = 1; i < argc; i++) {
        if (argv[i][0] == '-')
            continue;
        any_file = 1;

        if (count_file(argv[i], count_lines, count_words, count_bytes,
                       &lines, &words, &bytes) != 0) {
            status = 1;
            continue;
        }

        /* Print requested counts. */
        if (count_lines) {
            put_uint_padded(STDOUT_FILENO, lines, 7);
        }
        if (count_words) {
            put_uint_padded(STDOUT_FILENO, words, 7);
        }
        if (count_bytes) {
            put_uint_padded(STDOUT_FILENO, bytes, 7);
        }
        put_str(STDOUT_FILENO, " ");
        put_str(STDOUT_FILENO, argv[i]);
        put_str(STDOUT_FILENO, "\n");
    }

    if (!any_file) {
        put_str(STDERR_FILENO, "usage: wc [-l] [-w] [-c] file...\n");
        return 1;
    }

    return status;
}
