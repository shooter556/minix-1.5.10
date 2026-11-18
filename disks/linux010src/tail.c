#include <stdio.h>

#define DEFAULT_LINES 10
#define MAXLINES 200
#define LINESIZE 256

static char buf[MAXLINES][LINESIZE];

static void tail_stream(FILE *fp, int nlines)
{
    int ch;
    int pos;
    int total;
    int i, start;

    total = 0;
    pos = 0;

    /* Keep a rolling window of the last MAXLINES lines seen so far.
     * If more than MAXLINES lines exist, older ones are simply
     * overwritten -- fine as long as MAXLINES >= nlines requested. */
    while ((ch = getc(fp)) != EOF) {
        if (ch == '\n' || pos >= LINESIZE - 1) {
            buf[total % MAXLINES][pos] = '\0';
            pos = 0;
            total++;
        } else {
            buf[total % MAXLINES][pos++] = ch;
        }
    }
    if (pos > 0) {
        buf[total % MAXLINES][pos] = '\0';
        total++;
    }

    start = (total > nlines) ? total - nlines : 0;
    for (i = start; i < total; i++)
        printf("%s\n", buf[i % MAXLINES]);
}

int main(int argc, char **argv)
{
    FILE *fp;
    int i;
    int k;
    int nlines;
    char *filename;

    nlines = DEFAULT_LINES;
    filename = NULL;

    for (i = 1; i < argc; i++) {
        if (argv[i][0] == '-' && argv[i][1] != '\0') {
            nlines = 0;
            for (k = 1; argv[i][k] != '\0'; k++)
                nlines = nlines * 10 + (argv[i][k] - '0');
        } else {
            filename = argv[i];
        }
    }

    if (filename == NULL) {
        tail_stream(stdin, nlines);
        return 0;
    }

    fp = fopen(filename, "r");
    if (fp == NULL) {
        printf("tail: cannot open %s\n", filename);
        return 1;
    }
    tail_stream(fp, nlines);
    fclose(fp);
    return 0;
}
