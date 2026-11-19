/* basename - strip directory and suffix.  basename string [suffix] */
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
	char *s, *p;
	int n, m;

	if (argc != 2 && argc != 3) {
		fprintf(stderr, "usage: basename string [suffix]\n");
		return 1;
	}
	s = argv[1];
	n = strlen(s);
	while (n > 1 && s[n - 1] == '/')
		s[--n] = '\0';
	if (n > 1 && (p = strrchr(s, '/')) != NULL)
		s = p + 1;
	if (argc == 3) {
		n = strlen(s);
		m = strlen(argv[2]);
		if (m < n && strcmp(s + n - m, argv[2]) == 0)
			s[n - m] = '\0';
	}
	puts(s);
	return 0;
}
