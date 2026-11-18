#include <stdio.h>

int main(int argc, char **argv)
{
    if (argc != 3) {
        printf("usage: mount device dir\n");
        return 1;
    }

    /* rw_flag: 0 = read-write, 1 = read-only (per this kernel's convention) */
    if (mount(argv[1], argv[2], 0) < 0) {
        printf("mount: cannot mount %s on %s\n", argv[1], argv[2]);
        return 1;
    }
    return 0;
}
