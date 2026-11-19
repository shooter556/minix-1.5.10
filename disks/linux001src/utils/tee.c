/* tee - copy stdin to stdout and files.  tee [-ai] [file...] */
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <unistd.h>

extern int optind;

#define MAXFD 16

static char buf[4096];

int main(int argc, char **argv)
{
	int c, i, n, nfd = 0, status = 0;
	int fd[MAXFD + 1];
	int flags = O_WRONLY | O_CREAT | O_TRUNC;

	while ((c = getopt(argc, argv, "ai")) != EOF)
		switch (c) {
		case 'a': flags = O_WRONLY | O_CREAT | O_APPEND; break;
		case 'i': signal(SIGINT, SIG_IGN); break;
		default:
			fprintf(stderr, "usage: tee [-ai] [file...]\n");
			return 1;
		}
	fd[nfd++] = 1;
	for (; optind < argc; optind++) {
		if (nfd > MAXFD) {
			fprintf(stderr, "tee: too many files\n");
			return 1;
		}
		if ((fd[nfd] = open(argv[optind], flags, 0666)) < 0) {
			fprintf(stderr, "tee: %s: %s\n", argv[optind], strerror(errno));
			status = 1;
			continue;
		}
		nfd++;
	}
	while ((n = read(0, buf, sizeof(buf))) > 0)
		for (i = 0; i < nfd; i++)
			if (fd[i] >= 0 && write(fd[i], buf, n) != n) {
				fprintf(stderr, "tee: write error: %s\n", strerror(errno));
				fd[i] = -1;
				status = 1;
			}
	return status;
}
