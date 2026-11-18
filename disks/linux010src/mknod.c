#include <stdio.h>

/* Very small mknod utility.
 * Usage:
 *   mknod name b major minor    -- create a block device
 *   mknod name c major minor    -- create a character device
 *   mknod name p                -- create a FIFO
 */

#define S_IFBLK 0060000
#define S_IFCHR 0020000
#define S_IFIFO 0010000

int main(int argc, char **argv)
{
    int mode;
    int major, minor, dev;
    int i, k;

    if (argc < 3) {
        printf("usage: mknod name b|c|p major minor\n");
        return 1;
    }

    if (argv[2][0] == 'b') {
        mode = S_IFBLK | 0666;
    } else if (argv[2][0] == 'c') {
        mode = S_IFCHR | 0666;
    } else if (argv[2][0] == 'p') {
        mode = S_IFIFO | 0666;
    } else {
        printf("mknod: unknown type %s\n", argv[2]);
        return 1;
    }

    if (mode == (S_IFIFO | 0666)) {
        if (mknod(argv[1], mode, 0) < 0) {
            printf("mknod: cannot create %s\n", argv[1]);
            return 1;
        }
        return 0;
    }

    if (argc != 5) {
        printf("usage: mknod name b|c major minor\n");
        return 1;
    }

    /* Parse major and minor as plain decimal numbers */
    major = 0;
    for (k = 0; argv[3][k] != '\0'; k++)
        major = major * 10 + (argv[3][k] - '0');

    minor = 0;
    for (k = 0; argv[4][k] != '\0'; k++)
        minor = minor * 10 + (argv[4][k] - '0');

    /* Linux device numbers are packed as (major << 8) | minor */
    dev = (major << 8) | minor;

    if (mknod(argv[1], mode, dev) < 0) {
        printf("mknod: cannot create %s\n", argv[1]);
        return 1;
    }
    return 0;
}
