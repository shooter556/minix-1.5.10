/* wc - count lines, words and bytes.  wc [-lwc] [file...] */
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

extern int optind;

static int lflag, wflag, cflag;
static long tl, tw, tc;
static char buf[4096];

static void show(long l, long w, long c, char *name)
{
	if (lflag)
		printf(" %7ld", l);
	if (wflag)
		printf(" %7ld", w);
	if (cflag)
		printf(" %7ld", c);
	if (name)
		printf(" %s", name);
	putchar('\n');
}

static int count(int fd, char *name)
{
	long l = 0, w = 0, c = 0;
	int n, i, inword = 0;

	while ((n = read(fd, buf, sizeof(buf))) > 0) {
		c += n;
		for (i = 0; i < n; i++)
			switch (buf[i]) {
			case '\n':
				l++;
			case ' ': case '\t': case '\r': case '\f': case '\v':
				inword = 0;
				break;
			default:
				if (!inword)
					w++;
				inword = 1;
			}
	}
	if (n < 0) {
		fprintf(stderr, "wc: %s: %s\n", name ? name : "stdin", strerror(errno));
		return 1;
	}
	show(l, w, c, name);
	tl += l;
	tw += w;
	tc += c;
	return 0;
}

int main(int argc, char **argv)
{
	int c, fd, nfiles, status = 0;

	while ((c = getopt(argc, argv, "lwc")) != EOF)
		switch (c) {
		case 'l': lflag = 1; break;
		case 'w': wflag = 1; break;
		case 'c': cflag = 1; break;
		default:
			fprintf(stderr, "usage: wc [-lwc] [file...]\n");
			return 1;
		}
	if (!lflag && !wflag && !cflag)
		lflag = wflag = cflag = 1;
	if (optind == argc)
		return count(0, NULL);
	nfiles = argc - optind;
	for (; optind < argc; optind++) {
		if ((fd = open(argv[optind], O_RDONLY)) < 0) {
			fprintf(stderr, "wc: %s: %s\n", argv[optind], strerror(errno));
			status = 1;
			continue;
		}
		status |= count(fd, argv[optind]);
		close(fd);
	}
	if (nfiles > 1)
		show(tl, tw, tc, "total");
	return status;
}
