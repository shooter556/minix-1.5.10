#define __LIBRARY__
#include <unistd.h>

_syscall3(int,lseek,int,fd,off_t,off,int,whence)
