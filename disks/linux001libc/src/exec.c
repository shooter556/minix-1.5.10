#include <unistd.h>

extern char **environ;

int execl(const char *path, char *arg0, ...)
{
	return execve(path, &arg0, environ);
}

int execle(const char *path, char *arg0, ...)
{
	char **p = &arg0;

	while (*p++)
		;
	return execve(path, &arg0, (char **) *p);
}

int execv(const char *path, char **argv)
{
	return execve(path, argv, environ);
}
