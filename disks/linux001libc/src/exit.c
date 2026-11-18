#include <unistd.h>

void (*__cleanup)();

volatile void exit(int status)
{
	if (__cleanup)
		(*__cleanup)();
	_exit(status);
}
