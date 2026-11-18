# Build test programs for Linux 0.01 against ../src (run make there first).

CC	=gcc
LD	=gld
CFLAGS	=-O -mstring-insns -nostdinc -I../include

hello: hello.o
	$(LD) -s -o hello ../src/crt0.o hello.o ../src/libc.a /usr/local/lib/gcc/gnulib

.c.o:
	$(CC) $(CFLAGS) -c $<

clean:
	rm -f *.o hello
