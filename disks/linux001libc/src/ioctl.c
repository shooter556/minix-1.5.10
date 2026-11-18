#define __LIBRARY__
#include <unistd.h>
#include <stdarg.h>

int ioctl(int fd, int cmd, ...)
{
	register int res;
	va_list arg;

	va_start(arg,cmd);
	__asm__("int $0x80"
		:"=a" (res)
		:"0" (__NR_ioctl),"b" (fd),"c" (cmd),
		"d" (va_arg(arg,int)));
	va_end(arg);
	if (res>=0)
		return res;
	errno = -res;
	return -1;
}
