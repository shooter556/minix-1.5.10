/* cmp - compare two files byte by byte.  cmp [-l | -s] file1 file2
 * "-" is stdin.  Exit status: 0 same, 1 different, 2 trouble.
 */
#include <stdio.h>
#include <string.h>
#include <errno.h>

extern int optind;

static FILE *openf(char *name)
{
	FILE *f;

	if (strcmp(name, "-") == 0)
		return stdin;
	if ((f = fopen(name, "r")) == NULL)
		fprintf(stderr, "cmp: %s: %s\n", name, strerror(errno));
	return f;
}

int main(int argc, char **argv)
{
	int c, c1, c2, lflag = 0, sflag = 0, differ = 0;
	long pos = 0, line = 1;
	FILE *f1, *f2;

	while ((c = getopt(argc, argv, "ls")) != EOF)
		switch (c) {
		case 'l': lflag = 1; break;
		case 's': sflag = 1; break;
		default: goto usage;
		}
	if (argc - optind != 2 || (lflag && sflag))
		goto usage;
	if ((f1 = openf(argv[optind])) == NULL || (f2 = openf(argv[optind + 1])) == NULL)
		return 2;
	for (;;) {
		c1 = getc(f1);
		c2 = getc(f2);
		pos++;
		if (c1 == EOF || c2 == EOF)
			break;
		if (c1 != c2) {
			if (!lflag) {
				if (!sflag)
					printf("%s %s differ: char %ld, line %ld\n",
					       argv[optind], argv[optind + 1], pos, line);
				return 1;
			}
			printf("%6ld %3o %3o\n", pos, c1, c2);
			differ = 1;
		}
		if (c1 == '\n')
			line++;
	}
	if (c1 != c2) {
		if (!sflag)
			fprintf(stderr, "cmp: EOF on %s\n",
				argv[c1 == EOF ? optind : optind + 1]);
		return 1;
	}
	return differ;
usage:
	fprintf(stderr, "usage: cmp [-l | -s] file1 file2\n");
	return 2;
}
