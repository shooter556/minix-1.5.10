/* dirname - directory part of a path.  dirname string */
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
	char *s;
	int n;

	if (argc != 2) {
		fprintf(stderr, "usage: dirname string\n");
		return 1;
	}
	s = argv[1];
	n = strlen(s);
	while (n > 1 && s[n - 1] == '/')
		n--;
	while (n > 0 && s[n - 1] != '/')
		n--;
	while (n > 1 && s[n - 1] == '/')
		n--;
	if (n == 0)
		puts(".");
	else {
		s[n] = '\0';
		puts(s);
	}
	return 0;
}
