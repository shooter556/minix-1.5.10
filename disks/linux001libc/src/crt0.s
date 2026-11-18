# At entry: (%esp) = argc, 4(%esp) = argv, 8(%esp) = envp (fs/exec.c).
# Must be linked first: ZMAGIC text starts at address 0.
.text
.globl _start,_environ
_start:
	xorl %ebp,%ebp
	movl 8(%esp),%eax
	movl %eax,_environ
	call _main
	pushl %eax
	call _exit
crt0_hang:
	jmp crt0_hang
.data
_environ:
	.long 0
