# GNU fileutils 3.1 for Linux 0.01, cross-built on Minix-386 with gcc-1.40
# and the Linux 0.01 libc in $(LIBC) (disk linux001libc).  Replaces
# configure and the Makefiles in ., lib and src; one make, no recursion.
# Settings are what configure would find with that libc; df, mknod,
# mkfifo and mvdir are left out (0.01 has no statfs, mknod or link of
# directories).

CC	= gcc
LD	= gld
AR	= gar
BISON	= bison -y
LIBC	= /usr/local/linux
GNULIB	= /usr/local/lib/gcc/gnulib
DEFS	= -Dlinux -DDIRENT -DSTDC_HEADERS -DPOSIX -D_POSIX_SOURCE \
	  -DST_BLOCKS_MISSING -DFCHMOD_MISSING -DFTIME_MISSING \
	  -DMKFIFO_MISSING -DFTRUNCATE_MISSING -DMVDIR='"/usr/lib/mvdir"'
CFLAGS	= -O -mstring-insns -nostdinc -I$(LIBC)/include -Ilib $(DEFS)
CRT0	= $(LIBC)/lib/crt0.o
LIBS	= lib/libfu.a $(LIBC)/lib/libc.a $(GNULIB)
ROOT	= /linux
BINDIR	= $(ROOT)/usr/bin

LIBOBJS	= lib/argmatch.o lib/backupfile.o lib/basename.o lib/dirname.o lib/eaccess.o lib/error.o \
	  lib/filemode.o lib/getopt.o lib/getopt1.o lib/getversion.o lib/idcache.o lib/isdir.o \
	  lib/makepath.o lib/modechange.o lib/savedir.o lib/stripslash.o lib/xmalloc.o lib/xstrdup.o \
	  lib/yesno.o lib/fnmatch.o lib/stpcpy.o lib/strdup.o lib/rename.o lib/getdate.o \
	  lib/posixtm.o
PROGS	= src/chgrp src/chown src/chmod src/cp src/dd src/du src/ginstall \
	  src/ln src/dir src/vdir src/ls src/mkdir src/mv src/rm src/rmdir \
	  src/touch

all:	$(PROGS)

lib/libfu.a: $(LIBOBJS)
	rm -f lib/libfu.a
	$(AR) rcs lib/libfu.a $(LIBOBJS)

lib/getdate.c: lib/getdate.y
	cd lib; $(BISON) getdate.y; mv y.tab.c getdate.c

lib/posixtm.c: lib/posixtm.y
	cd lib; $(BISON) posixtm.y; sed -e 's/yy/zz/g' y.tab.c > posixtm.c; rm y.tab.c

lib/argmatch.o:	lib/argmatch.c
	$(CC) $(CFLAGS) -c lib/argmatch.c -o lib/argmatch.o

lib/backupfile.o:	lib/backupfile.c
	$(CC) $(CFLAGS) -c lib/backupfile.c -o lib/backupfile.o

lib/basename.o:	lib/basename.c
	$(CC) $(CFLAGS) -c lib/basename.c -o lib/basename.o

lib/dirname.o:	lib/dirname.c
	$(CC) $(CFLAGS) -c lib/dirname.c -o lib/dirname.o

lib/eaccess.o:	lib/eaccess.c
	$(CC) $(CFLAGS) -c lib/eaccess.c -o lib/eaccess.o

lib/error.o:	lib/error.c
	$(CC) $(CFLAGS) -c lib/error.c -o lib/error.o

lib/filemode.o:	lib/filemode.c
	$(CC) $(CFLAGS) -c lib/filemode.c -o lib/filemode.o

lib/getopt.o:	lib/getopt.c
	$(CC) $(CFLAGS) -c lib/getopt.c -o lib/getopt.o

lib/getopt1.o:	lib/getopt1.c
	$(CC) $(CFLAGS) -c lib/getopt1.c -o lib/getopt1.o

