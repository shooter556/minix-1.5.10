#define __LIBRARY__
#include <unistd.h>

_syscall2(int,dup2,int,old,int,new)
