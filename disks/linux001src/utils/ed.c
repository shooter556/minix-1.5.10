/* ed.c - minimal line editor for Linux 0.01
 *
 * Usage: ed [file]
 *
 * Commands (address is optional unless noted - see 'h' for full list):
 *   a        append text after addressed line
 *   i        insert text before addressed line
 *   c        change (replace) addressed line(s)
 *   d        delete addressed line(s)
 *   p        print addressed line(s)
 *   n        print addressed line(s) WITH line numbers
 *   =        print addressed line number
 *   w [file] write buffer to file
 *   q / Q    quit (q warns once if unsaved; Q never warns)
 *   h / help show command summary
 *
 * Addresses: a plain number, '.' (current line), '$' (last line),
 * or "addr1,addr2" for a range. An address alone means "p" on that
 * address. A blank line advances to and prints the next line.
 *
 * DEVIATIONS FROM AUTHENTIC 1991 ed, done deliberately for usability:
 *   - prints a "*" prompt (real ed is silent by default)
 *   - error messages are slightly descriptive (real ed just prints "?")
 * Both are easy to strip back out if strict authenticity is wanted.
 *
 * Entire buffer is held in a fixed-size static array - no malloc/brk
 * usage. MAX_LINES/MAX_LINE_LEN cap what can be edited; going over
 * silently truncates rather than crashing.
 */
#define __LIBRARY__
#include <unistd.h>
#include <fcntl.h>
#include <string.h>

#define MAX_LINES 1000
#define MAX_LINE_LEN 256
#define BUFSIZE 1024

static char lines[MAX_LINES][MAX_LINE_LEN];
static int num_lines = 0;
static int current_line = 0;
static int modified = 0;
static int quit_warned = 0;
static char filename[128];

static int addr1, addr2;
static int have_addr1, have_addr2;
static char cmd;
static char *rest;

static void put_str(int fd, const char *s)
{
    write(fd, s, strlen(s));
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

static int read_line(char *buf, int maxlen)
{
    int pos = 0;
    int n;
    char c;

    for (;;) {
        n = read(STDIN_FILENO, &c, 1);
        if (n <= 0) {
            if (pos == 0)
                return -1;
            break;
        }
        if (c == '\n' || c == '\r')
            break;
        if (pos < maxlen - 1)
            buf[pos++] = c;
    }
    buf[pos] = '\0';
    return pos;
}

static void rstrip(char *s)
{
    int len = strlen(s);
    while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == '\t'))
        len--;
    s[len] = '\0';
}

static void skip_spaces(const char **p)
{
    while (**p == ' ' || **p == '\t')
        (*p)++;
}

static int parse_one_addr(const char **p)
{
    const char *s = *p;
    int val;

    if (*s == '.') {
        *p = s + 1;
        return current_line;
    }
    if (*s == '$') {
        *p = s + 1;
        return num_lines;
    }
    if (*s >= '0' && *s <= '9') {
        val = 0;
        while (*s >= '0' && *s <= '9') {
            val = val * 10 + (*s - '0');
            s++;
        }
        *p = s;
        return val;
    }
    return -1;
}

static void parse_command(char *line)
{
    char *p = line;
    int a;
    int line_was_empty = (line[0] == '\0');

    have_addr1 = have_addr2 = 0;
    addr1 = addr2 = current_line;

    skip_spaces((const char **)&p);
    a = parse_one_addr((const char **)&p);
    if (a >= 0) {
        addr1 = a;
        have_addr1 = 1;
        skip_spaces((const char **)&p);
        if (*p == ',') {
            p++;
            skip_spaces((const char **)&p);
            a = parse_one_addr((const char **)&p);
            addr2 = (a >= 0) ? a : addr1;
            have_addr2 = 1;
        } else {
            addr2 = addr1;
        }
    } else if (*p == ',') {
        p++;
        skip_spaces((const char **)&p);
        addr1 = 1;
        a = parse_one_addr((const char **)&p);
        addr2 = (a >= 0) ? a : num_lines;
        have_addr1 = have_addr2 = 1;
    }

    skip_spaces((const char **)&p);
    cmd = *p;
    if (cmd)
        p++;
    skip_spaces((const char **)&p);
    rest = p;

    if (cmd == '\0') {
        cmd = 'p';
        if (!have_addr1 && line_was_empty) {
            addr1 = addr2 = current_line + 1;
        }
    }
}

