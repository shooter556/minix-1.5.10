/* sleep - pause for some seconds.  sleep seconds */
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <unistd.h>

int main(int argc, char **argv)
{
	char *p;

	if (argc != 2 || argv[1][0] == '\0')
		goto usage;
	for (p = argv[1]; *p; p++)
		if (!isdigit(*p))
			goto usage;
	sleep((unsigned)atol(argv[1]));
	return 0;
usage:
	fprintf(stderr, "usage: sleep seconds\n");
	return 1;
}
