/* date.c - minimal 'date' for Linux 0.01
 *
 * Prints the current time as "YYYY-MM-DD HH:MM:SS", UTC/CMOS-raw with
 * no timezone conversion (0.01 has no timezone database anyway).
 * Precision is whole seconds - that's the resolution time_t itself
 * offers, even though the kernel's internal tick (HZ=100, i.e. every
 * 10ms) is finer-grained than that.
 *
 * No format flags yet (-u, +FORMAT, etc.) - just prints the one format.
 */
#define __LIBRARY__
#include <unistd.h>

static void put_str(int fd, const char *s)
{
    int n = 0;
    while (s[n]) n++;
    write(fd, s, n);
}

static void put_uint_zeropad(int fd, unsigned long v, int width)
{
    char buf[12];
    int i = 0;

    if (v == 0) {
        buf[i++] = '0';
    } else {
        while (v > 0) {
            buf[i++] = '0' + (v % 10);
            v /= 10;
        }
    }
    while (i < width)
        buf[i++] = '0';
    while (i > 0)
        write(fd, &buf[--i], 1);
}

static const int days_in_month[12] = {31,28,31,30,31,30,31,31,30,31,30,31};

static int is_leap(int y)
{
    return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
}

static void epoch_to_ymdhms(long t, int *year, int *mon, int *mday,
                             int *hour, int *min, int *sec)
{
    long days = t / 86400;
    long rem  = t % 86400;
    int y = 1970, m;

    *hour = rem / 3600;
    *min  = (rem % 3600) / 60;
    *sec  = rem % 60;

    for (;;) {
        int dy = is_leap(y) ? 366 : 365;
        if (days < dy)
            break;
        days -= dy;
        y++;
    }
    *year = y;

    for (m = 0; ; m++) {
        int dm = days_in_month[m];
        if (m == 1 && is_leap(y))
            dm = 29;
        if (days < dm)
            break;
        days -= dm;
    }
    *mon = m;
    *mday = days + 1;
}

int main(void)
{
    long t;
    int year, mon, mday, hour, min, sec;

    t = time((time_t *)0);

    epoch_to_ymdhms(t, &year, &mon, &mday, &hour, &min, &sec);

    put_uint_zeropad(STDOUT_FILENO, year, 4);
    put_str(STDOUT_FILENO, "-");
    put_uint_zeropad(STDOUT_FILENO, mon + 1, 2);
    put_str(STDOUT_FILENO, "-");
    put_uint_zeropad(STDOUT_FILENO, mday, 2);
    put_str(STDOUT_FILENO, " ");
    put_uint_zeropad(STDOUT_FILENO, hour, 2);
    put_str(STDOUT_FILENO, ":");
    put_uint_zeropad(STDOUT_FILENO, min, 2);
    put_str(STDOUT_FILENO, ":");
    put_uint_zeropad(STDOUT_FILENO, sec, 2);
    put_str(STDOUT_FILENO, "\n");

    return 0;
}