static void read_text_until_dot(int insert_pos)
{
    char linebuf[MAX_LINE_LEN];
    int len, i;

    for (;;) {
        len = read_line(linebuf, MAX_LINE_LEN);
        if (len < 0)
            break;
        if (linebuf[0] == '.' && linebuf[1] == '\0')
            break;

        if (num_lines >= MAX_LINES) {
            put_str(STDOUT_FILENO, "?  buffer full, line discarded\n");
            continue;
        }

        for (i = num_lines; i > insert_pos; i--)
            strcpy(lines[i], lines[i - 1]);
        strcpy(lines[insert_pos], linebuf);
        num_lines++;
        insert_pos++;
        modified = 1;
    }
    current_line = insert_pos;
}

static long load_file(const char *path)
{
    int fd, n, i, pos;
    char buf[BUFSIZE];
    long total = 0;
    char c;

    fd = open(path, O_RDONLY);
    if (fd < 0)
        return -1;

    num_lines = 0;
    pos = 0;
    while ((n = read(fd, buf, BUFSIZE)) > 0) {
        total += n;
        for (i = 0; i < n; i++) {
            c = buf[i];
            if (c == '\n') {
                lines[num_lines][pos] = '\0';
                num_lines++;
                pos = 0;
                if (num_lines >= MAX_LINES)
                    break;
            } else if (pos < MAX_LINE_LEN - 1) {
                lines[num_lines][pos++] = c;
            }
        }
        if (num_lines >= MAX_LINES) {
            put_str(STDOUT_FILENO, "?  file truncated, too many lines\n");
            break;
        }
    }
    close(fd);
    current_line = num_lines;
    modified = 0;
    return total;
}

static long write_file(const char *path)
{
    int fd, i, len;
    long total = 0;

    fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0)
        return -1;

    for (i = 0; i < num_lines; i++) {
        len = strlen(lines[i]);
        write(fd, lines[i], len);
        write(fd, "\n", 1);
        total += len + 1;
    }
    close(fd);
    modified = 0;
    return total;
}

static void print_help(void)
{
    put_str(STDOUT_FILENO, "Commands (address optional unless noted):\n");
    put_str(STDOUT_FILENO, "  a        append text after addressed line (end with '.')\n");
    put_str(STDOUT_FILENO, "  i        insert text before addressed line (end with '.')\n");
    put_str(STDOUT_FILENO, "  c        change addressed line(s) - delete then insert\n");
    put_str(STDOUT_FILENO, "  d        delete addressed line(s)\n");
    put_str(STDOUT_FILENO, "  p        print addressed line(s)\n");
    put_str(STDOUT_FILENO, "  n        print addressed line(s) WITH line numbers\n");
    put_str(STDOUT_FILENO, "  =        print addressed line number\n");
    put_str(STDOUT_FILENO, "  w [file] write buffer to file (default: current filename)\n");
    put_str(STDOUT_FILENO, "  q        quit (warns once if unsaved changes exist)\n");
    put_str(STDOUT_FILENO, "  Q        quit without saving, no warning\n");
    put_str(STDOUT_FILENO, "  h/help   show this help\n");
    put_str(STDOUT_FILENO, "Addresses: n | . (current) | $ (last) | a,b (range)\n");
    put_str(STDOUT_FILENO, "An address alone prints that line. Blank input advances\n");
    put_str(STDOUT_FILENO, "to and prints the next line.\n");
}

/* Prints lines [from..to] (1-based, inclusive). When with_numbers is
   set, each line is prefixed with its line number and a tab - this is
   what the 'n' command uses to answer "which line number is this?". */
static void print_lines(int from, int to, int with_numbers)
{
    int i;

    for (i = from; i <= to; i++) {
        if (with_numbers) {
            put_uint(STDOUT_FILENO, i);
            put_str(STDOUT_FILENO, "\t");
        }
        put_str(STDOUT_FILENO, lines[i - 1]);
        put_str(STDOUT_FILENO, "\n");
    }
    current_line = to;
}

