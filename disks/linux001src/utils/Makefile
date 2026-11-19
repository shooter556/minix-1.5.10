# Small utilities for Linux 0.01, cross-built on Minix-386 with gcc-1.40
# and the Linux 0.01 libc in $(LIBC) (disk linux001libc).
# make; make install   (Linux root fs mounted on /linux)

CC	= gcc
LD	= gld
LIBC	= /usr/local/linux
GNULIB	= /usr/local/lib/gcc/gnulib
CFLAGS	= -O -mstring-insns -nostdinc -I$(LIBC)/include
CRT0	= $(LIBC)/lib/crt0.o
LIBS	= $(LIBC)/lib/libc.a $(GNULIB)
ROOT	= /linux
BINDIR	= $(ROOT)/usr/bin

PROGS	= basename cat cmp cut date dirname ed env grep head \
	  kill od sleep sort sync tail tee tr uniq update \
	  wc

all:	$(PROGS)

.c.o:
	$(CC) $(CFLAGS) -c $<

basename:	basename.o
	$(LD) -s -o basename $(CRT0) basename.o $(LIBS)

cat:	cat.o
	$(LD) -s -o cat $(CRT0) cat.o $(LIBS)

cmp:	cmp.o
	$(LD) -s -o cmp $(CRT0) cmp.o $(LIBS)

cut:	cut.o
	$(LD) -s -o cut $(CRT0) cut.o $(LIBS)

date:	date.o
	$(LD) -s -o date $(CRT0) date.o $(LIBS)

dirname:	dirname.o
	$(LD) -s -o dirname $(CRT0) dirname.o $(LIBS)

ed:	ed.o
	$(LD) -s -o ed $(CRT0) ed.o $(LIBS)

env:	env.o
	$(LD) -s -o env $(CRT0) env.o $(LIBS)

grep:	grep.o
	$(LD) -s -o grep $(CRT0) grep.o $(LIBS)

head:	head.o
	$(LD) -s -o head $(CRT0) head.o $(LIBS)

kill:	kill.o
	$(LD) -s -o kill $(CRT0) kill.o $(LIBS)

od:	od.o
	$(LD) -s -o od $(CRT0) od.o $(LIBS)

sleep:	sleep.o
	$(LD) -s -o sleep $(CRT0) sleep.o $(LIBS)

sort:	sort.o
	$(LD) -s -o sort $(CRT0) sort.o $(LIBS)

sync:	sync.o
	$(LD) -s -o sync $(CRT0) sync.o $(LIBS)

tail:	tail.o
	$(LD) -s -o tail $(CRT0) tail.o $(LIBS)

tee:	tee.o
	$(LD) -s -o tee $(CRT0) tee.o $(LIBS)

tr:	tr.o
	$(LD) -s -o tr $(CRT0) tr.o $(LIBS)

uniq:	uniq.o
	$(LD) -s -o uniq $(CRT0) uniq.o $(LIBS)

update:	update.o
	$(LD) -s -o update $(CRT0) update.o $(LIBS)

wc:	wc.o
	$(LD) -s -o wc $(CRT0) wc.o $(LIBS)

install: all
	cp update $(ROOT)/bin/update
	for p in $(PROGS); do test $$p = update || cp $$p $(BINDIR)/$$p; done

clean:
	rm -f *.o $(PROGS)
