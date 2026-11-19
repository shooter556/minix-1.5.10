/* tr - translate characters.  tr [-cds] string1 [string2]
 * Strings may use ranges a-z and escapes \n \t \\ \ooo.  A short
 * string2 is padded with its last character.
 */
#include <stdio.h>
#include <string.h>

extern int optind;

static unsigned char set1[512], set2[512];
static int del[256], sq[256];
static unsigned char map[256];

static int next(char **sp)
{
	char *s = *sp;
	int c, i;

	if (*s != '\\' || s[1] == '\0') {
		*sp = s + 1;
		return (unsigned char)*s;
	}
	s++;
	if (*s >= '0' && *s <= '7') {
		for (c = 0, i = 0; i < 3 && *s >= '0' && *s <= '7'; i++)
			c = c * 8 + *s++ - '0';
		*sp = s;
		return c & 0377;
	}
	*sp = s + 1;
	switch (*s) {
	case 'n': return '\n';
	case 't': return '\t';
	case 'r': return '\r';
	case 'b': return '\b';
	case 'f': return '\f';
	}
	return (unsigned char)*s;
}

static int expand(char *s, unsigned char *out)
{
	int n = 0, c, d;

	while (*s && n < 512) {
		c = next(&s);
		if (*s == '-' && s[1]) {
			s++;
			d = next(&s);
			while (c <= d && n < 512)
				out[n++] = c++;
		} else
			out[n++] = c;
	}
	return n;
}

int main(int argc, char **argv)
{
	int c, i, n1, n2 = 0, last = -1;
	int cflag = 0, dflag = 0, sflag = 0;

	while ((c = getopt(argc, argv, "cds")) != EOF)
		switch (c) {
		case 'c': cflag = 1; break;
		case 'd': dflag = 1; break;
		case 's': sflag = 1; break;
		default: goto usage;
		}
	if (optind == argc || argc - optind > 2)
		goto usage;
	n1 = expand(argv[optind], set1);
	if (optind + 1 < argc)
		n2 = expand(argv[optind + 1], set2);
	if (cflag) {
		int in[256];

		memset(in, 0, sizeof(in));
		for (i = 0; i < n1; i++)
			in[set1[i]] = 1;
		for (n1 = 0, c = 0; c < 256; c++)
			if (!in[c])
				set1[n1++] = c;
	}
	for (c = 0; c < 256; c++)
		map[c] = c;
	if (dflag) {
		for (i = 0; i < n1; i++)
			del[set1[i]] = 1;
		if (sflag)
			for (i = 0; i < n2; i++)
				sq[set2[i]] = 1;
	} else if (n2) {
		for (i = 0; i < n1; i++)
			map[set1[i]] = set2[i < n2 ? i : n2 - 1];
		if (sflag)
			for (i = 0; i < n2; i++)
				sq[set2[i]] = 1;
	} else if (sflag) {
		for (i = 0; i < n1; i++)
			sq[set1[i]] = 1;
	} else
		goto usage;
	while ((c = getchar()) != EOF) {
		if (del[c])
			continue;
		c = map[c];
		if (sq[c] && c == last)
			continue;
		putchar(c);
		last = c;
	}
	return 0;
usage:
	fprintf(stderr, "usage: tr [-cs] string1 string2\n"
			"       tr -s string1\n"
			"       tr -d[s] string1 [string2]\n");
	return 1;
}
