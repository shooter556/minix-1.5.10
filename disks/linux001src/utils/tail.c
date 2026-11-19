/* tail - last lines of a file.
 * tail [-n [+]count | -count | +count] [file...]
 * +count starts at line count.  The whole input is read into memory.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

extern int optind;
extern char *optarg;

static long count = 10;
static int fromstart;
static char *data;
static long size, cap;

static int setcount(char *s)
{
	char *p;

	fromstart = 0;
	if (*s == '+') {
		fromstart = 1;
		s++;
	} else if (*s == '-')
		s++;
	for (p = s; *p; p++)
		if (!isdigit(*p))
			return -1;
	if (p == s)
		return -1;
	count = atol(s);
	return 0;
}

static int slurp(int fd, char *name)
{
	int n;

	size = 0;
	for (;;) {
		if (cap - size < 1024) {
			char *p = malloc(cap = cap ? cap * 2 : 8192);

			if (p == NULL) {
				fprintf(stderr, "tail: out of memory\n");
				exit(1);
			}
			if (data) {
				memcpy(p, data, size);
				free(data);
			}
			data = p;
		}
		if ((n = read(fd, data + size, cap - size)) <= 0)
			break;
		size += n;
	}
	if (n < 0) {
		fprintf(stderr, "tail: %s: %s\n", name, strerror(errno));
		return 1;
	}
	return 0;
}

static void tail(void)
{
	long i, nl = 0;

	if (fromstart) {
		for (i = 0; i < size && nl < count - 1; i++)
			if (data[i] == '\n')
				nl++;
	} else if (count == 0)
		i = size;
	else {
		i = size;
		if (i > 0 && data[i - 1] == '\n')
			i--;
		for (; i > 0; i--)
			if (data[i - 1] == '\n' && ++nl == count)
				break;
	}
	write(1, data + i, size - i);
}

int main(int argc, char **argv)
{
	int c, fd, first = 1, status = 0;

	if (argc > 1 && (argv[1][0] == '-' || argv[1][0] == '+') &&
	    isdigit(argv[1][1])) {
		if (setcount(argv[1]) < 0)
			goto usage;
		argv[1] = argv[0];
		argv++;
		argc--;
	}
	while ((c = getopt(argc, argv, "n:")) != EOF)
		if (c != 'n' || setcount(optarg) < 0)
			goto usage;
	if (optind == argc) {
		if (slurp(0, "stdin") == 0)
			tail();
		return 0;
	}
	for (; optind < argc; optind++) {
		if (strcmp(argv[optind], "-") == 0)
			fd = 0;
		else if ((fd = open(argv[optind], O_RDONLY)) < 0) {
			fprintf(stderr, "tail: %s: %s\n", argv[optind], strerror(errno));
			status = 1;
			continue;
		}
		if (argc - optind > 1 || !first) {
			printf("%s==> %s <==\n", first ? "" : "\n", argv[optind]);
			fflush(stdout);
			first = 0;
		}
		if (slurp(fd, argv[optind]) == 0)
			tail();
		else
			status = 1;
		if (fd != 0)
			close(fd);
	}
	return status;
usage:
	fprintf(stderr, "usage: tail [-n [+]count | -count | +count] [file...]\n");
	return 1;
}
