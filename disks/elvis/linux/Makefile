# Elvis 1.2 for Linux 0.01, cross-built on Minix-386 with gcc-1.40 and
# the Linux 0.01 libc in $(LIBC) (disk linux001libc).  Based on
# Makefile.s5: termio (M_SYSV); termcap comes from the libc, which has
# the same termcap.c as elvis.  virecover is left out.

CC	= gcc
LD	= gld
LIBC	= /usr/local/linux
GNULIB	= /usr/local/lib/gcc/gnulib
CFLAGS	= -O -mstring-insns -nostdinc -I$(LIBC)/include -Dlinux -DM_SYSV
CRT0	= $(LIBC)/lib/crt0.o
LIBS	= $(LIBC)/lib/libc.a $(GNULIB)
ROOT	= /linux
BINDIR	= $(ROOT)/usr/bin

OBJS	= blk.o cmd1.o cmd2.o curses.o cut.o ex.o input.o main.o misc.o \
	  modify.o move1.o move2.o move3.o move4.o opts.o redraw.o regexp.o \
	  regsub.o system.o tio.o tmp.o vars.o vcmd.o vi.o recycle.o

all:	elvis ctags ref

elvis:	$(OBJS)
	$(LD) -s -o elvis $(CRT0) $(OBJS) $(LIBS)

ctags:	ctags.o
	$(LD) -s -o ctags $(CRT0) ctags.o $(LIBS)

ref:	ref.o
	$(LD) -s -o ref $(CRT0) ref.o $(LIBS)

.c.o:
	$(CC) $(CFLAGS) -c $<

ctags.o: ctags.c
	$(CC) $(CFLAGS) -DSORT -c ctags.c

cmd1.o:	cmd1.c vi.h
	eval $(CC) $(CFLAGS) -DDATE=\'\"`date`\"\' -c cmd1.c

$(OBJS): vi.h curses.h

install: all
	cp elvis $(BINDIR)/elvis
	cp ctags $(BINDIR)/ctags
	cp ref $(BINDIR)/ref
	rm -f $(BINDIR)/vi $(BINDIR)/ex $(BINDIR)/view
	ln $(BINDIR)/elvis $(BINDIR)/vi
	ln $(BINDIR)/elvis $(BINDIR)/ex
	ln $(BINDIR)/elvis $(BINDIR)/view

clean:
	rm -f *.o elvis ctags ref
