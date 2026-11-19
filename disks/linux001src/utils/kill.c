/* kill - send a signal.  kill [-signal] pid...   kill -l
 * The signal is a number or a name (with or without SIG).  0.01's
 * sys_kill always returns 0, so an unknown pid is not reported.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <signal.h>

static char *names[] = {
	"0", "HUP", "INT", "QUIT", "ILL", "TRAP", "ABRT", "UNUSED", "FPE",
	"KILL", "USR1", "SEGV", "USR2", "PIPE", "ALRM", "TERM", "STKFLT",
	"CHLD", "CONT", "STOP", "TSTP", "TTIN", "TTOU", NULL
};

static int number(char *s, long *v)
{
	char *p;

	for (p = s; *p; p++)
		if (!isdigit(*p))
			return -1;
	if (p == s)
		return -1;
	*v = atol(s);
	return 0;
}

int main(int argc, char **argv)
{
	int i, sig = SIGTERM, status = 0;
	long v;
	char *s;

	if (argc == 2 && strcmp(argv[1], "-l") == 0) {
		for (i = 1; names[i]; i++)
			printf("%s%c", names[i], i % 8 == 0 ? '\n' : ' ');
		putchar('\n');
		return 0;
	}
	i = 1;
	if (argc > 1 && argv[1][0] == '-') {
		s = argv[1] + 1;
		if (number(s, &v) == 0)
			sig = v < NSIG ? v : -1;
		else {
			if (strncmp(s, "SIG", 3) == 0)
				s += 3;
			for (sig = 1; names[sig]; sig++)
				if (strcmp(s, names[sig]) == 0)
					break;
			if (names[sig] == NULL)
				sig = -1;
		}
		if (sig < 0) {
			fprintf(stderr, "kill: bad signal %s\n", argv[1]);
			return 1;
		}
		i = 2;
	}
	if (i == argc)
		goto usage;
	for (; i < argc; i++) {
		if (number(argv[i], &v) < 0)
			goto usage;
		if (kill((int)v, sig) < 0) {
			fprintf(stderr, "kill: %s: %s\n", argv[i], strerror(errno));
			status = 1;
		}
	}
	return status;
usage:
	fprintf(stderr, "usage: kill [-signal] pid...\n       kill -l\n");
	return 1;
}
