# libc for Linux 0.01, built on Minix-386 with gcc-1.40.
# Minix 1.5.10 library sources (stdio, malloc, strings, dirs, ...) on top of
# int $0x80 system call stubs; string.c/ctype.c/errno.c are Linus' lib/.

CC	=gcc
AR	=gar
CFLAGS	=-O -mstring-insns -nostdinc -I../include
PREFIX	=/usr/local/linux

OBJS	=abort.o abs.o access.o alarm.o assert.o atoi.o atol.o bcmp.o \
	bcopy.o brk.o bsearch.o bzero.o chdir.o chmod.o chown.o chroot.o \
	cleanup.o closedir.o close.o creat.o crypt.o ctermid.o ctime.o \
	ctype.o cuserid.o difftime.o doprintf.o dup2.o dup.o errno.o \
	execlp.o exec.o execve.o _exit.o exit.o fclose.o fcntl.o \
	fdopen.o fflush.o ffs.o fgetc.o fgets.o fopen.o fork.o \
	fpathconf.o fprintf.o fputc.o fputs.o fread.o freopen.o fseek.o \
	fstat.o ftell.o fwrite.o getcwd.o getdents.o getegid.o getenv.o \
	geteuid.o getgid.o getgrent.o getlogin.o getopt.o getpass.o \
	getpgrp.o getpid.o getppid.o getpwent.o gets.o getuid.o index.o \
	ioctl.o isatty.o itoa.o kill.o link.o lrand.o lsearch.o lseek.o \
	malloc.o memccpy.o mkdir.o mknod.o mktemp.o nice.o opendir.o \
	open.o pathconf.o pause.o perror.o pipe.o popen.o printdat.o \
	putenv.o puts.o qsort.o rand.o readdir.o read.o rename.o \
	rewinddir.o rindex.o rmdir.o scanf.o seekdir.o setbuf.o setgid.o \
	setjmp.o setpgid.o setsid.o setuid.o signal.o sleep.o \
	sprintf.o stat.o stderr.o stime.o strcoll.o strerror.o string.o \
	strtol.o strtoul.o strxfrm.o swab.o sync.o sysconf.o system.o \
	telldir.o termcap.o termios.o time.o times.o tmpnam.o ttyname.o \
	ulimit.o umask.o uname.o ungetc.o unlink.o utime.o wait.o waitpid.o \
	write.o

all: libc.a crt0.o

libc.a: $(OBJS)
	rm -f libc.a
	$(AR) rcs libc.a $(OBJS)

.c.o:
	$(CC) $(CFLAGS) -c $<

.s.o:
	$(CC) -c $<

install: all
	-mkdir $(PREFIX)/lib
	cp libc.a crt0.o $(PREFIX)/lib

clean:
	rm -f *.o libc.a
