/* view.c -- player view (Car_code &5B120) */

/* Player view (Car_code &5B120): scene, dashboard, needles and radar.
 *
 * State in the Car_code literal pools:
 *   [&5ACBC] screen base, [&5ACE4] screen for this view, [&5AD78] bank,
 *   [&5AD7C] split mode (0 full screen, 1 top, 2 bottom), [&5AD80] dashboard
 *   code, [&5B11C] radar on, [&5BF58] car.
 */
#include "view.h"
#include "armlet.h"
#include "fixmath.h"
#include "mem.h"
#include "model.h"
#include "poly.h"
#include "sound.h"
#include "car.h"
#include "world.h"


static int32_t wrap(int32_t a)
{
  while (a < 0)
    a += TURN;
  while (a > TURN)
    a -= TURN;
  return a;
}

/* Store six words (three points) and draw them as a triangle. */
static void tri(struct sr *g,
                int32_t    x0,
                int32_t    y0,
                int32_t    x1,
                int32_t    y1,
                int32_t    x2,
                int32_t    y2,
                int32_t    colour)
{
  wr32(g, V_PTS, x0);
  wr32(g, V_PTS + 4, y0);
  wr32(g, V_PTS + 8, x1);
  wr32(g, V_PTS + 12, y1);
  wr32(g, V_PTS + 16, x2);
  wr32(g, V_PTS + 20, y2);
  model_poly(g, V_PTS, colour, 3);
}

static void line(struct sr *g,
                 int32_t    x0,
                 int32_t    y0,
                 int32_t    x1,
                 int32_t    y1)
{
  wr32(g, V_PTS, x0);
  wr32(g, V_PTS + 4, y0);
  wr32(g, V_PTS + 8, x1);
  wr32(g, V_PTS + 12, y1);
  model_poly(g, V_PTS, 0, 2);
}

/* &5B208-&5B438 */
static void needles(struct sr *g, uint32_t car, int32_t split)
{
  int32_t a;
  int32_t s;
  int32_t c;
  int32_t x;
  int32_t y;
  int32_t f;
  int32_t colour;

  /* &5B21C: speed. */
  a = (asr(rd32(g, car + CAR_SPEED), 5) & ~3) - 0x200;
  a = wrap(a);
  s = rd32(g, COS + (uint32_t)a);
  c = rd32(g, SIN + (uint32_t)a);
  s -= asr(s, 5);
  c -= asr(c, 5);
  if (split)
  {
    s -= asr(s, 3);
    c -= asr(c, 3);
    x = -0x85;
    y = 0x2C;
  }
  else
  {
    x = -0x80;
    y = 0x68;
  }
  tri(g, x - asr(s, 7), y - asr(c, 7), x + asr(c, 10), y - asr(s, 10), x - asr(c, 10), y + asr(s, 10), 0x12);

  /* &5B2B0: pitch. */
  a = TURN - ((asr(rd32(g, car + CAR_STEER), 4) & ~3) + TURN / 4);
  a = wrap(a);
  s = rd32(g, COS + (uint32_t)a);
  c = rd32(g, SIN + (uint32_t)a);
  s += asr(s, 1);
  c += asr(c, 1);
  x = split ? -1 : 0;
  y = split ? 0x80 : 0xA5;
  x += asr(s, 6);
  y += asr(c, 6);
  if (split)
  {
    s -= asr(s, 3);
    c -= asr(c, 3);
  }
  tri(g, x - asr(s, 10), y - asr(c, 10), x + asr(c, 12), y - asr(s, 12), x - asr(c, 12), y + asr(s, 12), 0xCC);

  /* &5B34C: the dial driven by +&EC. */
  a = (asr(rd32(g, car + CAR_REVS), 4) & ~3) - 0x1B8;
  a = wrap(a);
  s = rd32(g, COS + (uint32_t)a);
  c = rd32(g, SIN + (uint32_t)a);
  s -= asr(s, 1);
  c -= asr(c, 1);
  x = split ? 0x8A : 0x8B;
  y = split ? 0x2B : 0x5E;
  tri(g, x - asr(s, 7), y - asr(c, 7), x + asr(c, 10), y - asr(s, 10), x - asr(c, 10), y + asr(s, 10), 0x12);

  /* &5B3C8: the nitro left. */
  f = rd32(g, car + CAR_NITRO);
  if (f < 0)
    f = 0;
  x = split ? 0x4A : 0x73;
  y = split ? 0x32 : 0x7D;
  wr32(g, V_PTS, x);
  wr32(g, V_PTS + 4, y);
  wr32(g, V_PTS + 8, x);
  wr32(g, V_PTS + 12, y + 2);
  wr32(g, V_PTS + 16, x + 0x28 - asr(f, 7));
  wr32(g, V_PTS + 20, y + 2);
  wr32(g, V_PTS + 24, x + 0x28 - asr(f, 7));
  wr32(g, V_PTS + 28, y);
  colour = 0x44;
  if (f > 0x1000)
    colour = 0xCC;
  if (f > 0x1200)
    colour = 0x22;
  if (rd32(g, V_WARN) == 1)
    colour = 0x44;
  model_poly(g, V_PTS, colour, 4);
}

