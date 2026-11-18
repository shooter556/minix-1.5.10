#define __LIBRARY__
#include <unistd.h>

_syscall2(int,mkdir,const char *,path,mode_t,mode)
