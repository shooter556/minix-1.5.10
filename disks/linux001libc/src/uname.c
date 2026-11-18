#define __LIBRARY__
#include <unistd.h>
#include <sys/utsname.h>

_syscall1(int,uname,struct utsname *,name)
