#!/bin/sh

if test ! $# -eq 2; then
    echo
    echo "    Please specify root and /usr device partition."
    echo "    Usage: ./stage1.sh <root_dev> <usr_dev>"
    echo "    E.g. ./stage1.sh hd1 hd2"
    echo
    exit 1
else
    ROOT_DEV=$1
    USR_DEV=$2
fi

echo "==== Copying original packages."
#/etc/mount /dev/at0 /user
mkdir /usr/oz
cp /user/* /usr/oz
#/etc/umount /dev/at0

echo "==== Decompressing files."
cd /usr/oz
compress -d bcc.tar.Z
compress -d bccbin16.tar.Z
compress -d bccbin32.tar.Z
compress -d bcclib.tar.Z
compress -d mx386_1.1.01.Z
compress -d mx386_1.1.t.Z
compress -d shl-1.0a.t.Z
compress -d bin32.tar.Z
rm -f *.Z

echo "==== Unpackaging necessary compilers and libraries."
cd /usr/oz
mkdir bcc
mv bcc*.tar bcc
cd bcc
tar xf bcc.tar
tar xf bccbin16.tar
tar xf bccbin32.tar
tar xf bcclib.tar
rm -f bcc*.tar

echo "==== Unpackaging minix-386 patches."
cd /usr/oz
cd /usr/oz
tar xf mx386_1.1.t
mv mx386_1.1 mx386
rm -f mx386_1.1.t

echo "==== Patching kernel source."
cd /usr/oz
unshar < mx386_1.1.01
rm mx386_1.1.01
mv klib386.x* /usr/oz/mx386/kernel
cd /usr/oz/mx386/kernel
patch klib386.x klib386.x.cdif

echo "==== Copying necessary binaries."
mkdir /local
cd /usr/oz/bcc
cpdir -ms bccbin16 /local/bin
cpdir -ms bccbin32 /local/bin3

echo "==== Copying necessary metadata."
cd /usr/oz/mx386
cpdir -ms bin0 /local/bin
cpdir -ms bin3 /local/bin3
cpdir -ms fs /usr/src/fs
cpdir -ms kernel /usr/src/kernel
cpdir -ms mm /usr/src/mm
cpdir -ms tools /usr/src/tools

echo "==== Patching other sources."
cd /usr/oz/bcc/lib/fix1.5.10
cp include.cdif /usr/include
cp ansi.cdif /usr/src/lib/ansi
cp other.cdif /usr/src/lib/other
cp posix.cdif /usr/src/lib/posix
cd /usr/include
patch < include.cdif
cd /usr/src/lib/ansi
patch < ansi.cdif
cd /usr/src/lib/other
patch < other.cdif
cd /usr/src/lib/posix
patch < posix.cdif
cd /usr/src/tools
patch < tools.cdif

echo "==== Patching library sources."
cd /usr/oz/bcc/lib
cpdir -ms bcc /usr/src/lib/bcc

echo "==== Making new make and switch to new make."
cd /usr/src/commands/make
rm -f *.s *.o
sed 's/-DMINIXPC//g' Makefile > Makefile.t
mv Makefile.t Makefile
make
cd /usr/bin
mv make make_s
cd /usr/src/commands/make
mv make /usr/bin

echo "==== Switching to new ENV."
PATH=/local/bin:$PATH
export PATH
cd /usr/bin
mv cc cc_old
cd /local/bin
ln bcc cc

echo "==== Cleaning up sources before compiling."
cd /usr/src/lib/ansi
rm -f *.s
cd ../posix
rm -f *.s
cd ../ibm
rm -f *.s
cd ../other
rm -f *.s
cd ../string
rm -f *.s

echo "==== Compiling 16-bit libraries."
cd /usr/src/lib/bcc
sh makelib 86 > /dev/null 2>&1

echo "==== Installing 16-bit libraries."
cd /usr
mkdir local
cd local
mkdir lib
cd lib
mkdir i86 i386
cd /usr/src/lib/bcc/i86
cp * /usr/local/lib/i86

echo "==== Linking necessary libraries."
cd /usr/src/lib/bcc/86
ar r /usr/src/kernel/longlib.a laddl.o lcmpl.o ldecl.o lorl.o lsll.o lsrul.o lsrl.o
cd /usr/src/kernel
ar t longlib.a

echo "==== Cleaning up 16-bit compiling env."
cd /usr/src/lib/bcc
sh makelib 86 clean

echo "==== Compiling 32-bit libraries."
sh makelib 386 > /dev/null 2>&1

echo "==== Installing 32-bit libraries."
cd /usr/src/lib/bcc/i386
cp * /usr/local/lib/i386
cd ..

echo "==== Cleaning up 32-bit compiling env."
sh makelib 386 clean

echo "==== Compiling and installing mm module."
cd /etc
mkdir system
cd /usr/src/mm
rm -f *.s *.o
sed 's/\ \ \ \ \#/\#/g' makefile.cpp > makefile.cpp.t
mv makefile.cpp.t makefile.cpp
/usr/lib/cpp -P -DINTEL_32BITS makefile.cpp > makefile
make > /dev/null 2>&1

echo "==== Compiling and installing fs module."
cd /usr/src/fs
rm -f *.s *.o
sed 's/\ \ \ \ \#/\#/g' makefile.cpp > makefile.cpp.t
mv makefile.cpp.t makefile.cpp
/usr/lib/cpp -P -DINTEL_32BITS makefile.cpp > makefile
make > /dev/null 2>&1

echo "==== Compiling and installing kernel module."
cd /usr/src/kernel
rm -f *.s *.o
sed 's/\#\ M.*//g; s/\#\ C.*//g; s/\#\ T.*//g; s/\#\ R.*//g; s/\#\ W.*//g; s/\#\ \-.*//g' \
    makefile.cpp > makefile.cpp.t
