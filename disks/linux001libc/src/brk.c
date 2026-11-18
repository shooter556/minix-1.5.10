/* The kernel's brk returns the new break, or the old one if it refused. */
#define __LIBRARY__
#include <unistd.h>
#include <errno.h>

static char *curbrk;

static char *sys_brk(char *addr)
{
	char *res;

	__asm__("int $0x80":"=a" (res):"0" (__NR_brk),"b" (addr));
	return res;
}

int brk(void *addr)
{
	curbrk = sys_brk(addr);
	if (curbrk != addr) {
		errno = ENOMEM;
		return -1;
	}
	return 0;
}

void *sbrk(ptrdiff_t incr)
{
	char *old;

	if (!curbrk)
		curbrk = sys_brk(0);
	old = curbrk;
	if (incr && brk(old + incr) < 0)
		return (void *) -1;
	return old;
}
