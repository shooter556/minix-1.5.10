/* grep.c - plain string grep for Linux 0.01
 *
 * grep [-n] [-v] [-i] pattern [file...]
 *
 * Searches for lines containing pattern (plain string, no regex).
 *
 * -n : prefix each matching line with its line number
 * -v : invert match - print lines that do NOT contain pattern
 * -i : case-insensitive matching
 *
 * With no files, reads from stdin (useful in pipelines).
 * With multiple files, each matching line is prefixed with filename.
 *
 * Exit status: 0 if any line matched, 1 if no match, 2 on error.
 */
#define __LIBRARY__
#include <unistd.h>
#include <fcntl.h>
#include <string.h>

#define BUFSIZE  1024
#define MAX_LINE 1024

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

static void put_uint(int fd, unsigned long v)
{
    char buf[12];
    int i = 0;

    if (v == 0) {
        write(fd, "0", 1);
        return;
    }
    while (v > 0) {
        buf[i++] = '0' + (v % 10);
        v /= 10;
    }
    while (i > 0)
        write(fd, &buf[--i], 1);
}

static int to_lower(int c)
{
    if (c >= 'A' && c <= 'Z')
        return c + 32;
    return c;
}

/* Plain substring search. If case_fold is set, both the line and
   the pattern are compared case-insensitively without modifying either.
   Returns 1 if pattern is found anywhere in line, 0 otherwise. */
static int str_contains(const char *line, const char *pat, int case_fold)
{
    int plen = my_strlen(pat);
    int i, j;

    if (plen == 0)
        return 1;   /* empty pattern matches everything */

    for (i = 0; line[i]; i++) {
        for (j = 0; j < plen; j++) {
            int lc = (unsigned char)line[i + j];
            int pc = (unsigned char)pat[j];
            if (case_fold) {
                lc = to_lower(lc);
                pc = to_lower(pc);
            }
            if (lc != pc)
                break;
        }
        if (j == plen)
            return 1;
    }
    return 0;
}

/* Reads file fd line by line, printing lines that match (or don't
   match, if invert is set). Returns 1 if any line was printed. */
static int grep_fd(int fd, const char *fname, const char *pat,
                   int show_num, int invert, int case_fold,
                   int show_fname)
{
    char buf[BUFSIZE];
    char line[MAX_LINE];
    int  line_pos = 0;
    unsigned long line_num = 0;
    int  matched = 0;
    int  n, i;

    while ((n = read(fd, buf, BUFSIZE)) > 0) {
        for (i = 0; i < n; i++) {
            char c = buf[i];

            if (c == '\n') {
                int hit;
                line[line_pos] = '\0';
                line_num++;

                hit = str_contains(line, pat, case_fold);
                if (invert) hit = !hit;

                if (hit) {
                    matched = 1;
                    if (show_fname) {
                        put_str(STDOUT_FILENO, fname);
                        put_str(STDOUT_FILENO, ":");
                    }
                    if (show_num) {
                        put_uint(STDOUT_FILENO, line_num);
                        put_str(STDOUT_FILENO, ":");
                    }
                    put_str(STDOUT_FILENO, line);
                    put_str(STDOUT_FILENO, "\n");
                }
                line_pos = 0;
            } else if (line_pos < MAX_LINE - 1) {
                line[line_pos++] = c;
            }
        }
    }

    /* Handle file not ending with a newline. */
    if (line_pos > 0) {
        int hit;
        line[line_pos] = '\0';
        line_num++;

        hit = str_contains(line, pat, case_fold);
        if (invert) hit = !hit;

        if (hit) {
            matched = 1;
            if (show_fname) {
                put_str(STDOUT_FILENO, fname);
                put_str(STDOUT_FILENO, ":");
            }
            if (show_num) {
                put_uint(STDOUT_FILENO, line_num);
                put_str(STDOUT_FILENO, ":");
            }
            put_str(STDOUT_FILENO, line);
            put_str(STDOUT_FILENO, "\n");
        }
    }

    return matched;
}

int main(int argc, char **argv)
{
    int i, j;
    int show_num  = 0;
    int invert    = 0;
    int case_fold = 0;
    const char *pat = NULL;
    int file_count = 0;
    int any_match = 0;
    int status = 1;   /* 1 = no match, 0 = matched, 2 = error */

    /* Parse flags, then take first non-flag arg as pattern. */
    for (i = 1; i < argc; i++) {
        if (argv[i][0] == '-' && argv[i][1]) {
            for (j = 1; argv[i][j]; j++) {
                if      (argv[i][j] == 'n') show_num  = 1;
                else if (argv[i][j] == 'v') invert    = 1;
                else if (argv[i][j] == 'i') case_fold = 1;
                else {
                    put_str(STDERR_FILENO, "grep: unknown flag -");
                    write(STDERR_FILENO, &argv[i][j], 1);
                    put_str(STDERR_FILENO, "\n");
                    return 2;
                }
            }
        } else if (!pat) {
            pat = argv[i];
        } else {
            file_count++;
        }
    }

    if (!pat) {
        put_str(STDERR_FILENO, "usage: grep [-n] [-v] [-i] pattern [file...]\n");
        return 2;
    }

    /* Count actual file arguments (after the pattern). */
    file_count = 0;
    for (i = 1; i < argc; i++) {
        if (argv[i][0] == '-' && argv[i][1])
            continue;
        if (argv[i] == pat)
            continue;
        file_count++;
    }

    if (file_count == 0) {
        /* No files given - read from stdin. */
        any_match = grep_fd(STDIN_FILENO, "(stdin)", pat,
                            show_num, invert, case_fold, 0);
    } else {
        /* Process each file. Show filename prefix when >1 file. */
        int show_fname = (file_count > 1);
        int past_pat = 0;

        for (i = 1; i < argc; i++) {
            int fd;

            if (argv[i][0] == '-' && argv[i][1])
                continue;
            if (!past_pat && argv[i] == pat) {
                past_pat = 1;
                continue;
            }

            fd = open(argv[i], O_RDONLY);
            if (fd < 0) {
                put_str(STDERR_FILENO, "grep: cannot open ");
                put_str(STDERR_FILENO, argv[i]);
                put_str(STDERR_FILENO, "\n");
                status = 2;
                continue;
            }

            if (grep_fd(fd, argv[i], pat,
                        show_num, invert, case_fold, show_fname))
                any_match = 1;

            close(fd);
        }
    }

    if (status != 2)
        status = any_match ? 0 : 1;

    return status;
}
