#include <lib.h>
#include <stdarg.h>
#include <stdio.h>

char *vsprintf(char *buf, const char *format, va_list ap)
{
  FILE _tempfile;

  _tempfile._fd = -1;
  _tempfile._flags = WRITEMODE + STRINGS;
  _tempfile._buf = buf;
  _tempfile._ptr = buf;

  _doprintf(&_tempfile, format, ap);
  putc('\0', &_tempfile);

  return(buf);
}

char *sprintf(char *buf, const char *format, ...)
{
  va_list ap;

  va_start(ap, format);
  vsprintf(buf, format, ap);
  va_end(ap);
  return(buf);
}
