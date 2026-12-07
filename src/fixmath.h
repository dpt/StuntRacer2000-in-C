/* fixmath.h -- ARM arithmetic helpers */

#ifndef SR_FIXMATH_H
#define SR_FIXMATH_H

#include <stdint.h>
#include "sr.h"

int32_t arc_div(int32_t num, int32_t den);

/* ARM ASR on a signed value; C leaves >> of negative values implementation-defined. */
static inline int32_t asr(int32_t v, int n)
{
  return v < 0 ? ~(~v >> n) : v >> n;
}

/* ARM SUBS then RSBMI #0: the absolute value, wrapping at -2^31. */
static inline int32_t iabs(int32_t v)
{
  return v < 0 ? (int32_t)(0u - (uint32_t)v) : v;
}

/* ----- angles ----- */

/* An angle is a byte offset into the sine table (addr.h's SIN), TURN a full
 * turn; a car's angles (+&58..+&60) hold it << 10.
 */
#define TURN 0x1680
#define CAR_TURN 0x5A0000

/* ----- the race step rate ----- */

/* The original steps a race 10 times a second and every rate in the car and
 * race code is per 10 Hz frame. With g->hz (a multiple of 10) steps a second
 * these scale a rate to one step. At 10 Hz each is the original's expression.
 */

/* A change per frame, as a change per step. */
static inline int32_t rate_step(const struct sr *g, int32_t x)
{
  return g->hz == ORIG_HZ ? x : (int32_t)((int64_t)x * ORIG_HZ / g->hz);
}

/* A change over one step, as the change over a frame. */
static inline int32_t rate_frame(const struct sr *g, int32_t x)
{
  return g->hz == ORIG_HZ ? x : (int32_t)((int64_t)x * g->hz / ORIG_HZ);
}

/* n frames, in steps. */
static inline int32_t rate_frames(const struct sr *g, int32_t n)
{
  return n * g->hz / ORIG_HZ;
}

/* What x falls by in a step, where a frame takes x >> s (ASR) off it. */
int32_t rate_decay(const struct sr *g, int32_t x, int s);

/* The weight, out of `one`, kept in a step of a blend that keeps w of `one` a frame. */
int32_t rate_blend(const struct sr *g, int32_t w, int32_t one);

#endif
