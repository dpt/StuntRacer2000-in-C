/* test_rate.c -- tests of the race step rate helpers */

/* At 10 Hz each helper is the original's expression; at 60 Hz six steps
 * come to one 10 Hz frame.
 */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "../src/fixmath.h"
#include "../src/mem.h"

int main(void)
{
  struct sr *g;
  int32_t x;
  int32_t w;
  int     i;

  g = sr_new();
  assert(g != NULL);

  /* 10 Hz: the original's */
  assert(rate_step(g, -0x10000) == -0x10000);
  assert(rate_frame(g, 123) == 123);
  assert(rate_frames(g, 0x3C) == 0x3C);
  assert(rate_decay(g, -1000, 7) == asr(-1000, 7));
  assert(rate_blend(g, 0x14000, 0x20000) == 0x14000);

  /* 60 Hz: six steps make a frame */
  g->hz = 60;
  assert(rate_step(g, 0x10000) * 6 == 0x10000 - 0x10000 % 6);
  assert(rate_frame(g, 100) == 600);
  assert(rate_frames(g, 0x3C) == 360);
  x = 0x100000;
  for (i = 0; i < 6; i++)
    x -= rate_decay(g, x, 7);
  assert(abs(x - (0x100000 - (0x100000 >> 7))) < 8);
  x = -0x100000;
  for (i = 0; i < 6; i++)
    x -= rate_decay(g, x, 2);
  assert(abs(x + 0xC0000) < 8);
  w = rate_blend(g, 0x10000, 0x20000);  /* half kept a frame */
  x = 0x20000;
  for (i = 0; i < 6; i++)
    x = (int32_t)((int64_t)x * w / 0x20000);
  assert(abs(x - 0x10000) < 16);

  sr_free(g);
  printf("rate: ok\n");
  return 0;
}
