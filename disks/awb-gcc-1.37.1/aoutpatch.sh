#!/bin/sh

echo "==== Extracting gnutoo."
cp /user/gnutoo.tar /usr/oz
cd /usr/oz
tar xf gnutoo.tar
rm gnutootar
cd gnutoo
cp exec.cdiff /usr/src/mm
cp chmem.cdiff /usr/src/commands
cp file.cdiff /usr/src/commands

echo "==== Patching."
cd /usr/src/mm
patch < exec.cdiff
cd /usr/src/commands
patch < chmem.cdiff
patch < file.cdiff

echo "=== Compiling mm."
cd /usr/src/mm
rm *.o
sed 's/32BITS/32BITS -DGNU_AOUT_TOO/g' makefile > makefile.t
mv makefile.t makefile
cd /local/bin
ln bcc cc
cd /usr/src/mm
PATH=/local/bin:$PATH
export PATH
make

echo "==== Compiling chmem and file."
cd /usr/src/commands
rm *.o
sed 's/POSIX_SOURCE/POSIX_SOURCE -DGNU_AOUT_TOO/g' Makefile.bcc > Makefile.bcc.t
mv Makefile.bcc.t Makefile.bcc
make -f Makefile.bcc f=chmem
make -f Makefile.bcc f=file
mv bin/chmem /usr/bin
mv bin/file /usr/bin

getlf "==== Now insert shoelace floppy to slot 0."
mount /dev/at0 /user_shoe
cp /etc/system/mm /user_shoe/etc/system
sync
echo "==== Check mm file is definitely copied to shoelace boot disk."
ls -l /etc/system/mm
ls -l /user_shoe/etc/system/mm
cd
umount /dev/at0
echo "==== All done. Reboot the computer."
