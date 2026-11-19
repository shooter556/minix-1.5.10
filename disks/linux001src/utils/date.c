/* date - print or set the date.  date [-u] [mmddhhmm[yy]]
 * 0.01 keeps the CMOS clock as is, so with TZ unset local time == GMT.
 */
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <unistd.h>

extern int optind;

static int two(char *s)
{
	return (s[0] - '0') * 10 + s[1] - '0';
}

int main(int argc, char **argv)
{
	int c, i, len, uflag = 0;
	time_t t;
	struct tm tm, *now;
	char *s;

	while ((c = getopt(argc, argv, "u")) != EOF)
		if (c != 'u')
			goto usage;
		else
			uflag = 1;
	time(&t);
	if (optind < argc) {
		s = argv[optind];
		len = strlen(s);
		if (optind + 1 != argc || (len != 8 && len != 10))
			goto usage;
		for (i = 0; i < len; i++)
			if (!isdigit(s[i]))
				goto usage;
		now = localtime(&t);
		tm = *now;
		tm.tm_mon = two(s) - 1;
		tm.tm_mday = two(s + 2);
		tm.tm_hour = two(s + 4);
		tm.tm_min = two(s + 6);
		tm.tm_sec = 0;
		if (len == 10)
			tm.tm_year = two(s + 8) < 70 ? two(s + 8) + 100 : two(s + 8);
		if (tm.tm_mon > 11 || tm.tm_mday < 1 || tm.tm_mday > 31 ||
		    tm.tm_hour > 23 || tm.tm_min > 59)
			goto usage;
		t = mktime(&tm);
		if (stime(&t) < 0) {
			fprintf(stderr, "date: cannot set the time (not root?)\n");
			return 1;
		}
	}
	fputs(uflag ? asctime(gmtime(&t)) : ctime(&t), stdout);
	return 0;
usage:
	fprintf(stderr, "usage: date [-u] [mmddhhmm[yy]]\n");
	return 1;
}
