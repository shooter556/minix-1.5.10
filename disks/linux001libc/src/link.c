#define __LIBRARY__
#include <unistd.h>

_syscall2(int,link,const char *,old,const char *,new)
