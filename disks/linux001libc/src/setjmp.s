# jmp_buf: 0 return address, 4 ebx, 8 esp, 12 ebp, 16 esi, 20 edi
.text
.globl _setjmp,_longjmp
_setjmp:
	movl 4(%esp),%edx
	movl (%esp),%eax
	movl %eax,0(%edx)
	movl %ebx,4(%edx)
	movl %esp,8(%edx)
	movl %ebp,12(%edx)
	movl %esi,16(%edx)
	movl %edi,20(%edx)
	xorl %eax,%eax
	ret
_longjmp:
	movl 4(%esp),%edx
	movl 8(%esp),%eax
	testl %eax,%eax
	jne lj_val
	incl %eax
lj_val:
	movl 4(%edx),%ebx
	movl 8(%edx),%esp
	movl 12(%edx),%ebp
	movl 16(%edx),%esi
	movl 20(%edx),%edi
	movl 0(%edx),%ecx
	movl %ecx,(%esp)
	ret