lib/getversion.o:	lib/getversion.c
	$(CC) $(CFLAGS) -c lib/getversion.c -o lib/getversion.o

lib/idcache.o:	lib/idcache.c
	$(CC) $(CFLAGS) -c lib/idcache.c -o lib/idcache.o

lib/isdir.o:	lib/isdir.c
	$(CC) $(CFLAGS) -c lib/isdir.c -o lib/isdir.o

lib/makepath.o:	lib/makepath.c
	$(CC) $(CFLAGS) -c lib/makepath.c -o lib/makepath.o

lib/modechange.o:	lib/modechange.c
	$(CC) $(CFLAGS) -c lib/modechange.c -o lib/modechange.o

lib/savedir.o:	lib/savedir.c
	$(CC) $(CFLAGS) -c lib/savedir.c -o lib/savedir.o

lib/stripslash.o:	lib/stripslash.c
	$(CC) $(CFLAGS) -c lib/stripslash.c -o lib/stripslash.o

lib/xmalloc.o:	lib/xmalloc.c
	$(CC) $(CFLAGS) -c lib/xmalloc.c -o lib/xmalloc.o

lib/xstrdup.o:	lib/xstrdup.c
	$(CC) $(CFLAGS) -c lib/xstrdup.c -o lib/xstrdup.o

lib/yesno.o:	lib/yesno.c
	$(CC) $(CFLAGS) -c lib/yesno.c -o lib/yesno.o

lib/fnmatch.o:	lib/fnmatch.c
	$(CC) $(CFLAGS) -c lib/fnmatch.c -o lib/fnmatch.o

lib/stpcpy.o:	lib/stpcpy.c
	$(CC) $(CFLAGS) -c lib/stpcpy.c -o lib/stpcpy.o

lib/strdup.o:	lib/strdup.c
	$(CC) $(CFLAGS) -c lib/strdup.c -o lib/strdup.o

lib/rename.o:	lib/rename.c
	$(CC) $(CFLAGS) -c lib/rename.c -o lib/rename.o

lib/getdate.o:	lib/getdate.c
	$(CC) $(CFLAGS) -c lib/getdate.c -o lib/getdate.o

lib/posixtm.o:	lib/posixtm.c
	$(CC) $(CFLAGS) -c lib/posixtm.c -o lib/posixtm.o

src/chgrp.o:	src/chgrp.c
	$(CC) $(CFLAGS) -c src/chgrp.c -o src/chgrp.o

src/chown.o:	src/chown.c
	$(CC) $(CFLAGS) -c src/chown.c -o src/chown.o

src/chmod.o:	src/chmod.c
	$(CC) $(CFLAGS) -c src/chmod.c -o src/chmod.o

src/cp.o:	src/cp.c
	$(CC) $(CFLAGS) -c src/cp.c -o src/cp.o

src/cp-aux.o:	src/cp-aux.c
	$(CC) $(CFLAGS) -c src/cp-aux.c -o src/cp-aux.o

src/cp-hash.o:	src/cp-hash.c
	$(CC) $(CFLAGS) -c src/cp-hash.c -o src/cp-hash.o

src/dd.o:	src/dd.c
	$(CC) $(CFLAGS) -c src/dd.c -o src/dd.o

src/du.o:	src/du.c
	$(CC) $(CFLAGS) -c src/du.c -o src/du.o

src/install.o:	src/install.c
	$(CC) $(CFLAGS) -c src/install.c -o src/install.o

src/ln.o:	src/ln.c
	$(CC) $(CFLAGS) -c src/ln.c -o src/ln.o

src/ls.o:	src/ls.c
	$(CC) $(CFLAGS) -c src/ls.c -o src/ls.o

src/mkdir.o:	src/mkdir.c
	$(CC) $(CFLAGS) -c src/mkdir.c -o src/mkdir.o

src/mv.o:	src/mv.c
	$(CC) $(CFLAGS) -c src/mv.c -o src/mv.o

