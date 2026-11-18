#ifndef _VARARGS_H
#define _VARARGS_H

#ifndef _VA_LIST
#define _VA_LIST
typedef char *va_list;
#endif

#define __va_rounded_size(TYPE)  \
  (((sizeof (TYPE) + sizeof (int) - 1) / sizeof (int)) * sizeof (int))

#define va_dcl		int va_alist;
#define va_start(AP)	AP = (char *) &va_alist
#define va_end(AP)
#define va_arg(AP, TYPE) \
  (AP += __va_rounded_size (TYPE), \
   *((TYPE *) (AP - __va_rounded_size (TYPE))))

#endif
