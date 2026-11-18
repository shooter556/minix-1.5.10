#define __LIBRARY__
#include <unistd.h>
#include <utime.h>

_syscall2(int,utime,const char *,path,struct utimbuf *,times)
