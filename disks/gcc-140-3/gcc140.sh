#!/usr/local/bin/bash
# Build gcc-1.40 with Linus' -mstring-insns on Minix-386, using awb's gcc-1.37.1.
# Source must already be extracted (and may already be patched) in $SRC.
# Run from the floppy:  bash gcc140.sh <step>

SRC=/usr/gccsrc/gcc-1.40
FD=`pwd`
PATH=/usr/local/bin:/bin:/usr/bin
export PATH

usage() {
  echo "usage: bash gcc140.sh <step>"
  echo "  config   copy minix/* into the source tree, make config links"
  echo "  build1   make with gcc-1.37.1"
  echo "  build2   make stage1, rebuild with stage1 (-O -mstring-insns)"
  echo "  build3   make stage2, rebuild with stage2, compare with stage2"
  echo "  test     check that -mstring-insns emits rep/movsl"
  echo "  install  install gcc, cc1, cpp (old ones kept as *-1.37.1)"
  echo "  all      config build1 build2 build3 test"
}

# GNU make 3.57 keeps growing its heap; once it is full, exec fails with
# "Arg list too long" (sbrk failure in execve). A fresh make continues fine.
mk() {
  for i in 1 2 3 4 5; do
    make "$@" && return 0
    echo "==== make failed (try $i), retrying with a fresh make."
  done
  exit 1
}

config() {
  echo "==== Config."
  for f in tm-i386gas.h tm-i386.h i386.md; do
    cmp -s $FD/minix/$f config/$f || cp $FD/minix/$f config/$f
  done
  cmp -s $FD/minix/Makefile Makefile || cp $FD/minix/Makefile Makefile
  rm -f config.h tm.h md aux-output.c
  ln config/xm-i386v.h config.h
  ln config/tm-i386gas.h tm.h
  ln config/i386.md md
  ln config/out-i386.c aux-output.c
  test -f config.status || cp /dev/null config.status
  test -f gnulib || cp /usr/local/lib/gcc/gnulib gnulib
}

build1() {
  echo "==== Build with gcc-1.37.1."
  mk
}

build2() {
  echo "==== Build with stage1."
  # The 1.37.1-built cc1 crashes (signal 11) on expr.c with only +900000.
  test -d stage1 || { mk stage1; chmem +300000 stage1/cc1; }
  mk CC="stage1/gcc -Bstage1/" CFLAGS="-O -mstring-insns"
}

build3() {
  echo "==== Build with stage2."
  test -d stage2 || mk stage2
  mk CC="stage2/gcc -Bstage2/" CFLAGS="-O -mstring-insns"
  echo "==== Compare stage2 and stage3."
  bad=0
  for f in *.o; do
    cmp -s $f stage2/$f || { echo "differs: $f"; bad=1; }
  done
  test $bad = 0 && echo "stage2 and stage3 are identical"
}

test_mstring() {
  echo "==== Test -mstring-insns."
  cat > /usr/tmp/t.c << 'EOF'
struct s { int a[10]; } x, y;
f() { x = y; }
EOF
  ./gcc -B./ -O -mstring-insns -S -o /usr/tmp/t.s /usr/tmp/t.c || exit 1
  if grep movsl /usr/tmp/t.s > /dev/null; then
    echo "OK: -mstring-insns emits rep/movsl"
  else
    echo "FAILED: no movsl in /usr/tmp/t.s"
  fi
  rm -f /usr/tmp/t.c /usr/tmp/t.s
}

install_gcc() {
  echo "==== Install."
  for p in /usr/local/bin/gcc /usr/local/lib/gcc/gcc-cc1 /usr/local/lib/gcc/gcc-cpp; do
    test -f $p-1.37.1 || cp $p $p-1.37.1
  done
  cp gcc /usr/local/bin/gcc
  # More than this and cc1 no longer fits in 4 MB under a nested make
  # ("cannot exec gcc-cc1: No more processes").
  chmem =965536 cc1
  cp cc1 /usr/local/lib/gcc/gcc-cc1
  cp cpp /usr/local/lib/gcc/gcc-cpp
}

test -n "$1" || { usage; exit 0; }
cd $SRC || exit 1
case $1 in
  config)  config ;;
  build1)  build1 ;;
  build2)  build2 ;;
  build3)  build3 ;;
  test)    test_mstring ;;
  install) install_gcc ;;
  all)     config; build1; build2; build3; test_mstring ;;
  *)       usage; exit 1 ;;
esac
