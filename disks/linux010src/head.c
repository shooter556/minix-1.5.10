#include <stdio.h>

#define DEFAULT_LINES 10

static void head_stream(FILE *fp, int nlines)
{
    int ch;
    int lines;

    lines = 0;
    while (lines < nlines && (ch = getc(fp)) != EOF) {
        putchar(ch);
        if (ch == '\n')
            lines++;
    }
}

int main(int argc, char **argv)
{
    FILE *fp;
    int i;
    int k;
    int nlines;
    int nfiles;
    char *filename;

    nlines = DEFAULT_LINES;
    nfiles = 0;
    filename = NULL;

    /* Accept "-N" as a count, e.g. head -20 file.txt */
    for (i = 1; i < argc; i++) {
        if (argv[i][0] == '-' && argv[i][1] != '\0') {
            nlines = 0;
            for (k = 1; argv[i][k] != '\0'; k++)
                nlines = nlines * 10 + (argv[i][k] - '0');
        } else {
            filename = argv[i];
            nfiles++;
        }
    }

    if (filename == NULL) {
        head_stream(stdin, nlines);
        return 0;
    }

    fp = fopen(filename, "r");
    if (fp == NULL) {
        printf("head: cannot open %s\n", filename);
        return 1;
    }
    head_stream(fp, nlines);
    fclose(fp);
    return 0;
}
