/* Replacement for Minix's <lib.h>: only what the Minix library sources
 * in this tree use, no Minix message passing.
 */
#ifndef _LIB_H
#define _LIB_H

#define _POSIX_SOURCE	1
#define _MINIX		1

#include <sys/types.h>
#include <limits.h>
#include <errno.h>
#include <ansi.h>

#define PUBLIC
#define PRIVATE		static
#define FALSE		0
#define TRUE		1
#define NIL_PTR		((char *) 0)

#endif
