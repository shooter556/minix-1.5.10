#include <lib.h>
#include <termios.h>
#include <unistd.h>
#include <string.h>

PRIVATE char pwdbuf[9];

char *getpass(prompt)
char *prompt;
{
  int i;
  struct termios t;
  unsigned long save;

  write(2, prompt, strlen(prompt));
  tcgetattr(0, &t);
  save = t.c_lflag;
  t.c_lflag &= ~ECHO;
  tcsetattr(0, TCSAFLUSH, &t);
  i = read(0, pwdbuf, 9);
  while (i > 0 && pwdbuf[i - 1] != '\n') read(0, &pwdbuf[i - 1], 1);
  pwdbuf[i > 0 ? i - 1 : 0] = '\0';
  t.c_lflag = save;
  tcsetattr(0, TCSAFLUSH, &t);
  write(2, "\n", 1);
  return(pwdbuf);
}
