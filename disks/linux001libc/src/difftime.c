#include <time.h>

double difftime(t1, t2)
time_t t1, t2;
{
/* Return the difference between two time_t values.  Assume that time_t is a
 * scalar type.
 */

  return((double) t2 - (double) t1);
}
