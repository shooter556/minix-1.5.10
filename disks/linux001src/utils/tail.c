/* tail.c - minimal 'tail' for Linux 0.01
 *
 * tail [-n lines] [file...]
 *
 * Displays the last N lines of files. Default is 10 lines.
 * -n lines : specify the number of lines to display
 *
 * Examples:
 *   tail file.txt           # show last 10 lines
 *   tail -n 5 file.txt      # show last 5 lines
 *   tail -n 20 file1 file2  # show last 20 lines of both files
 *
 * Limitation: can buffer at most 100 lines, each up to 255 characters.
 * For larger tail requirements, falls back to showing as many as fit.
 *
 * Multiple files are displayed in sequence, with no separator.
 */
#define __LIBRARY__
#include <unistd.h>
#include <fcntl.h>

#define BUFSIZE 1024
#define MAX_TAIL_LINES 100
#define MAX_LINE_LEN 256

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

static void put_char(int fd, char c)
{
    write(fd, &c, 1);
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

/* Display the last `max_lines` lines from the file. Uses a ring buffer
   to store lines without reading the entire file into memory.
   MAX_TAIL_LINES caps how many lines can survive in the buffer -
   once the file has more lines than that, earlier ones are simply
   overwritten in place, which is fine since we only want the tail. */
static int tail_file(const char *path, int max_lines)
{
    int fd;
    int n;
    char buf[BUFSIZE];
    char linebuf[MAX_TAIL_LINES][MAX_LINE_LEN];
    int line_lengths[MAX_TAIL_LINES];
    int current_line = 0;
    int total_lines = 0;
    int line_pos = 0;
    int i, j;
    int stored_lines;
    int oldest_index;
    int lines_to_print;
    int print_skip;
    int start_line;
    int line_idx;

    fd = open(path, O_RDONLY);
    if (fd < 0) {
        put_str(STDERR_FILENO, "tail: cannot open ");
        put_str(STDERR_FILENO, path);
        put_str(STDERR_FILENO, "\n");
        return 1;
    }

    /* Read file and buffer lines into a ring buffer of MAX_TAIL_LINES slots.
       Once total_lines exceeds MAX_TAIL_LINES, older lines are overwritten
       automatically as current_line wraps around. */
    while ((n = read(fd, buf, BUFSIZE)) > 0) {
        for (i = 0; i < n; i++) {
            char c = buf[i];

            if (line_pos < MAX_LINE_LEN - 1) {
                linebuf[current_line][line_pos++] = c;
            }

            if (c == '\n') {
                line_lengths[current_line] = line_pos;
                total_lines++;
                current_line = (current_line + 1) % MAX_TAIL_LINES;
                line_pos = 0;
            }
        }
    }

    /* Handle partial line at EOF (no trailing newline). */
    if (line_pos > 0) {
        line_lengths[current_line] = line_pos;
        total_lines++;
        current_line = (current_line + 1) % MAX_TAIL_LINES;
    }

    close(fd);

    if (n < 0) {
        put_str(STDERR_FILENO, "tail: read error on ");
        put_str(STDERR_FILENO, path);
        put_str(STDERR_FILENO, "\n");
        return 1;
    }

    /* How many lines are actually still sitting in the buffer, and
       where does the oldest surviving one live?
       - If the file had fewer lines than the buffer's capacity, nothing
         was ever overwritten: the oldest line is simply at slot 0.
       - If the file had MORE lines than capacity, the ring wrapped
         around at least once. At this point current_line points at
         the slot that will be written to NEXT - which is exactly the
         slot holding the oldest surviving line (its previous occupant
         was evicted by wraparound, and it hasn't been overwritten
         again yet). */
    if (total_lines < MAX_TAIL_LINES) {
        stored_lines = total_lines;
        oldest_index = 0;
    } else {
        stored_lines = MAX_TAIL_LINES;
        oldest_index = current_line;
    }

    /* Of the lines still in the buffer, we only want the last
       max_lines of them (or all of them, if fewer are available). */
    lines_to_print = (stored_lines < max_lines) ? stored_lines : max_lines;
    print_skip = stored_lines - lines_to_print;
    start_line = (oldest_index + print_skip) % MAX_TAIL_LINES;

    for (i = 0; i < lines_to_print; i++) {
        line_idx = (start_line + i) % MAX_TAIL_LINES;
        for (j = 0; j < line_lengths[line_idx]; j++) {
            put_char(STDOUT_FILENO, linebuf[line_idx][j]);
        }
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
                if (argv[i][2]) {
                    max_lines = parse_int(argv[i] + 2);
                    if (max_lines < 0) {
                        put_str(STDERR_FILENO, "tail: invalid line count\n");
                        return 1;
                    }
                } else if (i + 1 < argc) {
                    max_lines = parse_int(argv[i + 1]);
                    if (max_lines < 0) {
                        put_str(STDERR_FILENO, "tail: invalid line count\n");
                        return 1;
                    }
                    i++;
                } else {
                    put_str(STDERR_FILENO, "tail: -n requires a number\n");
                    return 1;
                }
            }
        }
    }

    if (max_lines > MAX_TAIL_LINES)
        max_lines = MAX_TAIL_LINES;

    for (i = 1; i < argc; i++) {
        if (argv[i][0] == '-') {
            if (argv[i][1] == 'n' && !argv[i][2])
                i++;
            continue;
        }
        any_file = 1;

        if (tail_file(argv[i], max_lines) != 0)
            status = 1;
    }

    if (!any_file) {
        put_str(STDERR_FILENO, "usage: tail [-n lines] file...\n");
        return 1;
    }

    return status;
}
