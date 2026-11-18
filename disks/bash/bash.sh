#!/bin/sh

echo "==== Copy source and patch, then extract."
cp bash105.tar.Z /usr/tmp
cp bashdiff.tar.Z /usr/tmp
cd /usr/tmp
16bcompress -d bash105.tar.Z
16bcompress -d bashdiff.tar.Z
rm *.Z
tar xf bash105.tar
tar xf bashdiff.tar
rm *.tar
cd bash-1.05

echo "==== Apply the patches."
patch < ../bashdiff/bash-m.diff
cd readline
patch < ../../bashdiff/readline.cdiff
cd ..
cp ../bashdiff/Makefile-minix ./Makefile

echo "==== Apply other changes."
sed '/#include <memory.h>/d' glob.c > glob.c.tmp
mv glob.c.tmp glob.c
sed '/#include <sys\/errno.h>/s/sys\///g' ulimit.c > ulimit.c.tmp
mv ulimit.c.tmp ulimit.c
sed 's/\[/test/g; s/\ \]//g' readline/Makefile > readline/Makefile.tmp
mv readline/Makefile.tmp readline/Makefile
sed 's/^.*gcc2minix.*bash.*$/	mv a\.out bash/; s/^.*gcc2minix.*newversion.*$/		mv a\.out newversion\.aux/' Makefile > Makefile.tmp
mv Makefile.tmp Makefile
sed 's/^CFG_FLAGS.*/CFG_FLAGS = \$\(SIGLIST_FLAG\)/g' Makefile > Makefile.tmp
mv Makefile.tmp Makefile
cat > /usr/tmp/shell_patch << 'EOF'
#ifndef OS_NAME
#define OS_NAME "MINIX"
#endif
#ifndef SYSTEM_NAME
#define SYSTEM_NAME "i386"
#endif
EOF
cat /usr/tmp/shell_patch shell.h > /usr/tmp/shell.h.new
mv /usr/tmp/shell.h.new ./shell.h
rm /usr/tmp/shell_patch

echo "==== Compile."
chmem =200000 /usr/local/bin/bison
chmem =300000 /usr/local/bin/make
sh -c "PATH=/usr/local/bin$PATH;export PATH;make"

echo "==== Install."
cp bash /usr/local/bin

echo "==== Clean up."
cd /usr/tmp
rm -rf bash*

echo "==== Initial setting."
test -d /root || mkdir /root
sed '/^root.*/s/\/\:$/\/root\:\/usr\/local\/bin\/bash/g' /etc/passwd > /usr/tmp/passwd.new
mv /usr/tmp/passwd.new /etc/passwd
cat > /root/.inputrc << 'EOF'
set meta-flag on
set input-meta on
set convert-meta off
set output-meta on
"\e[A": previous-history
"\e[B": next-history
"\e[C": forward-char
"\e[D": backward-char
"\e[H": beginning-of-line
"\e[Y": end-of-line
DEL: delete-char
EOF
cat > /root/.profile << 'EOF'
PATH=/usr/local/bin:/bin:/usr/bin:/local/bin
PS1='[\u @ \w] \$ '
export PATH PS1
stty int 
alias ll='ls -la'
alias clear='clr'
EOF
