#!/bin/sh

cp /user/bison.tar.Z /usr/tmp
cd /usr/tmp
16bcompress -d bison.tar.Z
rm bison.tar.Z
tar xf bison.tar
rm bison.tar
echo "==== Compiling bison"
cd bison
PATH=/usr/local/bin$PATH
export PATH
make CC=gcc
echo "==== Installing bison"
cp bison /usr/local/bin
mkdir /usr/lib/bison
cp bison.simple /usr/lib/bison
cp bison.hairy /usr/lib/bison
cd ..
rm -rf bison
