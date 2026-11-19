/* od - octal dump.  od [-bcdox] [file]
 * -b octal bytes, -c characters, -d decimal words, -o octal words
 * (default), -x hex words.  Repeated lines are shown as "*".
 */
#include <stdio.h>
#include <string.h>
#include <errno.h>

extern int optind;

static char fmts[8];
static int nfmt;

static void line(unsigned char *b, int n, int f)
{
	int i, w;

	for (i = 0; i < n; i += f == 'b' || f == 'c' ? 1 : 2) {
		w = b[i] | (i + 1 < n ? b[i + 1] << 8 : 0);
		switch (f) {
		case 'b':
			printf(" %03o", b[i]);
			break;
		case 'c':
			switch (b[i]) {
			case '\0': printf("  \\0"); break;
			case '\b': printf("  \\b"); break;
			case '\f': printf("  \\f"); break;
			case '\n': printf("  \\n"); break;
			case '\r': printf("  \\r"); break;
			case '\t': printf("  \\t"); break;
			default:
				if (b[i] >= ' ' && b[i] < 0177)
					printf("   %c", b[i]);
				else
					printf(" %03o", b[i]);
			}
			break;
		case 'd': printf("   %05u", w); break;
		case 'o': printf("  %06o", w); break;
		case 'x': printf("    %04x", w); break;
		}
	}
	putchar('\n');
}

int main(int argc, char **argv)
{
	unsigned char b[16], prev[16];
	int c, i, n, star = 0, havprev = 0;
	long addr = 0;
	FILE *f = stdin;

	while ((c = getopt(argc, argv, "bcdox")) != EOF) {
		if (c == '?')
			goto usage;
		if (nfmt < 5 && strchr(fmts, c) == NULL)
			fmts[nfmt++] = c;
	}
	if (nfmt == 0)
		fmts[nfmt++] = 'o';
	if (argc - optind > 1)
		goto usage;
	if (optind < argc && (f = fopen(argv[optind], "r")) == NULL) {
		fprintf(stderr, "od: %s: %s\n", argv[optind], strerror(errno));
		return 1;
	}
	while ((n = fread(b, 1, 16, f)) > 0) {
		if (n == 16 && havprev && memcmp(b, prev, 16) == 0) {
			if (!star)
				printf("*\n");
			star = 1;
		} else {
			star = 0;
			for (i = 0; i < nfmt; i++) {
				if (i == 0)
					printf("%07lo", addr);
				else
					printf("       ");
				line(b, n, fmts[i]);
			}
		}
		memcpy(prev, b, 16);
		havprev = 1;
		addr += n;
	}
	printf("%07lo\n", addr);
	return 0;
usage:
	fprintf(stderr, "usage: od [-bcdox] [file]\n");
	return 1;
}