src/rm.o:	src/rm.c
	$(CC) $(CFLAGS) -c src/rm.c -o src/rm.o

src/rmdir.o:	src/rmdir.c
	$(CC) $(CFLAGS) -c src/rmdir.c -o src/rmdir.o

src/touch.o:	src/touch.c
	$(CC) $(CFLAGS) -c src/touch.c -o src/touch.o

src/version.o:	src/version.c
	$(CC) $(CFLAGS) -c src/version.c -o src/version.o

src/dir.o:	src/ls.c
	$(CC) $(CFLAGS) -DMULTI_COL -c src/ls.c -o src/dir.o

src/vdir.o:	src/ls.c
	$(CC) $(CFLAGS) -DLONG_FORMAT -c src/ls.c -o src/vdir.o

src/chgrp:	src/chgrp.o src/version.o lib/libfu.a
	$(LD) -s -o src/chgrp $(CRT0) src/chgrp.o src/version.o $(LIBS)

src/chown:	src/chown.o src/version.o lib/libfu.a
	$(LD) -s -o src/chown $(CRT0) src/chown.o src/version.o $(LIBS)

src/chmod:	src/chmod.o src/version.o lib/libfu.a
	$(LD) -s -o src/chmod $(CRT0) src/chmod.o src/version.o $(LIBS)

src/cp:	src/cp.o src/cp-hash.o src/cp-aux.o src/version.o lib/libfu.a
	$(LD) -s -o src/cp $(CRT0) src/cp.o src/cp-hash.o src/cp-aux.o src/version.o $(LIBS)

src/dd:	src/dd.o src/version.o lib/libfu.a
	$(LD) -s -o src/dd $(CRT0) src/dd.o src/version.o $(LIBS)

src/du:	src/du.o src/version.o lib/libfu.a
	$(LD) -s -o src/du $(CRT0) src/du.o src/version.o $(LIBS)

src/ginstall:	src/install.o src/version.o lib/libfu.a
	$(LD) -s -o src/ginstall $(CRT0) src/install.o src/version.o $(LIBS)

src/ln:	src/ln.o src/version.o lib/libfu.a
	$(LD) -s -o src/ln $(CRT0) src/ln.o src/version.o $(LIBS)

src/dir:	src/dir.o src/version.o lib/libfu.a
	$(LD) -s -o src/dir $(CRT0) src/dir.o src/version.o $(LIBS)

src/vdir:	src/vdir.o src/version.o lib/libfu.a
	$(LD) -s -o src/vdir $(CRT0) src/vdir.o src/version.o $(LIBS)

src/ls:	src/ls.o src/version.o lib/libfu.a
	$(LD) -s -o src/ls $(CRT0) src/ls.o src/version.o $(LIBS)

src/mkdir:	src/mkdir.o src/version.o lib/libfu.a
	$(LD) -s -o src/mkdir $(CRT0) src/mkdir.o src/version.o $(LIBS)

src/mv:	src/mv.o src/version.o lib/libfu.a
	$(LD) -s -o src/mv $(CRT0) src/mv.o src/version.o $(LIBS)

src/rm:	src/rm.o src/version.o lib/libfu.a
	$(LD) -s -o src/rm $(CRT0) src/rm.o src/version.o $(LIBS)

src/rmdir:	src/rmdir.o src/version.o lib/libfu.a
	$(LD) -s -o src/rmdir $(CRT0) src/rmdir.o src/version.o $(LIBS)

src/touch:	src/touch.o src/version.o lib/libfu.a
	$(LD) -s -o src/touch $(CRT0) src/touch.o src/version.o $(LIBS)

install: all
	for p in chgrp chown chmod cp dd du ln dir vdir ls mkdir mv rm rmdir touch; do cp src/$$p $(BINDIR)/$$p; done
	cp src/ginstall $(BINDIR)/install

clean:
	rm -f lib/*.o lib/libfu.a lib/getdate.c lib/posixtm.c src/*.o $(PROGS)