/* &5B884: radar, a dot for every other car. */
static void radar(struct sr *g, int32_t split)
{
  uint32_t car;
  int32_t  n;
  uint32_t list;
  int32_t  x;
  int32_t  y;
  uint32_t other;

  line(g, 0x7F, split ? -0x11 : -0x50, 0x7F, split ? -0x35 : -0x75);
  line(g, 0x6C, split ? -0x24 : -0x64, 0x94, split ? -0x24 : -0x64);
  car = (uint32_t)rd32(g, V_CAR);
  wr32(g, R_ANGLES, asr(rd32(g, car + CAR_YAW), 10) & ~3);
  wr32(g, R_ANGLES + 4, 0);
  wr32(g, R_ANGLES + 8, 0);
  model_matrix_from(g, R_ANGLES, R_MATRIX);
  n = rd32(g, NCARS);
  list = V_CARS;
  do
  {
    car = (uint32_t)rd32(g, V_CAR);
    other = (uint32_t)rd32(g, list) - CAR_X;
    list += 4;
    if (other == car)
      continue;
    wr32(g, R_POS + 12, asr(rd32(g, other + CAR_X) - rd32(g, car + CAR_X), 10));
    wr32(g, R_POS + 16, asr(rd32(g, other + CAR_Y) - rd32(g, car + CAR_Y), 10));
    wr32(g, R_POS + 20, 0);
    model_rotate(g, R_MATRIX, R_POS);
    x = asr(rd32(g, R_POS), 10);
    y = asr(rd32(g, R_POS + 4), 10);
    if (y < -0x20 || x < -0x20)
      continue;
    poly_plot(g, x + 0x7F, -y - (split ? 0x24 : 0x64), rd32(g, V_DOT));
  }
  while (--n >= 0);
}

/* 15 - d >> n, at least 0, below the channel base: the amplitude of a sound
 * d away.
 */
static int32_t loud(int32_t base, int32_t d, int n)
{
  int32_t r1;

  r1 = 15 - asr(d, n);
  if (r1 < 0)
    r1 = 0;
  return base - r1;
}

/* &5B524-&5B564: the offset (r1, r2) turned by the table angle idx: the
 * distance along the line from the car to the camera.
 */
static int32_t along(struct sr *g, int32_t r1, int32_t r2, int32_t idx)
{
  return asr(r2 * rd32(g, COS + (uint32_t)idx), 10) + asr(r1 * rd32(g, SIN + (uint32_t)idx), 10);
}

static int32_t clamp_pitch(int32_t v)
{
  if (v > 0x1000)
    v = 0x1000;
  if (v < -0x1000)
    v = -0x1001;
  return v;
}

/* &5B454-&5B880: the engine of the nearest car (normally this one) and of
 * the next nearest, with Doppler shift from the change in distance, and
 * skids, bottoming out and scrapes. The car list holds the cars' +&64
 * (CAR_X); CAR_INPUT's sound bits are 1 bottom out and 2 scrape.
 * Each Sound_Control gates its voice on, restarting the sample, so at N Hz
 * this runs on 10 Hz ticks only: any faster and the engine buzzes.
 */
