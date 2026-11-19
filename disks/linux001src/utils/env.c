/* env - run a command in a modified environment.
 * env [-i] [name=value...] [command [arg...]]
 * Without a command, prints the environment.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>

extern char **environ;

static char **env;
static int nenv;

static void set(char *nv)
{
	int i, n = strchr(nv, '=') - nv + 1;

	for (i = 0; i < nenv; i++)
		if (strncmp(env[i], nv, n) == 0) {
			env[i] = nv;
			return;
		}
	env[nenv++] = nv;
}

int main(int argc, char **argv)
{
	int i = 1, n;
	char **e;

	for (n = 0, e = environ; e && *e; e++)
		n++;
	if ((env = malloc((n + argc + 1) * sizeof(char *))) == NULL) {
		fprintf(stderr, "env: out of memory\n");
		return 1;
	}
	if (i < argc && (strcmp(argv[i], "-i") == 0 || strcmp(argv[i], "-") == 0))
		i++;
	else
		for (e = environ; e && *e; e++)
			env[nenv++] = *e;
	for (; i < argc && strchr(argv[i], '=') != NULL; i++)
		set(argv[i]);
	env[nenv] = NULL;
	environ = env;
	if (i == argc) {
		for (e = env; *e; e++)
			puts(*e);
		return 0;
	}
	execvp(argv[i], argv + i);
	fprintf(stderr, "env: %s: %s\n", argv[i], strerror(errno));
	return errno == ENOENT ? 127 : 126;
}