static int do_command(void)
{
    if (cmd == 'a') {
        int insert_pos;
        if (num_lines == 0) {
            insert_pos = 0;
        } else if (addr2 < 0 || addr2 > num_lines) {
            put_str(STDOUT_FILENO, "?  invalid address\n");
            return 0;
        } else {
            insert_pos = addr2;
        }
        read_text_until_dot(insert_pos);
        quit_warned = 0;
        return 0;
    }

    if (cmd == 'i') {
        int insert_pos;
        if (num_lines == 0) {
            insert_pos = 0;
        } else if (addr1 < 1 || addr1 > num_lines) {
            put_str(STDOUT_FILENO, "?  invalid address\n");
            return 0;
        } else {
            insert_pos = addr1 - 1;
        }
        read_text_until_dot(insert_pos);
        quit_warned = 0;
        return 0;
    }

    if (cmd == 'd') {
        int count, dst, src;
        if (num_lines == 0 || addr1 < 1 || addr2 > num_lines || addr1 > addr2) {
            put_str(STDOUT_FILENO, "?  invalid address\n");
            return 0;
        }
        count = addr2 - addr1 + 1;
        dst = addr1 - 1;
        src = addr2;
        while (src < num_lines) {
            strcpy(lines[dst], lines[src]);
            dst++;
            src++;
        }
        num_lines -= count;
        modified = 1;
        current_line = (addr1 > num_lines) ? num_lines : addr1;
        quit_warned = 0;
        return 0;
    }

    if (cmd == 'c') {
        int count, dst, src;
        if (num_lines == 0 || addr1 < 1 || addr2 > num_lines || addr1 > addr2) {
            put_str(STDOUT_FILENO, "?  invalid address\n");
            return 0;
        }
        count = addr2 - addr1 + 1;
        dst = addr1 - 1;
        src = addr2;
        while (src < num_lines) {
            strcpy(lines[dst], lines[src]);
            dst++;
            src++;
        }
        num_lines -= count;
        modified = 1;
        read_text_until_dot(addr1 - 1);
        quit_warned = 0;
        return 0;
    }

    if (cmd == 'p') {
        if (num_lines == 0 || addr1 < 1 || addr2 > num_lines || addr1 > addr2) {
            put_str(STDOUT_FILENO, "?  invalid address\n");
            return 0;
        }
        print_lines(addr1, addr2, 0);
        quit_warned = 0;
        return 0;
    }

    if (cmd == 'n') {
        if (num_lines == 0 || addr1 < 1 || addr2 > num_lines || addr1 > addr2) {
            put_str(STDOUT_FILENO, "?  invalid address\n");
            return 0;
        }
        print_lines(addr1, addr2, 1);
        quit_warned = 0;
        return 0;
    }

    if (cmd == '=') {
        put_uint(STDOUT_FILENO, addr2);
        put_str(STDOUT_FILENO, "\n");
        quit_warned = 0;
        return 0;
    }

    if (cmd == 'w') {
        long bytes;
        char *wname;

        rstrip(rest);
        wname = (*rest) ? rest : filename;
        if (!*wname) {
            put_str(STDOUT_FILENO, "?  no filename\n");
            return 0;
        }
        bytes = write_file(wname);
        if (bytes < 0) {
            put_str(STDOUT_FILENO, "?  cannot write file\n");
            return 0;
        }
        put_uint(STDOUT_FILENO, bytes);
        put_str(STDOUT_FILENO, "\n");
        if (!filename[0])
            strcpy(filename, wname);
        quit_warned = 0;
        return 0;
    }

    if (cmd == 'q') {
        if (modified && !quit_warned) {
            put_str(STDOUT_FILENO, "?  buffer modified - w to save, or q again to quit anyway\n");
            quit_warned = 1;
            return 0;
        }
        return 1;
    }

    if (cmd == 'Q')
        return 1;

    if (cmd == 'h') {
        print_help();
        quit_warned = 0;
        return 0;
    }

    put_str(STDOUT_FILENO, "?  unknown command\n");
    return 0;
}

int main(int argc, char **argv)
{
    char cmdline[MAX_LINE_LEN];
    int len;
    long bytes;

    num_lines = 0;
    current_line = 0;
    modified = 0;
    quit_warned = 0;
    filename[0] = '\0';

    if (argc > 1) {
        strcpy(filename, argv[1]);
        bytes = load_file(filename);
        if (bytes < 0) {
            put_str(STDOUT_FILENO, "?\n");
        } else {
            put_uint(STDOUT_FILENO, bytes);
            put_str(STDOUT_FILENO, "\n");
        }
    }

    for (;;) {
        put_str(STDOUT_FILENO, "*");
        len = read_line(cmdline, MAX_LINE_LEN);
        if (len < 0)
            break;
        parse_command(cmdline);
        if (do_command())
            break;
    }

    return 0;
}