static void engine_sound(struct sr *g)
{
  uint32_t car;
  int32_t  r1;
  int32_t  r2;
  int32_t  r3;
  uint32_t fp;
  int32_t  n;
  uint32_t r7;
  uint32_t r8;
  int32_t  sb;
  int32_t  sl;
  uint32_t lr;
  int32_t  d;
  int32_t  d1;
  int32_t  d2;
  int32_t  a;
  int32_t  old;
  int32_t  split;
  int32_t  r0;
  int32_t  ip;
  int32_t  fpd;
  int32_t  base;
  uint32_t r6;

  car = (uint32_t)rd32(g, V_CAR);
  r1 = (int32_t)((uint32_t)rd32(g, car + CAR_VIEW_POS) << 10);
  r2 = (int32_t)((uint32_t)rd32(g, car + CAR_VIEW_POS + 4) << 10);
  r3 = (int32_t)((uint32_t)rd32(g, car + CAR_VIEW_POS + 8) << 10);
  wr32(g, V_EAR, r1);
  wr32(g, V_EAR + 4, r2);
  wr32(g, V_EAR + 8, r3);
  wr32(g, V_EAR + 12, r1);
  wr32(g, V_EAR + 16, r2);
  wr32(g, V_EAR + 20, r3);
  fp = (uint32_t)rd32(g, G_LIST); /* by the literal &5B9E4: G_LIST_END */
  n = rd32(g, NCARS);
  r7 = car;
  r8 = r7;
  sb = 0x10000000;
  sl = sb;
  do
  {
    lr = (uint32_t)rd32(g, fp) - CAR_X;
    fp += 4;
    if (rd32(g, lr + CAR_WRECK) == 0)
    {
      d = iabs(rd32(g, lr + CAR_X) - r1);
      if (d < iabs(rd32(g, lr + CAR_Y) - r2))
        d = iabs(rd32(g, lr + CAR_Y) - r2);
      if (d < iabs(rd32(g, lr + CAR_Z) - r3))
        d = iabs(rd32(g, lr + CAR_Z) - r3);
      if (d < sb)
      {
        sl = sb;
        r8 = r7;
        sb = d;
        r7 = lr;
      }
      else if (d < sl)
      {
        sl = d;
        r8 = lr;
      }
    }
  }
  while (--n >= 0);
  d1 = asr(iabs(r1 - rd32(g, r7 + CAR_X)), 10);
  d2 = asr(iabs(r2 - rd32(g, r7 + CAR_Y)), 10);
  a = car_angle(g, d1, d2, 0x5B53C);
  wr32(g, V_NEAR_ANGLE, a);
  d = along(g, d1, d2, a & ~3);
  split = rd32(g, V_SPLIT);
  if (split <= 1)
  {
    old = rd32(g, V_DOPPLER);
    wr32(g, V_DOPPLER, d);
  }
  else
  {
    old = rd32(g, V_DOPPLER + 4);
    wr32(g, V_DOPPLER + 4, d);
  }
  r0 = old - d;  /* the change over a 10 Hz frame */
  sb = d;
  fpd = r0 + asr(r0, 1);
  ip = 0;
  base = rd32(g, G_CHANNEL);
  if (split < 1)
  {
    d1 = asr(r1 - rd32(g, r8 + CAR_X), 10);
    d2 = asr(r2 - rd32(g, r8 + CAR_Y), 10);
    a = car_angle(g, d1, d2, 0x5B5BC);
    d = along(g, d1, d2, a & ~3);
    ip = rd32(g, V_DOPPLER + 4) - d;
    wr32(g, V_DOPPLER + 4, d);
    sl = d;
    ip = clamp_pitch(ip + asr(ip, 1));
    if (r8 != r7 && rd32(g, r8 + CAR_WRECK) == 0)
      snd_control(g, base + 3, loud(base, sl, 14),
                  asr(rd32(g, r8 + CAR_REVS), 4) + 0x1C00 + asr(rd32(g, r8 + CAR_SPEED), 5) + asr(ip, 1), 0);
  }
  fpd = clamp_pitch(fpd);
  if (rd32(g, r7 + CAR_WRECK) == 0)
  {
    wr32(g, V_ENGINE_VOL, loud(base, sb, 14));
    snd_control(g, base + (split == 2 ? 3 : 1), loud(base, sb, 14),
                asr(rd32(g, r7 + CAR_REVS), 4) + 0x1C00 + asr(rd32(g, r7 + CAR_SPEED), 5) + asr(fpd, 1), 0);
  }
  if (rd32(g, G_SKID_MUTE) == 0)
  {
    if (split == 0 && r7 != r8 && rd32(g, r7 + CAR_SKID) == 0 && rd32(g, r8 + CAR_SKID) != 0)
    {
      r6 = (uint32_t)rd32(g, r8 + CAR_SKID);
      snd_attach(g, base + 2, rd32(g, r8 + CAR_SURFACE) == SURF_NONE ? "grass_skid" : "WHEELMD");  /* &5BA28, &5BA20 */
      snd_control(g, base + 2, loud(base, sl, 13), (int32_t)r6 + 0x2200 + asr(ip, 1), 0);
    }
    else if (rd32(g, r7 + CAR_SKID) != 0)
    {
      r6 = (uint32_t)rd32(g, r7 + CAR_SKID);
      snd_attach(g, base + 2, rd32(g, r7 + CAR_SURFACE) == SURF_NONE ? "grass_skid" : "WHEELMD");
      snd_control(g, base + 2, loud(base, sb, 13), (int32_t)r6 + 0x2200 + asr(fpd, 1), 0);
    }
  }
  if (split == 0 && (rd32(g, r8 + CAR_INPUT) & 1))
  {
    snd_attach(g, base + 2, "BottomOut");  /* &5BA34 */
    snd_control(g, base + 2, loud(base, sl, 14), 0x1C00 + asr(ip, 1), 0);
  }
  if (rd32(g, r7 + CAR_INPUT) & 1)
  {
    snd_attach(g, base + 2, "BottomOut");
    snd_control(g, base + 2, loud(base, sb, 14), 0x1C00 + asr(fpd, 1), 0);
  }
  if (split == 0 && (rd32(g, r8 + CAR_INPUT) & 2))
  {
    snd_attach(g, base + 2, "SCrash"); /* &5B9CC */
    snd_control(g, base + 2, loud(base, sl, 14), 0x1400, 0);
  }
  if (rd32(g, r7 + CAR_INPUT) & 2)
  {
    snd_attach(g, base + 2, "SCrash");
    snd_control(g, base + 2, loud(base, sb, 14), 0x1400, 0);
  }
}

