#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <setjmp.h>
#include <dirent.h>
#include <sys/wait.h>

static jmp_buf jb;
static int got;

static void onalrm(int sig)
{
	got = sig;
}

int main(int argc, char **argv)
{
	DIR *d;
	struct dirent *e;
	char *p;
	int pid, st, n;

	printf("argc=%d argv[0]=%s HOME=%s\n", argc, argv[0],
		getenv("HOME") ? getenv("HOME") : "(none)");

	p = malloc(10000);
	strcpy(p, "malloc ok");
	printf("%s at %x\n", p, (int) p);
	free(p);

	if ((d = opendir("/")) == NULL)
		perror("opendir");
	else {
		while ((e = readdir(d)) != NULL)
			printf("%s ", e->d_name);
		printf("\n");
		closedir(d);
	}

	if ((pid = fork()) == 0) {
		execl("/bin/sh", "sh", "-c", "echo child exec ok", (char *) 0);
		perror("execl");
		_exit(99);
	}
	wait(&st);
	printf("child %d status %x\n", pid, st);

	signal(SIGALRM, onalrm);
	alarm(1);
	pause();
	printf("signal %d caught\n", got);

	if ((n = setjmp(jb)) == 0)
		longjmp(jb, 42);
	printf("longjmp returned %d\n", n);

	fprintf(stderr, "stderr ok, isatty(0)=%d\n", isatty(0));
	return 0;
}