mv makefile.cpp.t makefile.cpp
sh config 386
/usr/lib/cpp -P -DINTEL_32BITS makefile.cpp > makefile
make > /dev/null 2>&1

echo "==== Compiling and installing init module."
cd /usr/src/tools
cc -3 -c -D_POSIX_SOURCE -D_MINIX init.c
ld -3 -o /etc/system/init /usr/local/lib/i386/head.o init.o /usr/local/lib/i386/libc.a

echo "==== Reverting back the old compiling env to get ready to compile shoelace."
cd /usr/bin
mv cc_old cc
mv make make_o
mv make_s make
PATH=/usr/bin:/bin
export PATH

echo "==== Decompressing shoelace."
cd /usr/oz
mkdir shoelace
mv shl-1.0a.t shoelace
cd shoelace
tar xf shl-1.0a.t
rm -f shl-1.0a.t

echo "==== Compiling shoelace."
cd /usr/oz/shoelace
sed 's/\<varargs\.h\>/\"varargs\.h\"/g' shoe.c > shoe.c.t
mv shoe.c.t shoe.c
make -f makefile.min > /dev/null 2>&1

echo "==== Installing shoelace."
SHOEMOUNT="/user_shoe"
export SHOEMOUNT
mkdir $SHOEMOUNT
getlf "Insert an empty 1.2MB floppy to 0 slot and press enter."
mkfs /dev/at0 1200
/etc/mount /dev/at0 $SHOEMOUNT
cd $SHOEMOUNT
mkdir usr
mkdir bin
cd /
cpdir -ms dev $SHOEMOUNT/dev
cpdir -ms etc $SHOEMOUNT/etc
cd $SHOEMOUNT/etc
rm mount umount update
sed '/\/etc\/mount \/dev\/'$USR_DEV' \//s/^/#/' rc > rc.t
mv rc.t rc
cd /usr/oz/shoelace
./laceup /dev/at0 5.25dshd
cp /usr/oz/shoelace/shoelace $SHOEMOUNT/shoelace
cp /usr/oz/shoelace/config $SHOEMOUNT/etc/config
cp /usr/oz/shoelace/bootlace $SHOEMOUNT/etc/bootlace
cp /usr/oz/shoelace/disktab $SHOEMOUNT/etc/disktab
cp /usr/oz/shoelace/laceup $SHOEMOUNT/etc/laceup
cd $SHOEMOUNT/etc
sed 's/^run.*/\#run\ \/etc\/system\/db/g; s/^setdev.*/setdev\ rootdev\ \/dev\/at0/g' config > config.t
mv config.t config

