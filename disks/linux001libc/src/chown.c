#define __LIBRARY__
#include <unistd.h>

_syscall3(int,chown,const char *,path,uid_t,uid,gid_t,gid)
