#include <stdio.h>
#include <sys/dir.h>
#include <sys/stat.h>

#define MAXENTRIES 256

struct entry {
    char name[DIRSIZ + 1];
    struct stat st;
    int have_stat;
};

static struct entry entries[MAXENTRIES];
static int nentries = 0;

/* Build the rwxrwxrwx permission string for a given mode */
static void mode_string(unsigned short mode, char *buf)
{
    if (S_ISDIR(mode))
        buf[0] = 'd';
    else if (S_ISCHR(mode))
        buf[0] = 'c';
    else if (S_ISBLK(mode))
        buf[0] = 'b';
    else if (S_ISFIFO(mode))
        buf[0] = 'p';
    else
        buf[0] = '-';

    buf[1] = (mode & S_IRUSR) ? 'r' : '-';
    buf[2] = (mode & S_IWUSR) ? 'w' : '-';
    buf[3] = (mode & S_IXUSR) ? 'x' : '-';
    buf[4] = (mode & S_IRGRP) ? 'r' : '-';
    buf[5] = (mode & S_IWGRP) ? 'w' : '-';
    buf[6] = (mode & S_IXGRP) ? 'x' : '-';
    buf[7] = (mode & S_IROTH) ? 'r' : '-';
    buf[8] = (mode & S_IWOTH) ? 'w' : '-';
    buf[9] = (mode & S_IXOTH) ? 'x' : '-';
    buf[10] = '\0';
}

/* Simple insertion sort by file name */
static void sort_entries(void)
{
    int i, j;
    struct entry tmp;

    for (i = 1; i < nentries; i++) {
        tmp = entries[i];
        j = i - 1;
        while (j >= 0 && strcmp(entries[j].name, tmp.name) > 0) {
            entries[j + 1] = entries[j];
            j--;
        }
        entries[j + 1] = tmp;
    }
}

/* Print one entry in either short or long format */
static void print_entry(struct entry *e, char *dirname, int long_format)
{
    char path[256];
    char modebuf[11];

    if (!long_format) {
        printf("%s\n", e->name);
        return;
    }

    sprintf(path, "%s/%s", dirname, e->name);
    if (stat(path, &e->st) < 0) {
        printf("ls: cannot stat %s\n", e->name);
        return;
    }
    mode_string(e->st.st_mode, modebuf);
    printf("%s %3d %5d %5d %8ld %s\n",
           modebuf,
           e->st.st_nlink,
           e->st.st_uid,
           e->st.st_gid,
           e->st.st_size,
           e->name);
}

int main(int argc, char **argv)
{
    DIR *dp;
    struct direct *ep;
    char *dirname;
    int show_all;
    int long_format;
    int i;
    struct stat st;

    show_all = 0;
    long_format = 0;
    dirname = ".";

    for (i = 1; i < argc; i++) {
        if (argv[i][0] == '-') {
            int k;
            for (k = 1; argv[i][k] != '\0'; k++) {
                if (argv[i][k] == 'a')
                    show_all = 1;
                else if (argv[i][k] == 'l')
                    long_format = 1;
            }
        } else {
            dirname = argv[i];
        }
    }

    /* If the argument is a plain file (not a directory),
     * print just that one entry and skip opendir() entirely. */
    if (stat(dirname, &st) == 0 && !S_ISDIR(st.st_mode)) {
        struct entry e;
        strcpy(e.name, dirname);
        if (long_format) {
            char modebuf[11];
            mode_string(st.st_mode, modebuf);
            printf("%s %3d %5d %5d %8ld %s\n",
                   modebuf, st.st_nlink, st.st_uid, st.st_gid,
                   st.st_size, dirname);
        } else {
            printf("%s\n", dirname);
        }
        return 0;
    }

    dp = opendir(dirname);
    if (dp == NULL) {
        printf("ls: cannot open %s\n", dirname);
        return 1;
    }

    nentries = 0;
    while ((ep = readdir(dp)) != NULL) {
        if (!show_all && ep->d_name[0] == '.')
            continue;
        if (nentries >= MAXENTRIES)
            break;
        strcpy(entries[nentries].name, ep->d_name);
        entries[nentries].have_stat = 0;
        nentries++;
    }
    closedir(dp);

    sort_entries();

    for (i = 0; i < nentries; i++)
        print_entry(&entries[i], dirname, long_format);

    return 0;
}
