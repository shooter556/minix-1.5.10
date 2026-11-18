#define __LIBRARY__
#include <unistd.h>

_syscall3(pid_t,waitpid,pid_t,pid,int *,status,int,options)
