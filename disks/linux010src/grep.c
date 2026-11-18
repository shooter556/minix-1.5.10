#include <stdio.h>

#define LINESIZE 512

/* Return 1 if needle occurs anywhere in haystack, else 0.
 * A hand-rolled substring search since we are not relying on
 * any string.h prototype beyond what libc.a already provides. */
static int contains(char *haystack, char *needle)
{
    int i, j;

    for (i = 0; haystack[i] != '\0'; i++) {
        for (j = 0; needle[j] != '\0'; j++) {
            if (haystack[i + j] != needle[j])
                break;
            if (haystack[i + j] == '\0')
                break;
        }
        if (needle[j] == '\0')
            return 1;
    }
    return 0;
}

static void grep_stream(FILE *fp, char *pattern, char *filename, int show_name)
{
    char line[LINESIZE];
    int i;
    int c;

    for (;;) {
        i = 0;
        c = getc(fp);
        if (c == EOF)
            break;
        while (c != EOF && c != '\n' && i < LINESIZE - 1) {
            line[i++] = c;
            c = getc(fp);
        }
        line[i] = '\0';

        if (contains(line, pattern)) {
            if (show_name)
                printf("%s: %s\n", filename, line);
            else
                printf("%s\n", line);
        }
    }
}

int main(int argc, char **argv)
{
    FILE *fp;
    char *pattern;
    int i;
    int nfiles;
    int show_name;

    if (argc < 2) {
        printf("usage: grep pattern [file...]\n");
        return 1;
    }

    pattern = argv[1];
    nfiles = argc - 2;
    show_name = (nfiles > 1);

    if (nfiles <= 0) {
        grep_stream(stdin, pattern, "stdin", 0);
        return 0;
    }

    for (i = 2; i < argc; i++) {
        fp = fopen(argv[i], "r");
        if (fp == NULL) {
            printf("grep: cannot open %s\n", argv[i]);
            continue;
        }
        grep_stream(fp, pattern, argv[i], show_name);
        fclose(fp);
    }

    return 0;
}
