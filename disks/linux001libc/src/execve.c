#define __LIBRARY__
#include <unistd.h>

_syscall3(int,execve,const char *,path,char **,argv,char **,envp)
