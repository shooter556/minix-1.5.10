#include <stdio.h>

#define BLOCKSIZE 1024

int main(int argc, char **argv)
{
    int fd_in, fd_out;
    int n;
    int i;
    int count;
    int skip;
    long offset;
    char buf[BLOCKSIZE];
    char *infile, *outfile;

    infile = NULL;
    outfile = NULL;
    count = 1;
    skip = 0;

    /* Very small parser: accepts if=NAME, of=NAME, count=N, skip=N */
    for (i = 1; i < argc; i++) {
        if (argv[i][0] == 'i' && argv[i][1] == 'f' && argv[i][2] == '=') {
            infile = &argv[i][3];
        } else if (argv[i][0] == 'o' && argv[i][1] == 'f' && argv[i][2] == '=') {
            outfile = &argv[i][3];
        } else if (argv[i][0] == 'c' && argv[i][1] == 'o' &&
                   argv[i][2] == 'u' && argv[i][3] == 'n' &&
                   argv[i][4] == 't' && argv[i][5] == '=') {
            int k;
            count = 0;
            for (k = 6; argv[i][k] != '\0'; k++)
                count = count * 10 + (argv[i][k] - '0');
        } else if (argv[i][0] == 's' && argv[i][1] == 'k' &&
                   argv[i][2] == 'i' && argv[i][3] == 'p' &&
                   argv[i][4] == '=') {
            int k;
            skip = 0;
            for (k = 5; argv[i][k] != '\0'; k++)
                skip = skip * 10 + (argv[i][k] - '0');
        }
    }

    if (infile == NULL || outfile == NULL) {
        printf("usage: dd if=infile of=outfile count=N skip=N\n");
        return 1;
    }

    fd_in = open(infile, 0);  /* O_RDONLY */
    if (fd_in < 0) {
        printf("dd: cannot open %s\n", infile);
        return 1;
    }

    fd_out = creat(outfile, 0644);
    if (fd_out < 0) {
        printf("dd: cannot create %s\n", outfile);
        close(fd_in);
        return 1;
    }

    if (skip > 0) {
        offset = (long) skip * BLOCKSIZE;
        printf("dd: seeking to block %d (byte offset %ld)\n", skip, offset);
        if (lseek(fd_in, offset, 0) < 0) {
            printf("dd: seek failed\n");
            close(fd_in);
            close(fd_out);
            return 1;
        }
    }

    for (i = 0; i < count; i++) {
        printf("dd: reading block %d\n", skip + i);
        n = read(fd_in, buf, BLOCKSIZE);
        if (n <= 0) {
            printf("dd: read returned %d at block %d, stopping\n", n, skip + i);
            break;
        }
        printf("dd: read %d bytes, writing...\n", n);
        write(fd_out, buf, n);
    }

    printf("dd: done, %d blocks\n", i);

    close(fd_in);
    close(fd_out);
    return 0;
}
