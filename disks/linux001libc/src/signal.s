# void (*signal(int sig, void (*fn)(int)))(int)
# The kernel calls the handler with ___sig_restore as its return address;
# that pops signr, then the saved eax/ecx/edx/eflags, and returns to the
# interrupted eip.  (cc1 1.40 aborts on the inline-asm C version.)
.text
.globl _signal,___sig_restore
_signal:
	pushl %ebx
	movl $48,%eax
	movl 8(%esp),%ebx
	movl 12(%esp),%ecx
	movl $___sig_restore,%edx
	int $0x80
	popl %ebx
	cmpl $-1,%eax
	jne sig_ok
	movl $22,_errno
sig_ok:
	ret
___sig_restore:
	addl $4,%esp
	popl %eax
	popl %ecx
	popl %edx
	popfl
	ret
