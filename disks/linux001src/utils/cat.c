/* cat - concatenate files.  cat [-u] [file...]   ("-" is stdin) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

extern int optind;

static char buf[4096];

static int copy(int fd, char *name)
{
	int n;

	while ((n = read(fd, buf, sizeof(buf))) > 0)
		if (write(1, buf, n) != n) {
			fprintf(stderr, "cat: write error: %s\n", strerror(errno));
			exit(1);
		}
	if (n < 0) {
		fprintf(stderr, "cat: %s: %s\n", name, strerror(errno));
		return 1;
	}
	return 0;
}

int main(int argc, char **argv)
{
	int c, fd, status = 0;

	while ((c = getopt(argc, argv, "u")) != EOF)
		if (c != 'u') {
			fprintf(stderr, "usage: cat [-u] [file...]\n");
			return 1;
		}
	if (optind == argc)
		return copy(0, "stdin");
	for (; optind < argc; optind++) {
		if (strcmp(argv[optind], "-") == 0) {
			status |= copy(0, "stdin");
			continue;
		}
		if ((fd = open(argv[optind], O_RDONLY)) < 0) {
			fprintf(stderr, "cat: %s: %s\n", argv[optind], strerror(errno));
			status = 1;
			continue;
		}
		status |= copy(fd, argv[optind]);
		close(fd);
	}
	return status;
}
