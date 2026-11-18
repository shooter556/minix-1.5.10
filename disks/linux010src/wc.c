#include <stdio.h>

struct counts {
    long lines;
    long words;
    long chars;
};

/* Count lines, words and characters in one stream.
 * A "word" is a maximal run of non-whitespace characters. */
static void wc_stream(FILE *fp, struct counts *c)
{
    int ch;
    int in_word;

    in_word = 0;
    c->lines = 0;
    c->words = 0;
    c->chars = 0;

    while ((ch = getc(fp)) != EOF) {
        c->chars++;
        if (ch == '\n')
            c->lines++;

        if (ch == ' ' || ch == '\t' || ch == '\n') {
            in_word = 0;
        } else if (!in_word) {
            in_word = 1;
            c->words++;
        }
    }
}

int main(int argc, char **argv)
{
    FILE *fp;
    int i;
    struct counts c;
    struct counts total;

    total.lines = 0;
    total.words = 0;
    total.chars = 0;

    if (argc < 2) {
        wc_stream(stdin, &c);
        printf("%7ld %7ld %7ld\n", c.lines, c.words, c.chars);
        return 0;
    }

    for (i = 1; i < argc; i++) {
        fp = fopen(argv[i], "r");
        if (fp == NULL) {
            printf("wc: cannot open %s\n", argv[i]);
            continue;
        }
        wc_stream(fp, &c);
        fclose(fp);

        printf("%7ld %7ld %7ld %s\n", c.lines, c.words, c.chars, argv[i]);

        total.lines += c.lines;
        total.words += c.words;
        total.chars += c.chars;
    }

    if (argc > 2)
        printf("%7ld %7ld %7ld total\n", total.lines, total.words, total.chars);

    return 0;
}
