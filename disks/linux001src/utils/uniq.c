/* uniq - drop repeated adjacent lines.  uniq [-c | -d | -u] [input [output]] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

extern int optind;

struct line {
	char *s;
	int len, cap;
};

static int cflag, dflag, uflag;

static int getline1(FILE *f, struct line *l)
{
	int c;

	l->len = 0;
	while ((c = getc(f)) != EOF && c != '\n') {
		if (l->len + 1 >= l->cap) {
			char *p = malloc(l->cap = l->cap ? l->cap * 2 : 256);

			if (p == NULL) {
				fprintf(stderr, "uniq: out of memory\n");
				exit(1);
			}
			if (l->s) {
				memcpy(p, l->s, l->len);
				free(l->s);
			}
			l->s = p;
		}
		l->s[l->len++] = c;
	}
	return c == EOF && l->len == 0 ? -1 : 0;
}

static void show(FILE *out, struct line *l, long n)
{
	if ((dflag && n == 1) || (uflag && n > 1))
		return;
	if (cflag)
		fprintf(out, "%4ld ", n);
	if (l->len)
		fwrite(l->s, 1, l->len, out);
	putc('\n', out);
}

int main(int argc, char **argv)
{
	int c;
	long n;
	FILE *in = stdin, *out = stdout;
	struct line a, b, t;

	while ((c = getopt(argc, argv, "cdu")) != EOF)
		switch (c) {
		case 'c': cflag = 1; break;
		case 'd': dflag = 1; break;
		case 'u': uflag = 1; break;
		default: goto usage;
		}
	if (cflag + dflag + uflag > 1 || argc - optind > 2)
		goto usage;
	if (optind < argc && strcmp(argv[optind], "-") != 0 &&
	    (in = fopen(argv[optind], "r")) == NULL) {
		fprintf(stderr, "uniq: %s: %s\n", argv[optind], strerror(errno));
		return 1;
	}
	if (optind + 1 < argc && (out = fopen(argv[optind + 1], "w")) == NULL) {
		fprintf(stderr, "uniq: %s: %s\n", argv[optind + 1], strerror(errno));
		return 1;
	}
	memset(&a, 0, sizeof(a));
	memset(&b, 0, sizeof(b));
	if (getline1(in, &a) < 0)
		return 0;
	n = 1;
	while (getline1(in, &b) == 0) {
		if (a.len == b.len && memcmp(a.s, b.s, a.len) == 0) {
			n++;
			continue;
		}
		show(out, &a, n);
		t = a;
		a = b;
		b = t;
		n = 1;
	}
	show(out, &a, n);
	return 0;
usage:
	fprintf(stderr, "usage: uniq [-c | -d | -u] [input [output]]\n");
	return 1;
}
