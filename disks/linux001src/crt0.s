# crt0.s - minimal C runtime startup for Linux 0.01
#
# Verified stack layout at process entry (see fs/exec.c create_tables()):
#   [esp+0] = argc    (int value)
#   [esp+4] = argv    (char ** VALUE, already a full pointer - load it directly)
#   [esp+8] = envp    (char ** VALUE, already a full pointer - load it directly)
#
# This differs from the classic BSD/DOS-style a.out convention that the
# toolchain's default crt0 assumes (argc followed by an inline argv[] array
# on the stack), which is why that default crt0 computes wrong addresses
# and eventually crashes trying an unrelated syscall convention (int 0x21).
#
# NOTE: avoid numeric local labels (1f/1b/1:) here - the assembler paired
# with this toolchain has already been found not to support that GNU-as
# syntax (see the keyboard.S fix from the 0.10 kernel build).

.text
.globl _start
_start:
    xorl    %ebp, %ebp      # clear frame pointer
    movl    (%esp), %eax    # eax = argc
    movl    4(%esp), %edx   # edx = argv (load the pointer value, not its address)
    movl    8(%esp), %ecx   # ecx = envp (same)

    pushl   %ecx            # cdecl: push args right-to-left
    pushl   %edx
    pushl   %eax
    call    _main
    addl    $12, %esp       # caller cleans up main's 3 args

    movl    %eax, %ebx      # main's return value -> exit status
    movl    $1, %eax        # __NR_exit == 1 (include/unistd.h)
    int     $0x80

crt0_hang:
    jmp     crt0_hang       # should never get here
