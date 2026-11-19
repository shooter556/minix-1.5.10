/* grep - search for a fixed string (no regular expressions).
 * grep [-cilnsv] string [file...]
 * Exit status: 0 a line was selected, 1 none, 2 error.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>

extern int optind;

static int cflag, iflag, lflag, nflag, sflag, vflag, prefix;
static char *pat;
static int patlen;
static char *line;
static int linecap;

static int getline1(FILE *f)
{
	int c, n = 0;

	while ((c = getc(f)) != EOF && c != '\n') {
		if (n + 1 >= linecap) {
			char *p = malloc(linecap = linecap ? linecap * 2 : 256);

			if (p == NULL) {
				fprintf(stderr, "grep: out of memory\n");
				exit(2);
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
		return -1;
	if (n > 0)
		line[n] = '\0';
	return n;
}

static int match(char *s, int len)
{
	int i, j;

	for (i = 0; i + patlen <= len; i++) {
		for (j = 0; j < patlen; j++)
			if (iflag ? tolower((unsigned char)s[i + j]) != pat[j]
				  : s[i + j] != pat[j])
				break;
		if (j == patlen)
			return 1;
	}
	return 0;
}

static int grep(FILE *f, char *name)
{
	long lineno = 0, hits = 0;
	int len;
	static char empty[1];

	while ((len = getline1(f)) >= 0) {
		lineno++;
		if (match(len ? line : empty, len) == vflag)
			continue;
		hits++;
		if (lflag) {
			printf("%s\n", name);
			return 1;
		}
		if (cflag)
			continue;
		if (prefix)
			printf("%s:", name);
		if (nflag)
			printf("%ld:", lineno);
		printf("%s\n", len ? line : "");
	}
	if (cflag) {
		if (prefix)
			printf("%s:", name);
		printf("%ld\n", hits);
	}
	return hits > 0;
}

int main(int argc, char **argv)
{
	int c, i, found = 0, error = 0;
	FILE *f;

	while ((c = getopt(argc, argv, "cilnsv")) != EOF)
		switch (c) {
		case 'c': cflag = 1; break;
		case 'i': iflag = 1; break;
		case 'l': lflag = 1; break;
		case 'n': nflag = 1; break;
		case 's': sflag = 1; break;
		case 'v': vflag = 1; break;
		default: goto usage;
		}
	if (optind == argc)
		goto usage;
	pat = argv[optind++];
	patlen = strlen(pat);
	if (iflag)
		for (i = 0; i < patlen; i++)
			pat[i] = tolower((unsigned char)pat[i]);
	if (optind == argc)
		return grep(stdin, "stdin") ? 0 : 1;
	prefix = argc - optind > 1;
	for (; optind < argc; optind++) {
		if ((f = fopen(argv[optind], "r")) == NULL) {
			if (!sflag)
				fprintf(stderr, "grep: %s: %s\n", argv[optind], strerror(errno));
			error = 1;
			continue;
		}
		found |= grep(f, argv[optind]);
		fclose(f);
	}
	return error ? 2 : found ? 0 : 1;
usage:
	fprintf(stderr, "usage: grep [-cilnsv] string [file...]\n");
	return 2;
}
