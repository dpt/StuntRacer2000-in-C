/* fixmath.c -- ARM arithmetic helpers */

#include "fixmath.h"
#include <math.h>

/* &26350: signed division R3 = R8 / R1, truncating towards zero.
 * Division by zero gives &7FFFFFFF with the sign of the numerator. */
int32_t arc_div(int32_t num, int32_t den)
{
  uint32_t n;
  uint32_t d;
  uint32_t q;
  int      neg;

  n = num < 0 ? 0u - (uint32_t)num : (uint32_t)num;
  d = den < 0 ? 0u - (uint32_t)den : (uint32_t)den;
  neg = (num < 0) != (den < 0);
  q = d == 0 ? 0x7FFFFFFFu : n / d;
  return neg ? (int32_t)(0u - q) : (int32_t)q;
}

/* ----- the race step rate ----- */

int32_t rate_decay(const struct sr *g, int32_t x, int s)
{
  double keep;

  if (g->hz == ORIG_HZ)
    return asr(x, s);
  keep = pow(1.0 - ldexp(1.0, -s), 10.0 / g->hz);
  return x - (int32_t)(x * keep);
}

int32_t rate_blend(const struct sr *g, int32_t w, int32_t one)
{
  if (g->hz == ORIG_HZ)
    return w;
  return (int32_t)lround(one * pow((double)w / one, 10.0 / g->hz));
}
