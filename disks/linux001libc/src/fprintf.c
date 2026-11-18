#include <lib.h>
#include <stdarg.h>
#include <stdio.h>

void fprintf(FILE *file, const char *fmt, ...)
{
  va_list ap;

  va_start(ap, fmt);
  _doprintf(file, fmt, ap);
  va_end(ap);
  if (testflag(file, PERPRINTF)) fflush(file);
}

void printf(const char *fmt, ...)
{
  va_list ap;

  va_start(ap, fmt);
  _doprintf(stdout, fmt, ap);
  va_end(ap);
  if (testflag(stdout, PERPRINTF)) fflush(stdout);
}

int vfprintf(FILE *file, const char *fmt, va_list ap)
{
  _doprintf(file, fmt, ap);
  if (testflag(file, PERPRINTF)) fflush(file);
  return(ferror(file) ? EOF : 0);
}

int vprintf(const char *fmt, va_list ap)
{
  return(vfprintf(stdout, fmt, ap));
}