echo "==== Compiling other 32bit tools."
cd /usr/bin
mv cc cc_old
mv make make_s
mv make_o make
PATH=/local/bin:$PATH
export PATH
cd /usr/oz
mkdir fl_img
cd fl_img
mkdir bin
mkdir etc
cd /usr/src/commands/sh
rm -f *.s *.o
cc -3 -D_POSIX_SOURCE -o /usr/oz/fl_img/bin/sh *.c
cd /usr/src/commands
cc -3 -D_POSIX_SOURCE -D_MINIX -o /usr/oz/fl_img/bin/login login.c
cc -3 -D_POSIX_SOURCE -D_MINIX -o /usr/oz/fl_img/etc/update update.c
cc -3 -D_POSIX_SOURCE -D_MINIX -o /usr/oz/fl_img/etc/mount mount.c
cc -3 -D_POSIX_SOURCE -D_MINIX -o /usr/oz/fl_img/etc/umount umount.c
cc -3 -D_POSIX_SOURCE -D_MINIX -o /usr/oz/fl_img/bin/cat cat.c
cc -3 -D_POSIX_SOURCE -D_MINIX -o /usr/oz/fl_img/bin/ls ls.c
cc -3 -D_POSIX_SOURCE -D_MINIX -o /usr/oz/fl_img/bin/cp cp.c
cc -3 -D_POSIX_SOURCE -D_MINIX -o /usr/oz/fl_img/bin/mv mv.c
cd /usr/src/commands/ibm
cc -3 -D_POSIX_SOURCE -D_MINIX -o /usr/oz/fl_img/bin/readclock readclock.c

echo "==== Copy tools to floppy disk."
cd /usr/oz/fl_img
cpdir -ms bin $SHOEMOUNT/bin
cpdir -ms etc $SHOEMOUNT/etc
cd

sync

echo "==== Compiling 32bit tool binaries."
cd /usr/oz
tar xf bin32.tar
rm -f bin32.tar
/tmp/bin32.sh | tee debug.log 2>&1

echo "==== Installing 32bit boot binaries."
mkdir /etc/system3
cd /etc/system
mv kernel fs mm init /etc/system3

echo "==== Moving necessary tools."
cd /etc
mv mount umount update /bin

echo "==== Adjust sheolace for the final stage."
cd $SHOEMOUNT

cat > switch16.sh << 'EOF'
#!/bin/sh

/local/bin/bin0
/bin3/mv /usr/bin /usr/bin3
/bin3/mv /usr/bin0 /usr/bin
/bin3/sync
/bin3/echo "Reboot and use shoelace boot disk to boot the system."
EOF
chmod +x switch16.sh

cat > switch32.sh << 'EOF'
#!/bin/sh

/local/bin/bin3
/bin0/mv /usr/bin /usr/bin0
/bin0/mv /usr/bin3 /usr/bin
/bin0/sync
/bin0/echo "Reboot and use minix boot disk to boot the system."
EOF
chmod +x switch32.sh

cd $SHOEMOUNT
cd etc
sed '/setdev rootdev \/dev\/at0/s/at0/'$ROOT_DEV'/' config > config.t
mv config.t config
cd /etc
sed '/\/etc\/mount/s/\/etc/\/bin/; /\/etc\/update/s/\/etc/\/bin/' rc > rc.t
mv rc.t rc
sync
echo "==== Switch to 32-bit system."
/local/bin/bin3
/bin0/mv /usr/bin /usr/bin0
/bin0/mv /usr/bin3 /usr/bin
/bin0/sync
/bin0/echo
/bin0/echo "All done. Reboot your pc. Boot by shoelace floppy."
