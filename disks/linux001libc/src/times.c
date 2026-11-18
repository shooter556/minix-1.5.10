#define __LIBRARY__
#include <unistd.h>
#include <sys/times.h>

_syscall1(time_t,times,struct tms *,buf)
