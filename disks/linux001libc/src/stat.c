#define __LIBRARY__
#include <unistd.h>
#include <sys/stat.h>

_syscall2(int,stat,const char *,path,struct stat *,buf)
