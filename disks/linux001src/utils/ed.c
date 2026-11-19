/* ed - small line editor.  ed [file]
 *
 *   a i c    append after / insert before / change lines (end with ".")
 *   d p n =  delete / print / print numbered / print line number
 *   w [file] write;  q quit (warns once if modified);  Q quit;  h help
 * Addresses: n  .  $  a,b  ,  - an address alone prints that line, an
 * empty line prints the next one.
 * Unlike the real ed it prompts with "*" and explains its errors.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>

static char **lines;
static int nlines, maxlines, cur, modified, warned;
static char *filename;
static int a1, a2;
static char cmd, *rest;

static void *xmalloc(int n)
{
	void *p = malloc(n);

	if (p == NULL) {
		fprintf(stderr, "ed: out of memory\n");
		exit(1);
	}
	return p;
}

static char *xstrdup(char *s)
{
	return strcpy(xmalloc(strlen(s) + 1), s);
}

/* Read a line without its newline; NULL at EOF. */
static char *getline1(FILE *f)
{
	static char *buf;
	static int cap;
	int c, n = 0;

	while ((c = getc(f)) != EOF && c != '\n') {
		if (n + 1 >= cap) {
			char *p = xmalloc(cap = cap ? cap * 2 : 256);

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
	if (buf == NULL)
		buf = xmalloc(cap = 256);
	buf[n] = '\0';
	return buf;
}

static void insert(int pos, char *s)
{
	int i;

	if (nlines == maxlines) {
		char **p = xmalloc((maxlines = maxlines ? maxlines * 2 : 256) * sizeof(char *));

		if (lines) {
			memcpy(p, lines, nlines * sizeof(char *));
			free(lines);
		}
		lines = p;
	}
	for (i = nlines; i > pos; i--)
		lines[i] = lines[i - 1];
	lines[pos] = xstrdup(s);
	nlines++;
}

static void delete(int from, int to)
{
	int i;

	for (i = from - 1; i < to; i++)
		free(lines[i]);
	for (i = to; i < nlines; i++)
		lines[i - (to - from + 1)] = lines[i];
	nlines -= to - from + 1;
}

static void append(int pos)
{
	char *s;

	while ((s = getline1(stdin)) != NULL && strcmp(s, ".") != 0) {
		insert(pos++, s);
		modified = 1;
	}
	cur = pos;
}

static int addr(char **pp)
{
	char *p = *pp;
	int v;

	if (*p == '.') {
		*pp = p + 1;
		return cur;
	}
	if (*p == '$') {
		*pp = p + 1;
		return nlines;
	}
	if (!isdigit(*p))
		return -1;
	for (v = 0; isdigit(*p); p++)
		v = v * 10 + *p - '0';
	*pp = p;
	return v;
}

static void parse(char *p)
{
	int a, empty = *p == '\0';

	a1 = a2 = cur;
	while (*p == ' ' || *p == '\t')
		p++;
	if ((a = addr(&p)) >= 0) {
		a1 = a2 = a;
		if (*p == ',') {
			p++;
			if ((a = addr(&p)) >= 0)
				a2 = a;
		}
	} else if (*p == ',') {
		p++;
		a1 = 1;
		a2 = (a = addr(&p)) >= 0 ? a : nlines;
	} else if (empty)
		a1 = a2 = cur + 1;
	while (*p == ' ' || *p == '\t')
		p++;
	cmd = *p ? *p++ : 'p';
	while (*p == ' ' || *p == '\t')
		p++;
	rest = p;
	for (p += strlen(p); p > rest && (p[-1] == ' ' || p[-1] == '\t'); )
		*--p = '\0';
}

static int badrange(void)
{
	if (nlines == 0 || a1 < 1 || a2 > nlines || a1 > a2) {
		printf("?  invalid address\n");
		return 1;
	}
	return 0;
}

static long readfile(char *name)
{
	FILE *f;
	char *s;
	long n = 0;

	if ((f = fopen(name, "r")) == NULL)
		return -1;
	while ((s = getline1(f)) != NULL) {
		insert(nlines, s);
		n += strlen(s) + 1;
	}
	fclose(f);
	cur = nlines;
	return n;
}

static long writefile(char *name)
{
	FILE *f;
	long n = 0;
	int i;

	if ((f = fopen(name, "w")) == NULL)
		return -1;
	for (i = 0; i < nlines; i++) {
		fputs(lines[i], f);
		putc('\n', f);
		n += strlen(lines[i]) + 1;
	}
	if (fclose(f) != 0)
		return -1;
	modified = 0;
	return n;
}

static void help(void)
{
	fputs("a        append after the line (end input with \".\")\n"
	      "i        insert before the line\n"
	      "c        change lines\n"
	      "d        delete lines\n"
	      "p        print lines\n"
	      "n        print lines with numbers\n"
	      "=        print the line number\n"
	      "w [file] write the buffer\n"
	      "q        quit (warns once if modified)\n"
	      "Q        quit without saving\n"
	      "h        this help\n"
	      "Addresses: n . $ a,b ,   An address alone prints the line,\n"
	      "an empty line prints the next one.\n", stdout);
}

/* Returns 1 to quit. */
static int run(void)
{
	int i;
	long n;
	char *name;

	if (cmd != 'q')
		warned = 0;
	switch (cmd) {
	case 'a':
		if (a2 < 0 || a2 > nlines)
			printf("?  invalid address\n");
		else
			append(a2);
		break;
	case 'i':
		if (a1 < 0 || a1 > nlines)
			printf("?  invalid address\n");
		else
			append(a1 > 0 ? a1 - 1 : 0);
		break;
	case 'c':
		if (badrange())
			break;
		delete(a1, a2);
		modified = 1;
		append(a1 - 1);
		break;
	case 'd':
		if (badrange())
			break;
		delete(a1, a2);
		modified = 1;
		cur = a1 > nlines ? nlines : a1;
		break;
	case 'p':
	case 'n':
		if (badrange())
			break;
		for (i = a1; i <= a2; i++) {
			if (cmd == 'n')
				printf("%d\t", i);
			printf("%s\n", lines[i - 1]);
		}
		cur = a2;
		break;
	case '=':
		printf("%d\n", a2);
		break;
	case 'w':
		name = *rest ? rest : filename;
		if (name == NULL) {
			printf("?  no file name\n");
			break;
		}
		if ((n = writefile(name)) < 0) {
			printf("?  %s: %s\n", name, strerror(errno));
			break;
		}
		printf("%ld\n", n);
		if (filename == NULL)
			filename = xstrdup(name);
		break;
	case 'q':
		if (modified && !warned) {
			printf("?  buffer modified - w to save, q again to quit\n");
			warned = 1;
			break;
		}
		return 1;
	case 'Q':
		return 1;
	case 'h':
		help();
		break;
	default:
		printf("?  unknown command\n");
	}
	return 0;
}

int main(int argc, char **argv)
{
	char *s;
	long n;

	if (argc > 2) {
		fprintf(stderr, "usage: ed [file]\n");
		return 1;
	}
	if (argc == 2) {
		filename = argv[1];
		if ((n = readfile(filename)) < 0)
			printf("?  %s: %s\n", filename, strerror(errno));
		else
			printf("%ld\n", n);
	}
	for (;;) {
		printf("*");
		fflush(stdout);
		if ((s = getline1(stdin)) == NULL)
			break;
		parse(s);
		if (run())
			break;
	}
	return 0;
}
