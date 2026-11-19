/* head - first lines of files.  head [-n count | -count] [file...] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>

extern int optind;
extern char *optarg;

static int number(char *s, long *n)
{
	char *p;

	for (p = s; *p; p++)
		if (!isdigit(*p))
			return -1;
	if (p == s)
		return -1;
	*n = atol(s);
	return 0;
}

static void head(FILE *f, long n)
{
	int c;

	while (n > 0 && (c = getc(f)) != EOF) {
		putchar(c);
		if (c == '\n')
			n--;
	}
}

int main(int argc, char **argv)
{
	long n = 10;
	int c, first = 1, status = 0;
	FILE *f;

	if (argc > 1 && argv[1][0] == '-' && isdigit(argv[1][1])) {
		if (number(argv[1] + 1, &n) < 0)
			goto usage;
		argv[1] = argv[0];
		argv++;
		argc--;
	}
	while ((c = getopt(argc, argv, "n:")) != EOF)
		if (c != 'n' || number(optarg, &n) < 0)
			goto usage;
	if (optind == argc) {
		head(stdin, n);
		return 0;
	}
	for (; optind < argc; optind++) {
		if (strcmp(argv[optind], "-") == 0)
			f = stdin;
		else if ((f = fopen(argv[optind], "r")) == NULL) {
			fprintf(stderr, "head: %s: %s\n", argv[optind], strerror(errno));
			status = 1;
			continue;
		}
		if (argc - optind > 1 || !first) {
			printf("%s==> %s <==\n", first ? "" : "\n", argv[optind]);
			first = 0;
		}
		head(f, n);
		if (f != stdin)
			fclose(f);
	}
	return status;
usage:
	fprintf(stderr, "usage: head [-n count | -count] [file...]\n");
	return 1;
}
