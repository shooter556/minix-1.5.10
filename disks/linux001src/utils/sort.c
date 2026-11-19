/* sort - sort lines in memory.  sort [-bfnru] [-o output] [file...]
 * -n compares the leading integer (no fractions).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>

extern int optind;
extern char *optarg;

static int bflag, fflag, nflag, rflag, uflag;
static char **lines;
static long nlines, maxlines;

static char *getline1(FILE *f)
{
	static char *buf;
	static int cap;
	int c, n = 0;
	char *s;

	while ((c = getc(f)) != EOF && c != '\n') {
		if (n + 1 >= cap) {
			char *p = malloc(cap = cap ? cap * 2 : 256);

			if (p == NULL)
				goto nomem;
			if (buf) {
				memcpy(p, buf, n);
				free(buf);
			}
			buf = p;
		}
		buf[n++] = c;
	}
	if (c == EOF && n == 0)
		return NULL;
	if ((s = malloc(n + 1)) == NULL)
		goto nomem;
	if (n)
		memcpy(s, buf, n);
	s[n] = '\0';
	return s;
nomem:
	fprintf(stderr, "sort: out of memory\n");
	exit(2);
}

static void add(char *s)
{
	if (nlines == maxlines) {
		char **p = malloc((maxlines = maxlines ? maxlines * 2 : 512) * sizeof(char *));

		if (p == NULL) {
			fprintf(stderr, "sort: out of memory\n");
			exit(2);
		}
		if (lines) {
			memcpy(p, lines, nlines * sizeof(char *));
			free(lines);
		}
		lines = p;
	}
	lines[nlines++] = s;
}

static int compare(char *a, char *b)
{
	int ca, cb;
	long na, nb;

	if (bflag || nflag) {
		while (*a == ' ' || *a == '\t')
			a++;
		while (*b == ' ' || *b == '\t')
			b++;
	}
	if (nflag) {
		na = atol(a);
		nb = atol(b);
		if (na != nb)
			return na < nb ? -1 : 1;
	}
	for (;; a++, b++) {
		ca = (unsigned char)*a;
		cb = (unsigned char)*b;
		if (fflag) {
			ca = toupper(ca);
			cb = toupper(cb);
		}
		if (ca != cb || ca == 0)
			return ca - cb;
	}
}

static int cmp(const void *a, const void *b)
{
	int r = compare(*(char **)a, *(char **)b);

	return rflag ? -r : r;
}

int main(int argc, char **argv)
{
	int c;
	long i;
	char *s, *outname = NULL;
	FILE *f;

	while ((c = getopt(argc, argv, "bfnruo:")) != EOF)
		switch (c) {
		case 'b': bflag = 1; break;
		case 'f': fflag = 1; break;
		case 'n': nflag = 1; break;
		case 'r': rflag = 1; break;
		case 'u': uflag = 1; break;
		case 'o': outname = optarg; break;
		default:
			fprintf(stderr, "usage: sort [-bfnru] [-o output] [file...]\n");
			return 2;
		}
	do {
		s = optind < argc ? argv[optind] : "-";
		if (strcmp(s, "-") == 0)
			f = stdin;
		else if ((f = fopen(s, "r")) == NULL) {
			fprintf(stderr, "sort: %s: %s\n", s, strerror(errno));
			return 2;
		}
		while ((s = getline1(f)) != NULL)
			add(s);
		if (f != stdin)
			fclose(f);
	} while (++optind < argc);
	qsort(lines, nlines, sizeof(char *), cmp);
	if (outname && freopen(outname, "w", stdout) == NULL) {
		fprintf(stderr, "sort: %s: %s\n", outname, strerror(errno));
		return 2;
	}
	for (i = 0; i < nlines; i++)
		if (!uflag || i == 0 || compare(lines[i - 1], lines[i]) != 0)
			printf("%s\n", lines[i]);
	return 0;
}
