keyboard.diff is a us keyboard patch, which can be patched to linux 0.01 source.

cp keyboard.diff /usr/src/linux/kernel
cd /usr/src/linux/kernel
patch keyboard.s < keyboard.diff
