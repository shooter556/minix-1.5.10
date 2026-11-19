/* cut - select columns or fields from each line.
 * cut -c list [file...]
 * cut -f list [-d c] [-s] [file...]
 * list: comma separated N, N-M, N- or -M (1-based).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>

extern int optind;
extern char *optarg;

#define MAXRANGE 32
#define BIG 0x7fffffffL

static long lo[MAXRANGE], hi[MAXRANGE];
static int nrange, sflag;
static char delim = '\t';

static int num(char **sp, long *v)
{
	char *s = *sp;

	if (!isdigit(*s))
		return 0;
	*v = 0;
	while (isdigit(*s))
		*v = *v * 10 + *s++ - '0';
	*sp = s;
	return 1;
}

static int parselist(char *s)
{
	for (;;) {
		if (nrange == MAXRANGE)
			return -1;
		if (*s == '-') {
			lo[nrange] = 1;
			s++;
			if (!num(&s, &hi[nrange]))
				return -1;
		} else {
			if (!num(&s, &lo[nrange]))
				return -1;
			hi[nrange] = lo[nrange];
			if (*s == '-') {
				s++;
				if (!num(&s, &hi[nrange]))
					hi[nrange] = BIG;
			}
		}
		if (lo[nrange] < 1 || hi[nrange] < lo[nrange])
			return -1;
		nrange++;
		if (*s == '\0')
			return 0;
		if (*s++ != ',')
			return -1;
	}
}

static int selected(long n)
{
	int i;

	for (i = 0; i < nrange; i++)
		if (n >= lo[i] && n <= hi[i])
			return 1;
	return 0;
}

static void cutc(FILE *f)
{
	int c;
	long col = 0;

	while ((c = getc(f)) != EOF)
		if (c == '\n') {
			putchar(c);
			col = 0;
		} else if (selected(++col))
			putchar(c);
}

static void cutf(FILE *f)
{
	static char *line;
	static int cap;
	int c, n, i, start, out;
	long field;

	for (;;) {
		n = 0;
		while ((c = getc(f)) != EOF && c != '\n') {
			if (n + 1 >= cap) {
				char *p = malloc(cap = cap ? cap * 2 : 256);

				if (p == NULL) {
					fprintf(stderr, "cut: out of memory\n");
					exit(1);
				}
				if (line) {
					memcpy(p, line, n);
					free(line);
				}
				line = p;
			}
			line[n++] = c;
		}
		if (c == EOF && n == 0)
			return;
		if (n == 0 || memchr(line, delim, n) == NULL) {
			if (!sflag) {
				if (n)
					fwrite(line, 1, n, stdout);
				putchar('\n');
			}
			continue;
		}
		field = 1;
		start = 0;
		out = 0;
		for (i = 0; i <= n; i++)
			if (i == n || line[i] == delim) {
				if (selected(field)) {
					if (out++)
						putchar(delim);
					fwrite(line + start, 1, i - start, stdout);
				}
				field++;
				start = i + 1;
			}
		putchar('\n');
	}
}

int main(int argc, char **argv)
{
	int c, mode = 0, status = 0;
	FILE *f;

	while ((c = getopt(argc, argv, "c:f:d:s")) != EOF)
		switch (c) {
		case 'c':
		case 'f':
			if (mode || parselist(optarg) < 0)
				goto usage;
			mode = c;
			break;
		case 'd':
			if (strlen(optarg) != 1)
				goto usage;
			delim = optarg[0];
			break;
		case 's':
			sflag = 1;
			break;
		default:
			goto usage;
		}
	if (!mode)
		goto usage;
	if (optind == argc) {
		if (mode == 'c')
			cutc(stdin);
		else
			cutf(stdin);
		return 0;
	}
	for (; optind < argc; optind++) {
		if (strcmp(argv[optind], "-") == 0)
			f = stdin;
		else if ((f = fopen(argv[optind], "r")) == NULL) {
			fprintf(stderr, "cut: %s: %s\n", argv[optind], strerror(errno));
			status = 1;
			continue;
		}
		if (mode == 'c')
			cutc(f);
		else
			cutf(f);
		if (f != stdin)
			fclose(f);
	}
	return status;
usage:
	fprintf(stderr, "usage: cut -c list [file...]\n"
			"       cut -f list [-d c] [-s] [file...]\n");
	return 1;
}
