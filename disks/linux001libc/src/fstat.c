#define __LIBRARY__
#include <unistd.h>
#include <sys/stat.h>

_syscall2(int,fstat,int,fd,struct stat *,buf)