void view_draw(struct sr *g,
               uint32_t   car,
               int32_t    split,
               uint32_t   dash,
               int32_t    radar_on,
               int32_t    r4,
               int32_t    r5)
{
  int32_t  bank;
  uint32_t screen;
  int32_t  ext;
  int32_t  h;
  int32_t  gear;

  wr32(g, V_DASH, (int32_t)dash);
  wr32(g, V_RADAR, radar_on);
  wr32(g, V_R4, r4);
  wr32(g, V_R5, r5);
  wr32(g, V_SPLIT, split);
  wr32(g, V_CAR, (int32_t)car);
  if (split == 2)
  {
    wr32(g, V_SCREEN, rd32(g, V_SCREEN) + 128 * ARC_ROW);
  }
  else
  {
    /* The HUD blinks what it draws on bank 0 alone: at N Hz the banks
     * swap on 10 Hz ticks so it blinks at the original's rate.
     */
    bank = g->tick ? 1 - rd32(g, V_BANK) : rd32(g, V_BANK);
    wr32(g, V_BANK, bank);
    wr32(g, V_SCREEN, rd32(g, V_BASE) + bank * ARC_BANK);
  }
  screen = (uint32_t)rd32(g, V_SCREEN);
  ext = rd32(g, car + CAR_VIEW);
  if (split == 0)
    h = ext == 0 ? 0xE6 : 0xFF;
  else
    h = ext == 0 ? 0x5D : 0x7F;
  model_scene(g, screen, rd32(g, car), rd32(g, car + 4), rd32(g, car + 8), rd32(g, car + CAR_VIEW_POS), rd32(g, car + CAR_VIEW_POS + 4),
              rd32(g, car + CAR_VIEW_POS + 8), rd32(g, V_SKY), 0x13F, h);
  poly_window(g, screen, 0x13F, split == 0 ? 0xFF : 0x7F);

  if (ext == 0)
  {
    gear = 3 - asr(rd32(g, car + CAR_STEER), 12);
    if (gear > 5)
      gear = 5;
    if (gear < 1)
      gear = 1;
    /* The flags from the split test survive &C480. */
    armlet_call(g, (uint32_t)rd32(g, V_DASH), split ? screen - 128 * ARC_ROW : screen, (uint32_t)gear, 0);
    needles(g, car, split);
  }
  if (rd32(g, G_SOUND) != 1 && g->tick)
    engine_sound(g);
  if (rd32(g, V_RADAR) == 1)
    radar(g, split);
}
