# Bash 1.05 for Linux 0.01, cross-built on Minix-386 with gcc-1.40 and the
# Linux 0.01 libc in $(LIBC) (disk linux001libc).  Same configuration as
# Linus' /bin/sh: SYSV (termio, no job control), OS "linux".
# newversion.aux and bison run on Minix, so they use the Minix libc.

CC	= gcc
LD	= gld
BISON	= bison -y
LIBC	= /usr/local/linux
GNULIB	= /usr/local/lib/gcc/gnulib

CFLAGS	= -O -mstring-insns -nostdinc -I$(LIBC)/include -I. -Ireadline \
	  -Di386 -Dlinux -DSYSV -DNO_WAIT_H
CFG	= -DMAINTAINER='"bash-maintainers@ai.mit.edu"' \
	  -DPPROMPT='"bash\\$$ "' -DSPROMPT='"bash>"' \
	  -DOS_NAME='"linux"' -DSYSTEM_NAME='"i386"' -DINITIALIZE_SIGLIST
RLFLAGS	= -DVI_MODE
MALLOC_FLAGS = -Ialloc-files -Drcheck -Dbotch=programming_error -DNBPC=1024

OBJECTS	= shell.o y.tab.o general.o make_cmd.o print_cmd.o dispose_cmd.o \
	  execute_cmd.o variables.o builtins.o copy_cmd.o flags.o jobs.o \
	  subst.o glob.o hash.o mailcheck.o test.o trap.o alias.o malloc.o \
	  braces.o unwind_prot.o siglist.o bashline.o ulimit.o version.o
RLOBJS	= readline/readline.o readline/history.o readline/funmap.o \
	  readline/keymaps.o

bash:	.build $(OBJECTS) $(RLOBJS)
	$(LD) -s -o bash $(LIBC)/lib/crt0.o $(OBJECTS) $(RLOBJS) \
	  $(LIBC)/lib/libc.a $(GNULIB)

.c.o:
	$(CC) $(CFLAGS) -c $*.c

.build:	newversion.aux
	if ./newversion.aux -build; then mv newversion.h version.h; fi

version.h: newversion.aux
	if ./newversion.aux -build; then mv newversion.h version.h; fi

newversion.aux: newversion.c
	gcc -Dfloat=double newversion.c -lm
	mv a.out newversion.aux

y.tab.c: parse.y shell.h
	$(BISON) -d parse.y

y.tab.h: y.tab.c

shell.o: shell.c shell.h flags.h
	$(CC) $(CFG) $(CFLAGS) -c shell.c

variables.o: variables.c variables.h flags.h
	$(CC) $(CFLAGS) -DHOSTTYPE='"i386"' -c variables.c

braces.o: braces.c
	$(CC) $(CFLAGS) -DSHELL -c braces.c

malloc.o: alloc-files/malloc.c
	$(CC) $(CFLAGS) $(MALLOC_FLAGS) -c alloc-files/malloc.c

version.o: version.c version.h .build
print_cmd.o execute_cmd.o: y.tab.h

readline/readline.o: readline/readline.c readline/vi_mode.c readline/readline.h
	$(CC) $(CFLAGS) $(RLFLAGS) -c readline/readline.c -o readline/readline.o

readline/history.o: readline/history.c readline/history.h
	$(CC) $(CFLAGS) $(RLFLAGS) -c readline/history.c -o readline/history.o

readline/funmap.o: readline/funmap.c readline/readline.h
	$(CC) $(CFLAGS) $(RLFLAGS) -c readline/funmap.c -o readline/funmap.o

readline/keymaps.o: readline/keymaps.c readline/emacs_keymap.c \
		    readline/vi_keymap.c
	$(CC) $(CFLAGS) $(RLFLAGS) -c readline/keymaps.c -o readline/keymaps.o

clean:
	rm -f *.o readline/*.o y.tab.* bash newversion.aux
