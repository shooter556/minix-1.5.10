/* update - sync the disks every 30 seconds.
 *
 * Reconstructed from Linus' 0.01 /bin/update (not stripped): it links
 * /linux/usr/local/lib/crt0.o update.o alarm.o chdir.o close.o exit.o
 * pause.o signal.o sync.o _exit.o sig_restore.o, compiled with -O.
 * init (init/main.c) forks it before starting /bin/sh.
 */
#include <signal.h>
#include <unistd.h>

void sigalrm(int sig)
{
	signal(SIGALRM, sigalrm);	/* 0.01 resets the handler on delivery */
	alarm(30);
	sync();
}

int main(void)
{
	int i;

	signal(SIGTERM, SIG_IGN);
	signal(SIGINT, SIG_IGN);
	for (i = 0; i < 20; i++)
		close(i);
	chdir("/");
	sigalrm(SIGALRM);
	for (;;)
		pause();
}
