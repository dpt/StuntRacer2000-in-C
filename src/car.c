/* car.c -- car physics (Car_code &5BA5C) and the routines it calls */

/* Car_code: car physics (&5BA5C) and the routines it calls. Translated from
 * the 1998 build. Locals are named after the ARM registers they replace and
 * labels after ARM addresses. Globals of the original live in its literal
 * pools and are kept there (see mem.h).
 */
#include <stddef.h>
#include "car.h"
#include "fixmath.h"
#include "mem.h"
#include "sound.h"
#include "world.h"


#define F(o) rd32(g, car + (o))
#define S(o, v) wr32(g, car + (o), (v))

#define CAM_PITCH_MAX 0x520 /* the camera's highest pitch, a table offset (82 degrees) */


static int32_t shl(int32_t v, int n)
{
  return (int32_t)((uint32_t)v << n);
}

/* Table offset (byte index) of an angle in &5A0000 units. */
static uint32_t idx(int32_t a)
{
  return (uint32_t)shl(asr(a, 12), 2);
}

static int32_t sin_at(struct sr *g, uint32_t off)
{
  return rd32(g, SIN + off);
}

static int32_t cos_at(struct sr *g, uint32_t off)
{
  return rd32(g, COS + off);
}

/* ADDS, ADDMI #&5A0000, CMP, SUBGT #&5A0000. */
static int32_t wrap(int32_t a)
{
  if (a < 0)
    a += CAR_TURN;
  if (a > CAR_TURN)
    a -= CAR_TURN;
  return a;
}

static uint32_t ror(uint32_t v, uint32_t n)
{
  n &= 31;
  return n ? v >> n | v << (32 - n) : v;
}

/* Damage: the wreck counter becomes 1, or 2 if already past 1. */
static void bump(struct sr *g, uint32_t car)
{
  S(CAR_WRECK, F(CAR_WRECK) <= 1 ? 1 : 2);
}

/* &5D068: angle of the vector (ip, fp) as a table offset, &1680 a turn.
 * ret is the caller's return address, which the original keeps at &5D15C.
 */
int32_t car_angle(struct sr *g, int32_t fp, int32_t ip, uint32_t ret)
{
  int32_t sb;
  int32_t sl;
  int32_t r1;
  int32_t r6;

  wr32(g, A_5D15C, (int32_t)ret);
  sb = iabs(fp);
  sl = iabs(ip);
  if (sb <= sl)
  {
    r6 = rd32(g, A_5E34C + (uint32_t)arc_div(shl(sb, 10), sl) * 4);
    if (ip <= 0)
    {
      r1 = TURN / 2;
      if (fp < 0)
        r1 += r6;
      else if (fp > 0)
        r1 -= r6;
    }
    else
    {
      r1 = 0;
      if (fp > 0)
        r1 += r6;
      else if (fp < 0)
        r1 -= r6;
      if (r1 < 0)
        r1 += TURN;
    }
  }
  else
  {
    r6 = rd32(g, A_5E34C + (uint32_t)arc_div(shl(sl, 10), sb) * 4);
    if (fp <= 0)
    {
      r1 = TURN * 3 / 4;
      if (ip > 0)
        r1 += r6;
      else if (ip < 0)
        r1 -= r6;
    }
    else
    {
      r1 = TURN / 4;
      if (ip < 0)
        r1 += r6;
      else if (ip > 0)
        r1 -= r6;
    }
  }
  return r1;
}

/* &5D2C8: matrix rows at &5D32C for the angles at &5D2B4..&5D2BC. */
static void matrix(struct sr *g)
{
  uint32_t out;
  uint32_t a;
  int      i;

  out = R_MATRIX;
  for (i = 0; i < 3; i++)
  {
    a = (uint32_t)rd32(g, R_ANGLES + (uint32_t)i * 4);
    wr32(g, out, cos_at(g, a));
    wr32(g, out + 4, cos_at(g, a + TURN / 4));
    wr32(g, out + 8, sin_at(g, a));
    wr32(g, out + 12, sin_at(g, a + TURN / 4));
    out += 16;
  }
}

static int32_t m12(int32_t a, int32_t b)
{
  return asr(a * b, 12);
}

/* &5D184: rotate (x, y, z), stored at R_POS + 12, by the matrix into R_POS. */
static void rotate(struct sr *g, int32_t x, int32_t y, int32_t z)
{
  const uint32_t m = R_MATRIX;
  int32_t        out0;
  int32_t        y1;
  int32_t        z1;

  wr32(g, R_POS + 12, x);
  wr32(g, R_POS + 16, y);
  wr32(g, R_POS + 20, z);
  out0 = m12(x, rd32(g, m + 12)) + m12(y, rd32(g, m + 8));
  y1 = m12(y, rd32(g, m)) + m12(x, rd32(g, m + 4));
  wr32(g, R_POS + 4, m12(y1, rd32(g, m + 28)) + m12(z, rd32(g, m + 24)));
  z1 = m12(z, rd32(g, m + 16)) + m12(y1, rd32(g, m + 20));
  wr32(g, R_POS + 8, m12(z1, rd32(g, m + 32)) + m12(out0, rd32(g, m + 36)));
  wr32(g, R_POS, m12(out0, rd32(g, m + 44)) + m12(z1, rd32(g, m + 40)));
}

/* &5AE2C: throw up to four sparks from the car into the particle slots at
 * &60098. kind 1 is a crash, with the explosion on two channels.
 */
static void sparks(struct sr *g, uint32_t car, int32_t kind)
{
  int32_t  r0;
  int32_t  r1;
  int32_t  r2;
  uint32_t r3;
  int32_t  r4;
  int32_t  r5;
  uint32_t r6;
  uint32_t r7;
  uint32_t r8;
  int32_t  ip;
  int32_t  lr;
  int32_t  sb;
  int32_t  sl;
  int32_t  fp;
  int      k;

  wr32(g, A_5AF04, (int32_t)car);
  wr32(g, A_5AFF8, kind);
  if (kind == 1)
  {
    lr = rd32(g, G_CHANNEL);
    snd_attach(g, lr + 4, "EXPLODEMD2");
    snd_attach(g, lr + 2, "EXPLODEMD2");
    snd_control(g, lr + 4, -15, 0x800, 0);
    snd_control(g, lr + 2, -15, 0x600, 0);
    wr32(g, G_SKID_MUTE, 0x1E);
  }
  if (rd32(g, G_SKID_MUTE) == 0 && F(CAR_MODEL) != WRECK_MODEL)
    S(CAR_INPUT, F(CAR_INPUT) | 2);
  r0 = F(CAR_DRAW_POS);
  r1 = F(CAR_DRAW_POS + 4);
  r2 = F(CAR_DRAW_POS + 8);
  r3 = SPARKS;
  r4 = SPARK_COUNT - 1;
  r5 = 3;
  for (;;)
  {
    if (rd32(g, r3 + SPARK_LIFE) != 0)
    {
      r3 += 4 * SPARK_SIZE;
    }
    else      /* &5AF08 */
    {
      wr32(g, r3, r0);
      wr32(g, r3 + 4, r1);
      wr32(g, r3 + 8, r2);
      r6 = (uint32_t)rd32(g, G_SPARK_SEED);
      r7 = (uint32_t)rd32(g, G_SPARK_SEED + 4);
      r8 = r6 + ror(r7, r6);
      r6 = r7 ^ ror(r8, r6);
      r7 = r8 ^ ror(r6, r8);
      wr32(g, G_SPARK_SEED, (int32_t)r6);
      wr32(g, G_SPARK_SEED + 4, (int32_t)r7);
      ip = asr((int32_t)r6, 11) & 0xFFF;
      lr = asr((int32_t)r7, 11) & 0xFFF;
      ip = (ip + asr(ip, 2) + asr(ip, 3)) & ~3;
      lr = (lr + asr(lr, 2) + asr(lr, 3)) & ~3;
      sb = m12(cos_at(g, (uint32_t)lr), cos_at(g, (uint32_t)ip));
      sl = m12(cos_at(g, (uint32_t)lr), sin_at(g, (uint32_t)ip));
      fp = sin_at(g, (uint32_t)lr);
      k = (r4 & 1) ? 7 : 6;
      if ((r4 & 3) == 0)
        k = 8;
      sb = asr(sb ^ lr, k);
      sl = asr(sl ^ lr, k);
      fp = asr(fp ^ ip, k);
      ip = 0xA;
      if (rd32(g, A_5AFF8) == 1)
      {
        ip = r5 >= 2 ? 0x13C : 0x200;
        if (r5 == 2)
        {
          sb = asr(sb, 2);
          sl = asr(sl, 2);
        }
      }
      sb -= asr(F(CAR_VY), 11);
      sl += asr(F(CAR_VX), 11);
      fp += asr(F(CAR_VZ), 11);
      wr32(g, r3 + SPARK_V, sb);
      wr32(g, r3 + SPARK_V + 4, sl);
      wr32(g, r3 + SPARK_V + 8, fp);
      wr32(g, r3 + SPARK_LIFE, ip);
      r3 += SPARK_SIZE;
      if (--r5 < 0)
        return;
    }
    r4 -= 4;
    if (r4 < 0)
      return;
  }
}

/* &5DA10 (track-side part): aim the camera from the nearest track camera. */
static void trackside_camera(struct sr *g, uint32_t car)
{
  int32_t  r0;
  int32_t  r1;
  int32_t  r2;
  int32_t  r3;
  int32_t  r6;
  uint32_t r7;
  int32_t  r8;
  uint32_t sb;

  r0 = asr(F(CAR_X), 10);
  r1 = asr(F(CAR_Y), 10);
  r2 = asr(F(CAR_Z), 10);
  r6 = rd32(g, A_5A5D8);
  r7 = A_5A5DC;
  r8 = 0x100000;
  sb = r7;
  do
  {
    r3 = iabs(rd32(g, r7) - r0);
    if (r3 < iabs(rd32(g, r7 + 4) - r1))
      r3 = iabs(rd32(g, r7 + 4) - r1);
    if (r3 < iabs(rd32(g, r7 + 8) - r2))
      r3 = iabs(rd32(g, r7 + 8) - r2);
    if (r3 < r8)
    {
      r8 = r3;
      sb = r7;
    }
    r7 += 12;
  }
  while (--r6 >= 0);
  if (F(CAR_WRECK) != 0)
    sb = car + CAR_GEARS;
  r0 = shl(-(r0 - rd32(g, sb)), 2);
  r1 = shl(r1 - rd32(g, sb + 4), 2);
  r2 = shl(r2 - rd32(g, sb + 8), 2);
  /* STM to car+&46: ARM2 ignores the low address bits, so it lands at +&44. */
  S(CAR_CAM_VEC, r0);
  S(CAR_CAM_VEC + 4, r1);
  S(CAR_CAM_VEC + 8, r2);
  S(CAR_VIEW_ANG, car_angle(g, r0, r1, 0x5DD4C) & ~3);
  S(CAR_VIEW_ANG + 4, car_angle(g, r2, iabs(r0) + iabs(r1), 0x5DD7C) & ~3);
}

/* &5DA10: player keys for the camera, then the camera vector. */
static void player_input(struct sr *g, uint32_t car, int32_t lr)
{
  int32_t r3;
  int32_t r4;
  int32_t r5;
  int32_t r6;
  int32_t r7;
  int32_t r8;
  int32_t sb;
  int32_t sl;
  int32_t fp;

  r3 = F(CAR_CAM);
  r4 = F(CAR_CAM + 4);
  r5 = F(CAR_CAM + 8);
  if (F(CAR_WRECK) == 0)
  {
    if (g->key_state[lr != 2 ? IKEY_F1 : IKEY_F9])
      S(CAR_VIEW, 0);
    if (g->key_state[lr != 2 ? IKEY_F3 : IKEY_F11])
      S(CAR_VIEW, 2);
    if (g->key_state[lr != 2 ? IKEY_F2 : IKEY_F10])
      S(CAR_VIEW, 3);
    sb = F(CAR_VIEW);
    if (sb == 0)
      return;
    if (sb != 3 && g->tick)   /* zoom and orbit at the original's 10 Hz */
    {
      if (g->key_state[lr != 2 ? IKEY_F4 : IKEY_F12])
      {
        sb = F(CAR_ZOOM) - 2;
        if (sb <= 0)
          sb = 0x21;
        S(CAR_ZOOM, sb);
      }
      if (g->key_state[lr != 1 ? IKEY_RIGHT : IKEY_L] && !g->key_state[0x6A])
      {
        r3 += 0x50;
        if (r3 > TURN)
          r3 -= TURN;
      }
      if (g->key_state[lr != 1 ? IKEY_LEFT : IKEY_J])
      {
        r3 -= 0x50;
        if (r3 < 0)
          r3 += TURN;
      }
      if (g->key_state[lr != 1 ? IKEY_DOWN : IKEY_K] && !g->key_state[0x6A])
      {
        r4 -= 0x50;
        if (r4 < 0)
          r4 = 0;
      }
      if (g->key_state[lr != 1 ? IKEY_UP : IKEY_I])
      {
        r4 += 0x50;
        if (r4 > CAM_PITCH_MAX)
          r4 = CAM_PITCH_MAX;
      }
    }
  }
  S(CAR_CAM, r3);    /* &5DBC4 */
  S(CAR_CAM + 4, r4);
  S(CAR_CAM + 8, r5);
  if (F(CAR_VIEW) == 3)
  {
    trackside_camera(g, car);
    return;
  }
  r3 += asr(F(CAR_YAW), 10);
  if (r3 > TURN)
    r3 -= TURN;
  r3 &= ~3;
  sb = F(CAR_PITCH);
  if (sb > CAR_TURN / 2)
    sb -= CAR_TURN;
  sb = asr(sb, 10) & ~3;
  sl = F(CAR_CAM_PITCH);
  r5 = rate_step(g, 0x80) & ~3; /* slew a step, kept a table offset */
  if (sb > sl + r5)
    sb = sl + r5;
  if (sb < sl - r5)
    sb = sl - r5;
  S(CAR_CAM_PITCH, sb);
  r4 += sb;
  if (r4 < 0)
    r4 = 0;
  if (r4 > CAM_PITCH_MAX)
    r4 = CAM_PITCH_MAX;
  r8 = sin_at(g, (uint32_t)r4);
  fp = cos_at(g, (uint32_t)r4);
  r6 = m12(fp, sin_at(g, (uint32_t)r3));
  r7 = m12(fp, cos_at(g, (uint32_t)r3));
  sb = F(CAR_ZOOM);
  S(CAR_CAM_VEC, asr(sb * r6, 2));
  S(CAR_CAM_VEC + 4, asr(sb * r7, 2));
  S(CAR_CAM_VEC + 8, asr(sb * r8, 2));
}

/* Revs curve shared by throttle and brake: peaks at &8000 revs. */
static int32_t rev_power(int32_t lr)
{
  if (lr > 0x8000)
    lr = 0x8000 - (lr - 0x8000);
  lr += 0x2000;
  return lr < 0 ? 0 : lr;
}

/* Snap the heading to a multiple of 90 degrees when within w: &6000 at
 * 10 Hz, less a step at N Hz, or a step's turn could never leave it.
 */
static int32_t snap(int32_t r2, int32_t w)
{
  static const int32_t t[3] = { CAR_TURN / 4, CAR_TURN / 2, CAR_TURN * 3 / 4 };
  int32_t              fp;
  int                  i;

  if (r2 < w || r2 > CAR_TURN - w)
    return 0;
  for (i = 0; i < 3; i++)
  {
    fp = r2 - t[i];
    if (fp <= w && fp > -w)
      return t[i];
  }
  /* ponytail: when r2 - &438000 == -&6000 exactly, the original falls into
   * the literal pool at &5BF58 and its LDRDEQ clobbers x; not reproduced. */
  return r2;
}

/* &5BB20..&5BFDC: revs, steering, throttle and brake, heading. */
static void controls(struct sr *g, uint32_t car)
{
  int32_t  r1;
  int32_t  r2;
  int32_t  r3;
  int32_t  r4;
  int32_t  r8;
  int32_t  sb;
  int32_t  sl;
  int32_t  ip;
  int32_t  fp;
  int32_t  lr;
  uint32_t o;
  int32_t  d;

  r3 = rd32(g, G_SABOTAGE);
  if (r3 != 0 && asr(F(CAR_REVS), 6) + rd32(g, G_SABOTAGE_AT) == 0x384)
  {
    wr32(g, G_SABOTAGE, r3 - 1);
    bump(g, car);
  }
  r1 = F(CAR_INPUT);
  r2 = F(CAR_YAW);
  r3 = F(CAR_PITCH);
  r4 = F(CAR_ROLL);
  r8 = F(CAR_STEER);
  sb = F(CAR_SPEED);
  sl = F(CAR_SPEED2);

  /* Gear band: fp is the band's low speed, lr its top. */
  ip = sb;
  fp = F(CAR_GEARS + 12);
  lr = fp + 0x6000;
  for (o = CAR_GEARS + 8; ip <= fp; o -= 4)
  {
    lr = fp;
    if (o < CAR_GEARS)
    {
      fp = 0;
      ip = iabs(ip);
      break;
    }
    fp = F(o);
  }
  lr = asr(fp + lr, 1) - fp;
  ip -= fp;
  lr = arc_div(0xC00000, lr);
  S(CAR_RATIO, lr);
  S(CAR_REVS, asr(lr * ip, 9) + 0x2800);

  if (F(CAR_AIR) != 1)
  {
    fp = r4 - F(CAR_LAST_ROLL);
    if (fp > CAR_TURN / 2)
      fp = CAR_TURN - fp;
    if (fp < -CAR_TURN / 2)
      fp += CAR_TURN;
    /* Roll and heading rates, a frame's: each step's change summed into a
     * rate that lets a step's worth go, not a step's change times N, as
     * the roll from the ground's heights comes in jumps; times N, a jump
     * as a loop passes vertical tumbled a car that left the ground.
     */
    S(CAR_ROLL_RATE, F(CAR_ROLL_RATE) - rate_step(g, F(CAR_ROLL_RATE)) + fp);
    fp = r2 - F(CAR_LAST_YAW);
    if (fp > CAR_TURN / 2)
      fp = CAR_TURN - fp;
    if (fp < -CAR_TURN / 2)
      fp += CAR_TURN;
    S(CAR_YAW_RATE, F(CAR_YAW_RATE) - rate_step(g, F(CAR_YAW_RATE)) + fp);
  }
  S(CAR_LAST_ROLL, r4);
  S(CAR_LAST_YAW, r2);
  if (r1 & 0x40)
    S(CAR_GEARS + 12, 0x2000000);

  if (F(CAR_AIR) == 1 || F(CAR_WRECK) != 0)
    goto L5BE18;
  lr = 0x5000 - sb;
  if (lr < 0)
    lr = 0;
  fp = 0x41000 - sb;
  if (fp < 0)
    fp = 0;
  /* Per-frame changes come a step's worth at a time (rate_step); the
   * integer stats CAR_GRIP, CAR_ENGINE and CAR_NITRO, and the boost timer
   * CAR_TURBO, change only on 10 Hz ticks.
   */
  if (F(CAR_SURFACE) != SURF_LOOP_TOP && (r1 & 2))
  {
    r8 -= rate_step(g, asr(lr, 4) + 0x100 + asr(fp, 7));
    if (r8 >= 0)
      r8 = 0;
    if (g->tick)
      S(CAR_GRIP, F(CAR_GRIP) - 3);
  }
  ip = F(CAR_SURFACE) != SURF_LOOP_TOP ? 1 : 2;
  if (r1 & ip)
  {
    r8 += rate_step(g, asr(lr, 4) + 0x100 + asr(fp, 7));
    if (r8 < 0)
      r8 = 0;
    if (g->tick)
      S(CAR_GRIP, F(CAR_GRIP) - 3);
  }
  if (F(CAR_GEARS + 12) == 0x2000000)
  {
    sb -= rate_decay(g, sb, 2);
    goto L5BE18;
  }
  if (r1 & 4)     /* accelerate; the original adds &1800, then takes it off */
  {
    if (sb + 0x1800 >= 0)
    {
      lr = F(CAR_ENGINE) - 2;
      if (g->tick)
        S(CAR_ENGINE, lr);
      fp = asr(lr * 0x600, 15);
      lr = rev_power(F(CAR_REVS));
      d = 0;
      if (r1 & 0x10)
      {
        ip = F(CAR_NITRO) + (F(CAR_FREE) == 0 ? 4 : 3);
        if (g->tick)
          S(CAR_NITRO, ip > NITRO_FULL ? NITRO_FULL : ip);
        if (ip <= NITRO_FULL)
        {
          if (g->tick)
            S(CAR_ENGINE, F(CAR_ENGINE) - 3);
          lr += 0x1000;
          lr += asr(lr, 2);
          d = 0x200;
        }
      }
      lr = asr(fp * lr, 10);
      lr = F(CAR_RATIO) * lr;
      sb += rate_step(g, d + asr(lr, 15));
    }
    else
    {
      sb += rate_step(g, 0x1800);
    }
  }
  if (r1 & 8)     /* &5BD48: brake, with the same &1800 */
  {
    if (sb - 0x1800 < 0)
    {
      lr = F(CAR_ENGINE) - 2;
      if (g->tick)
        S(CAR_ENGINE, lr);
      fp = asr(lr * 0x600, 15);
      lr = rev_power(F(CAR_REVS));
      if (r1 & 0x10)
      {
        ip = F(CAR_NITRO) + 4;
        if (ip <= NITRO_FULL)
        {
          if (g->tick)
          {
            S(CAR_NITRO, ip);
            S(CAR_ENGINE, F(CAR_ENGINE) - 2);
          }
          lr += 0x2000;
          lr += asr(lr, 1);
        }
      }
      lr = fp * lr;
      fp += asr(lr, 13);
      sb -= rate_step(g, asr(fp, 3));
    }
    else
    {
      sb -= rate_step(g, 0x1800);
    }
  }
  if ((r1 & 0x20) && F(CAR_TURBO) == 0x40)
    S(CAR_TURBO, 0x3F);
  ip = F(CAR_TURBO);
  if (ip != 0 && ip <= 0x3F)
  {
    if (g->tick)
    {
      S(CAR_TURBO, ip - 1);
      S(CAR_ENGINE, F(CAR_ENGINE) - 0x1E);
    }
    sb += rate_step(g, sb >= 0 ? 0x1800 : -0x1400);
  }

L5BE18:
  S(CAR_INPUT, 0);
  fp = shl(rate_frame(g, sb - sl), 3);  /* acceleration over a frame */
  if (fp > 0x20000)
    fp = 0x20000;
  if (fp < -0x20000)
    fp = -0x20001;
  S(CAR_ACCEL, fp);
  if (F(CAR_AIR) != 1)
  {
    sb = asr(sb + sl, 1);
    sb -= rate_decay(g, sb, 6);
    sl = sb;
  }
  sb -= rate_decay(g, sb, 7);
  if (F(CAR_SURFACE) == SURF_GATE_X2)
    sb += rate_step(g, sb >= 0 ? 0x2800 : -0x2800);
  if (sb >= 0xA000 && F(CAR_SURFACE) == SURF_GATE_HALF)
    sb -= rate_step(g, 0x2800);
  S(CAR_LEAN, asr(r8, 2) * asr(sb, 2));
  if (r8 > 0)
    r8 -= rate_step(g, 0xF6);
  else if (r8 < 0)
    r8 += rate_step(g, 0xF6);
  if (iabs(r8) < rate_step(g, 0x200)) /* the dead zone is against a step's steering */
    r8 = 0;
  r8 -= rate_decay(g, r8, 4);
  lr = r8 * asr(sb, 8);
  r2 = wrap(r2 + rate_step(g, asr(lr, 5) + asr(lr, 6) + asr(F(CAR_SLIDE), 4)));
  if (r8 <= 0x1000 && r8 >= -0x1000)
    r2 = snap(r2, rate_step(g, 0x6000));
  S(CAR_YAW, r2);    /* &5BF70 */
  S(CAR_PITCH, r3);
  S(CAR_ROLL, r4);
  S(CAR_STEER, r8);
  S(CAR_SPEED, sb);
  S(CAR_SPEED2, sl);
  fp = F(CAR_BUMPED) - 1;
  if (fp >= 0 && g->tick)
    S(CAR_BUMPED, fp);
  wr32(g, G_LOOP, -1);
  fp = F(CAR_SURFACE);
  if ((fp == SURF_LOOP || fp == SURF_LOOP_TOP) && F(CAR_AIR) != 1)
  {
    /* Near vertical: a frame's window at any rate, as the pitch comes from
     * the ground's heights in jumps wider than a step's window would be.
     */
    sb = shl(iabs(sb), 2);
    if (iabs(r3 - CAR_TURN / 4) < sb || iabs(r3 - CAR_TURN * 3 / 4) <= sb)
      wr32(g, G_LOOP, 7);
  }
}

/* &5CE80: pitch and roll from the heights under the three probe points. */
static void surface_angles(struct sr *g, uint32_t car)
{
  int32_t r1;

  r1 = car_angle(g, asr(rd32(g, P_LEFT + 4) + rd32(g, P_RIGHT + 4), 1) - rd32(g, P_CENTRE + 4), 0x64, 0x5CECC);
  if (rd32(g, P_CENTRE) == SURF_LOOP_TOP)
  {
    if (r1 > TURN * 3 / 4)
      r1 = r1 - TURN * 3 / 4 + TURN / 4;
    if (r1 < TURN / 4)
      r1 = TURN * 3 / 4 - (TURN / 4 - r1);
  }
  S(CAR_PITCH, shl(r1, 10));
  r1 = car_angle(g, rd32(g, P_LEFT + 4) - rd32(g, P_RIGHT + 4), 0x78, 0x5CF2C);
  S(CAR_ROLL, shl(r1, 10));
}

static int is_jump(int32_t t)
{
  return t <= SURF_JUMP && t >= SURF_JUMP_LAST;
}

/* &5C3E4..&5C64C: probe the ground under the car centre and two wheels. */
static void probe_ground(struct sr *g, uint32_t car)
{
  int32_t r0;
  int32_t r1;
  int32_t r2;
  int32_t r6;
  int32_t r7;
  int32_t sb;
  int32_t sl;
  int32_t t;
  int     k;
  int     i;

  wr32(g, G_RETRY, 0);
L5C3EC:
  wr32(g, R_ANGLES, TURN - (int32_t)idx(F(CAR_YAW)));
  wr32(g, A_5D2B8, 0);
  wr32(g, A_5D2BC, 0);
  matrix(g);
  rotate(g, 0, 0x64, 0);
  r6 = rd32(g, R_POS);
  r7 = rd32(g, R_POS + 4);
  rotate(g, 0x3C, 0, 0);
  sb = rd32(g, R_POS);
  sl = rd32(g, R_POS + 4);
  r0 = asr(F(CAR_X), 10);
  r1 = asr(F(CAR_Y), 10);
  r2 = asr(F(CAR_Z), 10) + asr(F(CAR_VZ), 12);
  wr32(g, G_PROBE, r0);
  wr32(g, G_PROBE + 4, r1);
  wr32(g, G_PROBE + 8, r2);
  wr32(g, G_PROBE + 12, r6);
  wr32(g, G_PROBE + 16, r7);
  wr32(g, G_PROBE + 20, r2);
  wr32(g, G_PROBE + 24, sb);
  wr32(g, G_PROBE + 28, sl);
  wr32(g, G_PROBE + 32, r2);
  world_probe(g, r0, r1, r2);
  t = rd32(g, PROBE_TYPE);
  if (t == SURF_LOOP_TOP && rd32(g, G_RETRY) == 0 && F(CAR_SURFACE) == SURF_LOOP && F(CAR_VZ) <= 0)
  {
    S(CAR_Y, F(CAR_LAST_Y));
    wr32(g, G_RETRY, G_RETRY); /* STR PC */
    goto L5C3EC;
  }
  if (t == SURF_LOOP && rd32(g, G_RETRY) == 0 && F(CAR_SURFACE) == SURF_LOOP_TOP && F(CAR_VZ) >= 0)
  {
    S(CAR_Y, F(CAR_LAST_Y));
    wr32(g, G_RETRY, 0x5C544);
    goto L5C3EC;
  }
  wr32(g, P_CENTRE, t);
  wr32(g, P_CENTRE + 4, rd32(g, PROBE_H));
  world_probe(g, r0 + sb - r6, r1 + sl - r7, r2);
  wr32(g, P_RIGHT, rd32(g, PROBE_TYPE));
  wr32(g, P_RIGHT + 4, rd32(g, PROBE_H));
  world_probe(g, r0 - sb - r6, r1 - sl - r7, r2);
  wr32(g, P_LEFT, rd32(g, PROBE_TYPE));
  wr32(g, P_LEFT + 4, rd32(g, PROBE_H));
  if (F(CAR_FREE) == 0)
  {
    for (i = 0; i < 3; i++)
      if (rd32(g, P_LEFT + (uint32_t)i * 8) <= SURF_LIFT)
        wr32(g, P_LEFT + (uint32_t)i * 8, 0);
  }
  switch (rd32(g, G_TYPE))
  {
  case TERRAIN_COUNTRY:
    k = 1;
    break;
  case TERRAIN_DESERT:
    k = 0;
    break;
  default:
    k = 2;
    break;
  }
  for (i = 0; i < 3; i++)
    if (rd32(g, P_LEFT + (uint32_t)i * 8) == 1)
      wr32(g, P_LEFT + (uint32_t)i * 8 + 4, asr(rd32(g, P_LEFT + (uint32_t)i * 8 + 4), k));
}

/* ----- grip at N Hz ----- */

/* The grip test asks how far the velocity must change in a frame: at 10 Hz
 * the new velocity (x, y) less last frame's (lx, ly). At N Hz that is the
 * change in the target velocity over a step, scaled to a frame, plus what
 * the last step left unmet, which a shorter step does not shrink. g->grip
 * keeps each car's last target, the velocity its step ended with and
 * whether the grip test ran in it; without them there is no history.
 */
/* The car record's number, below CAR_COUNT (the last is the camera), or CAR_COUNT or more for none. */
static uint32_t record(uint32_t car)
{
  return (car - CAR_RECORDS) / CAR_SIZE;
}

static struct grip *grip_of(struct sr *g, uint32_t car)
{
  uint32_t i;

  i = record(car);
  return i < CAR_COUNT ? &g->grip[i] : NULL;
}

static int32_t grip_change(struct sr *g,
                           uint32_t   car,
                           int32_t    x,
                           int32_t    y,
                           int32_t    lx,
                           int32_t    ly)
{
  struct grip  none;
  struct grip *k;
  int32_t dx;
  int32_t dy;

  k = grip_of(g, car);
  if (k == NULL)
    k = &none;
  if (k == &none || k->ran != 1 || k->vx != lx || k->vy != ly)
  {
    k->tx = lx;
    k->ty = ly;
  }
  dx = iabs(rate_frame(g, x - k->tx) + k->tx - lx);
  dy = iabs(rate_frame(g, y - k->ty) + k->ty - ly);
  k->tx = x;
  k->ty = y;
  k->ran = 2;
  return dx > dy ? dx : dy;
}

/* &5BFE0..&5C818: move the car, in 1 or 8 substeps. */
static void move(struct sr *g, uint32_t car)
{
  int32_t r1;
  int32_t r2;
  int32_t r3;
  int32_t r4;
  int32_t r5;
  int32_t r6;
  int32_t r7;
  int32_t r8;
  int32_t sb;
  int32_t sl;
  int32_t fp;
  int32_t ip;
  int32_t lr;
  int32_t t;

  for (;;)
  {
    if (F(CAR_AIR) < 1 && F(CAR_MODEL) != PARKED_MODEL)
    {
      if (F(CAR_FREE) != 0 && F(CAR_BUMPED) != 0)
        goto L5C140;
      sb = asr(F(CAR_SPEED), 9); /* velocity from heading and speed */
      r2 = (int32_t)idx(F(CAR_YAW));
      r3 = (int32_t)idx(F(CAR_PITCH));
      r4 = m12(sb, cos_at(g, (uint32_t)r2));
      r5 = m12(sb, sin_at(g, (uint32_t)r2));
      r6 = sb * sin_at(g, (uint32_t)r3);
      r7 = cos_at(g, (uint32_t)r3);
      r4 *= r7;
      r5 *= r7;
      if (g->hz != ORIG_HZ)  /* finer: a step's change is less than the original's rounding */
      {
        sl = F(CAR_SPEED);
        r4 = (int32_t)((int64_t)sl * cos_at(g, (uint32_t)r2) * r7 >> 21);
        r5 = (int32_t)((int64_t)sl * sin_at(g, (uint32_t)r2) * r7 >> 21);
        r6 = (int32_t)((int64_t)sl * sin_at(g, (uint32_t)r3) >> 9);
      }
      S(CAR_VX, r4);
      S(CAR_VY, r5);
      S(CAR_VZ, r6);
      goto L5C140;
    }
    if (rd32(g, G_LOOP) < 0)   /* &5C0AC: airborne tumble */
    {
      r2 = rate_step(g, rd32(g, G_TYPE) == TERRAIN_LUNAR ? 0x2800 : 0xA000);
      r1 = F(CAR_PITCH);
      if (r1 > CAR_TURN / 4)
        r2 = -r2;
      if (r1 > CAR_TURN * 3 / 4)
        r2 = -r2;
      S(CAR_PITCH, wrap(r1 + r2));
      r2 = F(CAR_SURFACE);
      if (r2 == SURF_BANK)
      {
        r2 = 0;
        S(CAR_ROLL_RATE, 0);
      }
      S(CAR_YAW_RATE, r2);
      S(CAR_ROLL, wrap(F(CAR_ROLL) + rate_step(g, F(CAR_ROLL_RATE))));
      S(CAR_YAW, wrap(F(CAR_YAW) + rate_step(g, F(CAR_YAW_RATE))));
    }
L5C140:
    if (F(CAR_MODEL) == PARKED_MODEL || rd32(g, G_LOOP) >= 0)
      goto L5C36C;
    S(CAR_SKID, 0);
    lr = F(CAR_SQUASH);
    lr -= rate_decay(g, lr, 2);
    S(CAR_SQUASH, lr);
    r7 = F(CAR_SLIDE);
    S(CAR_SLIDE, r7 - rate_decay(g, r7, 2));
    if (F(CAR_AIR) > 0)
      goto L5C36C;
    /* Grip: blend the velocity towards the last frame's when sliding. */
    r2 = F(CAR_VX);
    r3 = F(CAR_VY);
    r4 = F(CAR_LAST_VX);
    r5 = F(CAR_LAST_VY);
    r6 = iabs(r2 - r4);
    r7 = iabs(r3 - r5);
    if (r7 > r6)
      r6 = r7;
    if (g->hz != ORIG_HZ)
      r6 = grip_change(g, car, r2, r3, r4, r5);
    r8 = asr(0x20000 - iabs(F(CAR_ACCEL)), 8);
    sl = F(CAR_GRIP);
    r7 = asr(r8 * sl, 9) + shl(sl, 2);
    r7 += asr(r7 * lr, 9);
    sl = F(CAR_SURFACE);
    if (sl == SURF_NONE)
      r7 = asr(r7, 2);
    if (sl == SURF_BANK)
      r7 = shl(r7, 3);
    if (sl == SURF_SLIPPERY)
      r7 = asr(r7, 6);
    if (sl == SURF_GATE_X2 || sl == SURF_GATE_HALF)
      r7 = shl(r7, 2);
    r8 = rd32(g, G_TYPE);
    if (r8 == TERRAIN_LUNAR)
      r7 -= asr(r7, 2);
    if (r8 == TERRAIN_ARCTIC)
      r7 -= asr(r7, 3);
    r6 = r7 - shl(r6, 2);
    if (r6 >= 0)
      goto L5C36C;
    r6 = asr(-r6, 5);
    r8 = r6 + 0x14000;
    if (r8 > 0x1E000)
      r8 = 0x1E000;
    r6 = r8 + asr(r6, 5);
    if (r6 > 0x20000)
      r6 = 0x20000;
    wr32(g, A_5CF48, r6);
    sl = r6 - 0x15400;
    if (sl < 0)
      sl = 0;
    ip = rate_blend(g, r6, 0x20000); /* last frame's share, kept a step */
    if (g->hz != ORIG_HZ)  /* weights in 1/256s lose ~1/256 a blend: too much every step */
    {
      r4 = (int32_t)(((int64_t)(0x20000 - ip) * r2 + (int64_t)ip * r4) >> 17);
      r5 = (int32_t)(((int64_t)(0x20000 - ip) * r3 + (int64_t)ip * r5) >> 17);
    }
    else
    {
      r8 = asr(0x20000 - ip, 9);
      ip = asr(ip, 9);
      r4 = asr(r8 * r2 + ip * r4, 8);
      r5 = asr(r8 * r3 + ip * r5, 8);
    }
    r6 = asr(r6, 9);
    S(CAR_VX, r4);
    S(CAR_VY, r5);
    r7 = shl(r6, 4) - 0xA00;
    S(CAR_SKID, r7 < 0 ? 0 : r7);
    sl = asr(sl, 10);
    fp = sl * F(CAR_STEER);
    ip = sl * F(CAR_YAW_RATE);
    fp += asr(ip, 5);
    if (F(CAR_SURFACE) == SURF_SLIPPERY)
    {
      fp += ip > 0 ? 0x50000 : -0x50000;
      fp += asr(ip, 3);
    }
    if (fp > 0x200000)
      fp = 0x200000;
    if (fp < -0x200000)
      fp = -0x200001;
    wr32(g, A_5CF4C, fp);
    S(CAR_SLIDE, F(CAR_SLIDE) + rate_step(g, fp));
    if (F(CAR_PITCH) == 0)
    {
      r1 = car_angle(g, asr(r5, 4), asr(r4, 4), 0x5C2F4);
      r3 = r1 - asr(F(CAR_YAW), 10);
      if (r3 < 0)
        r3 += TURN;
      r3 = cos_at(g, (uint32_t)(r3 & ~3));
      r1 &= ~3;
      r2 = asr(asr(F(CAR_VX), 4) * cos_at(g, (uint32_t)r1) + asr(F(CAR_VY), 4) * sin_at(g, (uint32_t)r1), 11);
      if (r3 < 0)
      {
        r3 = -r3;
        r2 = -r2;
      }
      r4 = F(CAR_SPEED);
      r4 -= rate_step(g, asr(r3 * asr(r4 - r2, 4), 10));
      r4 -= rate_decay(g, r4, 6);
      S(CAR_SPEED, r4);
    }
L5C36C:
    r1 = F(CAR_X);
    r2 = F(CAR_Y);
    r4 = F(CAR_VX);
    r5 = F(CAR_VY);
    r6 = r4 - asr(r4, 2);
    r7 = r5 - asr(r5, 2);
    if (rd32(g, G_LOOP) < 0)
    {
      r1 -= rate_step(g, r7);
      r2 += rate_step(g, r6);
      r4 -= rate_decay(g, r4, 8);
      r5 -= rate_decay(g, r5, 8);
    }
    else
    {
      r1 -= rate_step(g, asr(r7, 3));
      r2 += rate_step(g, asr(r6, 3));
      r4 -= rate_decay(g, r4, 11);
      r5 -= rate_decay(g, r5, 11);
    }
    if (F(CAR_AIR) >= 1 && is_jump(F(CAR_SURFACE)))
    {
      r4 -= rate_decay(g, r4, 7);
      r5 -= rate_decay(g, r5, 7);
    }
    S(CAR_VX, r4);
    S(CAR_VY, r5);
    S(CAR_X, r1);
    S(CAR_Y, r2);

    probe_ground(g, car);

    /* &5C650: height against the ground. */
    S(CAR_SINK, 0);
    t = rd32(g, P_CENTRE);
    S(CAR_SURFACE, t);
    r6 = F(CAR_VZ);
    r3 = F(CAR_Z) + rate_step(g, r6 - asr(r6, 2));
    r7 = shl(-rd32(g, P_CENTRE + 4), 10);
    if (t != SURF_LOOP_TOP)
    {
      r8 = rd32(g, G_LOOP) < 0 ? 0xB000 : 0x160000;
      if (t == SURF_BUMP)
        r8 = 0x1000;
      r8 = t == SURF_BANK ? r7 - 0x14000 : r7 - r8;
      lr = rd32(g, G_TYPE) == TERRAIN_LUNAR ? 0x4000 : 0x10000;
      if (F(CAR_AIR) >= 1 && is_jump(F(CAR_SURFACE)))
        lr += asr(lr, 1);
      lr = rate_step(g, lr);  /* gravity */
      if (r3 >= r8)
      {
        S(CAR_SINK, r7 - r3);
        r3 = r7;
        S(CAR_AIR, F(CAR_AIR) - 1);
        S(CAR_Z, r3);
        S(CAR_VZ, r6);
        surface_angles(g, car);
        goto L5C7B0;
      }
      else
      {
        S(CAR_AIR, 1);
        r6 += lr;
      }
      S(CAR_Z, r3);
      S(CAR_VZ, r6);
    }
    else      /* &5C718: on a loop's upper half */
    {
      if (rd32(g, G_LOOP) >= 0 && F(CAR_AIR) != 1)
        r8 = r7 + 0x160000;
      else
        r8 = r7 + 0xB000;
      if (r3 <= r8)
        r3 = r7;
      else
        r6 += rate_step(g, 0x10000);
      S(CAR_Z, r3);
      S(CAR_VZ, r6);
      if (r3 == r7)
        surface_angles(g, car);
      r2 = F(CAR_SPEED);
      if (r2 <= 0x10000 && r2 >= -0x10000 && F(CAR_AIR) != 1)
      {
        S(CAR_AIR, 1);
        S(CAR_Z, F(CAR_Z) + 0x20000);
        S(CAR_VZ, F(CAR_VZ) + 0x10000);
      }
    }

L5C7B0:
    t = rd32(g, P_CENTRE);
    if (t == SURF_LOOP_TOP || t == SURF_LOOP)
    {
      r1 = shl(F(CAR_SPEED), 3);
      r1 -= asr(r1, 2);
      r3 = asr(r1 * 0x51, 10);
      r3 = cos_at(g, idx(F(CAR_YAW))) * r3;
      S(CAR_X, F(CAR_X) + rate_step(g, asr(r3, rd32(g, G_LOOP) < 0 ? 12 : 15)));
    }
    r2 = rd32(g, G_LOOP) - 1;  /* &5C80C */
    if (r2 < 0)
      break;
    wr32(g, G_LOOP, r2);
  }
}

/* &5CF84: crash sequence step; sb is the wreck counter. */
static void crash(struct sr *g, uint32_t car, int32_t sb)
{
  int32_t r1;

  if (F(CAR_MODEL) == PARKED_MODEL)
    return;
  S(CAR_VIEW, 3);
  if (sb == 1)
  {
    S(CAR_MODEL, WRECK_MODEL);
    S(CAR_AIR, 1);
    S(CAR_VZ, -0x40001);
    S(CAR_FREE, 1);
    S(CAR_GEARS, asr(F(CAR_X) - shl(F(CAR_VY), 3), 10)); /* the track camera's point, over the gears */
    S(CAR_GEARS + 4, asr(F(CAR_Y) + shl(F(CAR_VX), 3), 10));
    S(CAR_GEARS + 8, asr(F(CAR_Z) - 0x100000, 10));
  }
  S(CAR_WRECK, sb + 1);
  r1 = F(CAR_SPEED);
  r1 -= asr(r1, 6);
  if (iabs(r1) < 0x3C00)
    r1 = 0;
  S(CAR_SPEED, r1);
  S(CAR_SPEED2, r1);
  S(CAR_STEER, 0x20000);
  if (sb + 1 <= 0x14)
    sparks(g, car, sb);
}

static int is_wall(int32_t r4)
{
  return r4 == SURF_HAMMER || (r4 <= -11 && r4 >= SURF_BOX);
}

/* &5C81C..&5CCE0: walls, crashes, gravity on slopes and landing. */
static void collide(struct sr *g, uint32_t car)
{
  int32_t r1;
  int32_t r2;
  int32_t r3;
  int32_t r4;
  int32_t r5;
  int32_t r7;
  int32_t r8;
  int32_t sb;
  int32_t lr;
  int32_t d;
  int     i;

  if (F(CAR_GEARS + 12) == 0x2000000)
    S(CAR_WRECK, 0);
  sb = F(CAR_WRECK);
  if (sb != 0 && g->tick) /* the wreck counter counts 10 Hz frames */
    crash(g, car, sb);
  r4 = F(CAR_SURFACE);   /* &5C868 */
  lr = (r4 == SURF_BANK_EDGE || r4 == SURF_BANK || r4 == SURF_JUMP - 1) ? 0x40000 : 0x100000;
  lr += shl(rate_step(g, iabs(F(CAR_SPEED))), 3);  /* a step's travel */
  if (F(CAR_FREE) == 0 || F(CAR_SURFACE) == SURF_LIFT)
    lr = 0x200000;
  if (lr > 0x200000)
    lr = 0x200000;
  if ((int64_t)F(CAR_SINK) + lr < 0 || is_wall(r4))
    goto L5CA1C;
  r4 = rd32(g, P_LEFT);
  if (is_wall(r4))
    goto L5CA1C;
  r4 = rd32(g, P_RIGHT);
  if (is_wall(r4))
    goto L5CA1C;
  if (F(CAR_AIR) == 1) /* &5C974: steps up or down at the wheels */
    goto L5CB34;
  r4 = 0;
  for (i = 0; i < 2; i++)
  {
    d = rd32(g, i == 0 ? P_RIGHT + 4 : P_LEFT + 4) - rd32(g, P_CENTRE + 4);
    if (d > 0x800)
      goto L5CA1C;
    if (d < -0x780)
    {
      S(CAR_X, F(CAR_X) - rate_step(g, F(CAR_VY)));
      S(CAR_Y, F(CAR_Y) + rate_step(g, F(CAR_VY)));
      goto L5CB34;
    }
  }
  goto L5CB34;

L5CA1C:       /* hit a wall: bounce back to last frame's position */
  if (F(CAR_AIR) == 1 && (int64_t)rd32(g, P_CENTRE + 4) + asr(F(CAR_Z), 10) < 0)
    goto L5CB34;
  if (r4 == SURF_HAMMER)
    bump(g, car);
  r2 = F(CAR_VX);
  r3 = F(CAR_VY);
  r7 = F(CAR_X);
  r8 = F(CAR_Y);
  if (r4 != -12)
  {
    r8 = F(CAR_LAST_Y);
    r2 = -r2;
  }
  if (r4 != -11)
  {
    r7 = F(CAR_LAST_X);
    r3 = -r3;
  }
  S(CAR_VX, r2);
  S(CAR_VY, r3);
  S(CAR_X, r7);
  S(CAR_Y, r8);
  S(CAR_Z, F(CAR_LAST_Z));
  r2 = iabs(r2);
  if (r2 < iabs(r3))
    r2 = iabs(r3);
  if (r4 == -12 || r4 == -11)
  {
    r2 = asr(r2, 1);
    r2 -= asr(r2, 2);
  }
  if (r2 >= 0x64000)
    bump(g, car);
  if (r4 == SURF_SQUARE && F(CAR_Z) <= -0x200000 && F(CAR_Z) >= -0x1F00000)
    bump(g, car);
  S(CAR_PITCH, 0);
  S(CAR_ROLL, 0);
  sb = F(CAR_SPEED);
  S(CAR_SPEED, 0);
  S(CAR_SPEED2, 0);
  S(CAR_YAW, F(CAR_LAST_YAW));
  if (iabs(sb) > 0x3C00)
    sparks(g, car, F(CAR_LAST_YAW));

L5CB34:
  if (F(CAR_AIR) == 1)
    return;
  r5 = F(CAR_SPEED);
  r1 = rd32(g, G_TYPE) == TERRAIN_COUNTRY ? 6 : 5;
  for (i = 0; i < 3; i++)
    if (rd32(g, P_LEFT + (uint32_t)i * 8) == 1)
      r5 -= rate_decay(g, r5, r1);
  r2 = sin_at(g, idx(F(CAR_PITCH)));
  r5 += rate_step(g, rd32(g, G_TYPE) == TERRAIN_LUNAR ? asr(r2, 2) : r2);
  S(CAR_SPEED, r5);
  if (rd32(g, P_CENTRE) == SURF_BANK)
  {
    r2 = asr(sin_at(g, idx(F(CAR_ROLL))) * F(CAR_SPEED), 12);
    S(CAR_YAW, F(CAR_YAW) - rate_step(g, asr(0x2AF * r2, 10)));
  }
  if (F(CAR_AIR) != 0) /* &5CBFC: take-off from a ramp */
    return;
  r1 = F(CAR_VZ);
  if (r1 >= 0x10000)
    S(CAR_SQUASH, 0x400);
  if (r1 >= 0x50000)
  {
    r2 = F(CAR_PITCH);
    if (r2 > CAR_TURN / 2)
      r2 = CAR_TURN - r2;
    if (r2 <= 0x20000)
    {
      r2 = ~(asr(r1, 1) - asr(r1, 3));
      S(CAR_VZ, r2);
      r3 = F(CAR_SURFACE) == SURF_NONE ? 0x4B000 : 0x80000;
      if (iabs(r2) >= r3)
        bump(g, car);
      S(CAR_PITCH, 0x520000);
      S(CAR_AIR, 1);
      S(CAR_ROLL_RATE, asr(F(CAR_ROLL_RATE), 1));
      S(CAR_YAW_RATE, asr(F(CAR_YAW_RATE), 1));
      if (F(CAR_FREE) != 0)
        S(CAR_INPUT, 1);
    }
  }
  r2 = F(CAR_LAST_ROLL);   /* &5CCB8: upside down */
  if (r2 >= CAR_TURN / 4 && r2 <= CAR_TURN * 3 / 4)
    bump(g, car);
}

/* &5CCE4..&5CE70: view angles, camera and the car's display-list entry. */
static void draw(struct sr *g, uint32_t car)
{
  int32_t r1;
  int32_t r2;
  int32_t r3;
  int32_t r4;
  int32_t r5;
  int32_t r6;
  int32_t r7;
  int32_t r8;
  int32_t sb;
  int32_t sl;
  int32_t fp;
  int32_t ip;
  int32_t lr;

  r1 = (int32_t)idx(F(CAR_YAW));
  r2 = (int32_t)idx(wrap(F(CAR_PITCH) - F(CAR_ACCEL)));
  r3 = (int32_t)idx(wrap(F(CAR_ROLL) + asr(F(CAR_LEAN), 10)));
  r4 = asr(F(CAR_X), 10);
  r5 = asr(F(CAR_Y), 10);
  r6 = asr(F(CAR_Z), 10);
  ip = (F(CAR_MODEL) == PARKED_MODEL ? 0x300 : 0x80) - asr(F(CAR_SQUASH), 4);
  r6 -= asr(cos_at(g, (uint32_t)r2) * ip, 12);
  sb = sin_at(g, (uint32_t)r2);
  r5 += asr(ip * (sb * cos_at(g, (uint32_t)r1)), 24);
  r4 -= asr(ip * (sb * sin_at(g, (uint32_t)r1)), 24);
  lr = F(CAR_VIEW);
  if (lr == 0)
  {
    S(CAR_VIEW_ANG, r1);
    S(CAR_VIEW_ANG + 4, r2);
    S(CAR_VIEW_ANG + 8, r3);
    S(CAR_VIEW_POS, r4);
    S(CAR_VIEW_POS + 4, r5);
    S(CAR_VIEW_POS + 8, r6);
  }
  r7 = TURN - r1 - TURN / 4;
  if (r7 < 0)
    r7 += TURN;
  S(CAR_DRAW, r7);
  S(CAR_DRAW + 4, r3);
  S(CAR_DRAW + 8, TURN - r2);
  S(CAR_DRAW_POS, r4);
  S(CAR_DRAW_POS + 4, r5);
  S(CAR_DRAW_POS + 8, r6);
  if (lr != 0)
  {
    r7 = lr != 2 ? F(CAR_VIEW_ANG) : F(CAR_CAM);
    r8 = lr != 2 ? F(CAR_VIEW_ANG + 4) : F(CAR_CAM + 4);
    sb = F(CAR_CAM + 8);
    sl = r4 + asr(F(CAR_CAM_VEC), 2);
    fp = r5 - asr(F(CAR_CAM_VEC + 4), 2);
    ip = r6 - asr(F(CAR_CAM_VEC + 8), 2);
    if (lr == 2)
    {
      r7 += shl(asr(F(CAR_LAST_YAW), 12), 2);
      if (r7 > TURN)
        r7 -= TURN;
      r8 += F(CAR_CAM_PITCH);
      if (r8 < 0)
        r8 = 0;
      if (r8 > CAM_PITCH_MAX)
        r8 = CAM_PITCH_MAX;
    }
    if (ip <= 0x400 && ip > -100)
      ip = -101;
    wr32(g, A_5CE7C, ip);
    S(CAR_VIEW_ANG, r7);
    S(CAR_VIEW_ANG + 4, r8);
    S(CAR_VIEW_ANG + 8, sb);
    S(CAR_VIEW_POS, sl);
    S(CAR_VIEW_POS + 4, fp);
    S(CAR_VIEW_POS + 8, ip);
  }
  if (rd32(g, A_5ACA8) != 1) /* &5CE24 */
    world_insert(g, F(CAR_DRAW), F(CAR_DRAW + 4), F(CAR_DRAW + 8), F(CAR_DRAW_POS), F(CAR_DRAW_POS + 4), asr(F(CAR_Z), 10),
                 0, 0, rd32(g, A_5ACA8), F(CAR_MODEL), 0x5CE70);
}

/* &5BA60: add the car to this frame's list for car_collide, the first
 * car of a frame starting the list afresh.
 */
static void listed(struct sr *g, uint32_t car)
{
  uint32_t p;

  wr32(g, G_TYPE, rd32(g, G_TERRAIN));
  if (rd32(g, C_COLLIDED) == 0)
  {
    wr32(g, C_COLLIDED, 0x5BA7C); /* STR PC */
    wr32(g, NCARS, -1);
    wr32(g, G_LIST_END, rd32(g, G_LIST));
  }
  p = (uint32_t)rd32(g, G_LIST_END);
  wr32(g, p, (int32_t)(car + CAR_X));
  wr32(g, G_LIST_END, (int32_t)(p + 4));
  wr32(g, NCARS, rd32(g, NCARS) + 1);
}

void car_update(struct sr *g, uint32_t car, int32_t ai, int32_t player)
{
  struct grip *k;

  if (record(car) < CAR_COUNT)
    g->ahead[record(car)].slow = 0;
  listed(g, car);
  wr32(g, G_CAR, (int32_t)car);
  wr32(g, G_AI, ai);
  if (ai != 1)
    player_input(g, car, player);

  S(CAR_LAST_X, F(CAR_X)); /* &5BAB4: keep last frame's position */
  S(CAR_LAST_Y, F(CAR_Y));
  S(CAR_LAST_Z, F(CAR_Z));
  S(CAR_LAST_VX, F(CAR_VX));
  S(CAR_LAST_VY, F(CAR_VY));
  if (rd32(g, G_SOUND) != 1)
  {
    controls(g, car);
    move(g, car);
    collide(g, car);
  }
  k = grip_of(g, car);
  if (k != NULL)    /* the history is good for the next step if the grip test ran */
  {
    k->vx = F(CAR_VX);
    k->vy = F(CAR_VY);
    k->ran = k->ran == 2;
  }
  draw(g, car);
}

/* The angles and position, +&58..+&6C, change on the car's ticks; between
 * them it is drawn moved on, so that what is drawn, the camera, the engine
 * sounds and bumps with the players' cars all see it move smoothly. On a
 * tick it is put back where its last tick left it, unless something else
 * (a bump, a reset) moved it since, which holds it there.
 */
void car_step10(struct sr *g,
                uint32_t   car,
                int32_t    ai,
                int32_t    player,
                int32_t    k)
{
  struct ahead *a;
  int     i;
  int32_t hz;
  int32_t d;
  int32_t v;

  if (record(car) >= CAR_COUNT)
  {
    car_update(g, car, ai, player);
    return;
  }
  a = &g->ahead[record(car)];
  for (i = 0; i < 6; i++)
    if (F(CAR_YAW + 4 * i) != a->shown[i])
      break;
  if (i < 6 || !a->slow)
  {
    for (i = 0; i < 6; i++)
    {
      a->at[i] = F(CAR_YAW + 4 * i);
      a->move[i] = 0;
    }
  }
  if (g->tick)
  {
    for (i = 0; i < 6; i++)
      S(CAR_YAW + 4 * i, a->at[i]);
    hz = g->hz;
    g->hz = ORIG_HZ;
    car_update(g, car, ai, player);
    g->hz = hz;
    for (i = 0; i < 6; i++)
    {
      d = F(CAR_YAW + 4 * i) - a->at[i];
      if (i < 3 && d > CAR_TURN / 2)
        d -= CAR_TURN;
      if (i < 3 && d < -CAR_TURN / 2)
        d += CAR_TURN;
      a->move[i] = d;
      a->at[i] = F(CAR_YAW + 4 * i);
      a->shown[i] = a->at[i];
    }
    /* ponytail: a move this far is a reset to the track, not driving; a
     * finer test would ask the reset code
     */
    if (iabs(a->move[3]) > 0x400000 || iabs(a->move[4]) > 0x400000)
      for (i = 0; i < 6; i++)
        a->move[i] = 0;
  }
  else
  {
    for (i = 0; i < 6; i++)
    {
      v = a->at[i] + (int32_t)((int64_t)a->move[i] * k / (g->hz / ORIG_HZ));
      if (i < 3)
        v = wrap(v);
      S(CAR_YAW + 4 * i, v);
      a->shown[i] = v;
    }
    listed(g, car);
    wr32(g, G_CAR, (int32_t)car);
    draw(g, car);
  }
  a->slow = 1;
}

/* Is the car list entry (a car + &64) one of car_step10's? */
static int slow(struct sr *g, uint32_t car)
{
  uint32_t i;

  i = record(car);
  return i < CAR_COUNT && g->ahead[i].slow;
}

/* &5AFFC: move the sparks and add each live one to the display list. */
static void particles(struct sr *g)
{
  uint32_t ip;
  int32_t  fp;
  int32_t  r2;
  int32_t  r3;
  int32_t  r4;
  int32_t  r5;
  int32_t  r6;
  int32_t  r7;
  int32_t  r8;
  int32_t  sb;
  uint32_t u6;
  uint32_t u7;
  uint32_t u8;
  int32_t  a0;
  int32_t  a1;
  int32_t  a2;

  /* The sparks move, age and tumble on 10 Hz ticks; between them they are
   * drawn where they are, tumbling with the random numbers they would draw.
   */
  r2 = rd32(g, G_SKID_MUTE) - 1;
  if (r2 >= 0 && g->tick)
    wr32(g, G_SKID_MUTE, r2);
  u6 = (uint32_t)rd32(g, G_SPARK_SEED);
  u7 = (uint32_t)rd32(g, G_SPARK_SEED + 4);
  ip = SPARKS;
  for (fp = SPARK_COUNT - 1; fp >= 0; fp--, ip += SPARK_SIZE)
  {
    sb = rd32(g, ip + SPARK_LIFE);
    if (sb <= 0)
      continue;
    r3 = rd32(g, ip);
    r4 = rd32(g, ip + 4);
    r5 = rd32(g, ip + 8);
    r6 = rd32(g, ip + SPARK_V);
    r7 = rd32(g, ip + SPARK_V + 4);
    r8 = rd32(g, ip + SPARK_V + 8);
    r2 = (fp & 1) ? 4 : 3;  /* model: spark sizes, 7 and 8 for crash debris */
    if ((fp & 3) == 0)
      r2 = 5;
    if (sb > 0xB)
      r2 = 7;
    else if (sb == 0xB)
      sb = 1;
    if (sb > 0x140)
      r2 = 8;
    else if (sb == 0x140)
      sb = 1;
    if (sb < 4)
      r2 = 5;
    if (g->tick)
    {
      r3 += r6;
      r4 += r7;
      r5 += r8;
      r8 += 0xA;  /* gravity, bounce off the ground */
      if (r5 > 0)
        r8 = -r8;
      sb -= 1;
      wr32(g, ip, r3);
      wr32(g, ip + 4, r4);
      wr32(g, ip + 8, r5);
      wr32(g, ip + SPARK_V + 8, r8);
      wr32(g, ip + SPARK_LIFE, sb);
    }
    u8 = u6 + ror(u7, u6);
    u6 = u7 ^ ror(u8, u6);
    u7 = u8 ^ ror(u6, u8);
    if (g->tick)
    {
      wr32(g, G_SPARK_SEED, (int32_t)u6);
      wr32(g, G_SPARK_SEED + 4, (int32_t)u7);
    }
    a0 = (int32_t)(u6 & 0xFFF);
    a1 = (int32_t)(u7 & 0xFFF);
    a0 = a0 + asr(a0, 2) + asr(a0, 3);
    a1 = a1 + asr(a1, 2) + asr(a1, 3);
    a2 = a0 - a1;
    if (a2 < 0)
      a2 += TURN;
    world_insert(g, a0 & ~3, a1 & ~3, a2 & ~3, r3, r4, r5, 0, 0, sb, r2, 0x5B114);
  }
  if (!g->tick)
    return;
  r2 = 1 - rd32(g, V_WARN); /* flash colour for the next frame */
  wr32(g, V_WARN, r2);
  wr32(g, V_DOT, r2 == 0 ? 0x99 : 0xFF);
}

/* New velocity for car a after hitting car b (&5D5B0, &5D6B0); p is a car's +&64. */
static int32_t clamp_v(int32_t v)
{
  if (v > 0x100000)
    v = 0x100000;
  if (v < -0x100000)
    v = -0x100001;
  return v;
}

/* &5D3C0: push two touching cars apart and swap their velocities. a and b
 * are car records; the car list at &5D808 points at their +&64 (x). (ax, ay, az) is
 * where a was before this frame's earlier pairs moved it: the ARM keeps it in
 * registers across the inner loop.
 */
static void bump_pair(struct sr *g,
                      uint32_t   a,
                      uint32_t   b,
                      int32_t    ax,
                      int32_t    ay,
                      int32_t    az)
{
  int32_t  lr;
  int32_t  ip;
  int32_t  r3;
  int32_t  r4;
  int32_t  r5;
  int32_t  r6;
  int32_t  r7;
  int32_t  r8;
  int32_t  sb;
  int32_t  d;
  uint32_t s;
  uint32_t o;
  int      pass;
  int      far;

  lr = (rd32(g, a + CAR_MODEL) == PARKED_MODEL || rd32(g, b + CAR_MODEL) == PARKED_MODEL) ? 0x600000 : 0x200000;
  r4 = shl(ax, 3);
  r5 = shl(ay, 3);
  r6 = shl(az, 3);
  r7 = shl(rd32(g, b + CAR_X), 3);
  r8 = shl(rd32(g, b + CAR_Y), 3);
  sb = shl(rd32(g, b + CAR_Z), 3);
  /* Step both back along their velocities until they overlap (&5D400):
   * a step's travel at a time, so a frame's at 10 Hz.
   */
  for (ip = 8;;)
  {
    if (iabs(r7 - r4) <= lr && iabs(r8 - r5) <= lr && iabs(sb - r6) <= lr)
      break;
    r4 -= rate_step(g, rd32(g, a + CAR_VY));
    r5 += rate_step(g, rd32(g, a + CAR_VX));
    r6 += rate_step(g, rd32(g, a + CAR_VZ));
    r7 -= rate_step(g, rd32(g, b + CAR_VY));
    r8 += rate_step(g, rd32(g, b + CAR_VX));
    sb += rate_step(g, rd32(g, b + CAR_VZ));
    if (--ip < 0)
      return;
  }
  /* Then move the faster (or the computer) car until they separate. */
  if (rd32(g, a + CAR_FREE) == 0)
    far = rd32(g, b + CAR_SPEED) > rd32(g, a + CAR_SPEED);
  else if (rd32(g, b + CAR_FREE) == 0)
    far = rd32(g, a + CAR_SPEED) > rd32(g, b + CAR_SPEED);
  else
    far = 1;
  for (ip = 0x20;;)
  {
    d = far ? 1 : -1;    /* a quarter frame's travel, at any rate: a distance to part by */
    r4 += d * asr(rd32(g, a + CAR_VY), 2);
    r5 -= d * asr(rd32(g, a + CAR_VX), 2);
    r6 -= d * asr(rd32(g, a + CAR_VZ), 2);
    r7 += d * asr(rd32(g, b + CAR_VY), 2);
    r8 -= d * asr(rd32(g, b + CAR_VX), 2);
    sb -= d * asr(rd32(g, b + CAR_VZ), 2);
    d = far ? shl(lr, 1) : lr;
    if (iabs(r7 - r4) > d || iabs(r8 - r5) > d || iabs(sb - r6) > d)
      break;
    if (--ip < 0)
      break;
  }
  wr32(g, a + CAR_BUMP_POS, asr(r4, 3));
  wr32(g, a + CAR_BUMP_POS + 4, asr(r5, 3));
  wr32(g, a + CAR_BUMP_POS + 8, asr(r6, 3));
  wr32(g, b + CAR_BUMP_POS, asr(r7, 3));
  wr32(g, b + CAR_BUMP_POS + 4, asr(r8, 3));
  wr32(g, b + CAR_BUMP_POS + 8, asr(sb, 3));
  wr32(g, C_RERUN, 0);
L5D564:
  for (pass = 0; pass < 2; pass++)
  {
    s = pass ? b : a; /* the car that moves */
    o = pass ? a : b; /* the other car */
    if (rd32(g, s + CAR_FREE) == 0)
      continue;
    if (rd32(g, s + CAR_BUMPED) != 0 && iabs(rd32(g, s + CAR_SPEED)) > iabs(rd32(g, o + CAR_SPEED)))
      continue;
    r3 = rd32(g, s + CAR_BUMP_POS);
    r4 = rd32(g, s + CAR_BUMP_POS + 4);
    r5 = rd32(g, s + CAR_BUMP_POS + 8);
    wr32(g, s + CAR_X, r3);
    wr32(g, s + CAR_Y, r4);
    wr32(g, s + CAR_Z, r5);
    wr32(g, s + CAR_LAST_X, r3);
    wr32(g, s + CAR_LAST_Y, r4);
    wr32(g, s + CAR_LAST_Z, r5);
    r3 = rd32(g, o + CAR_LAST_VX);  /* the other car's velocity last frame */
    r4 = rd32(g, o + CAR_LAST_VY);
    r5 = iabs(rd32(g, s + CAR_VX) - r3);
    r6 = iabs(rd32(g, s + CAR_VY) - r4);
    ip = r5 < r6 ? r6 : r5;
    if (ip < 0xC800)
    {
      r3 += asr(r3, 2);
      r4 += asr(r4, 2);
    }
    if (ip >= 0x96000 && rd32(g, G_KILLER) != 1)
    {
      wr32(g, a + CAR_FREE, 1);
      wr32(g, b + CAR_FREE, 1);
      if (pass)
      {
        r6 = rd32(g, C_RERUN);
        wr32(g, C_RERUN, 1);
        if (r6 == 0)
          goto L5D564;
        wr32(g, b + CAR_WRECK, rd32(g, b + CAR_WRECK) <= 1 ? 1 : 2);
        wr32(g, a + CAR_WRECK, rd32(g, a + CAR_WRECK) <= 1 ? 1 : 2);
      }
    }
    if (rd32(g, G_KILLER) == 1)
    {
      r3 = shl(r3, 1);
      r4 = shl(r4, 1);
    }
    wr32(g, s + CAR_VX, clamp_v(r3));
    wr32(g, s + CAR_VY, clamp_v(r4));
    if (ip >= 0x19000)
      sparks(g, s, 0);
  }
  wr32(g, a + CAR_BUMPED, 2);
  wr32(g, b + CAR_BUMPED, 2);
}

void car_collide(struct sr *g)
{
  uint32_t list;
  int32_t  n;
  int32_t  i;
  int32_t  j;
  uint32_t a;
  uint32_t b;
  int32_t  r4;
  int32_t  r5;
  int32_t  r6;
  int32_t  hz;

  list = (uint32_t)rd32(g, G_LIST);
  n = rd32(g, NCARS);
  for (i = 0; i <= n; i++)
  {
    a = (uint32_t)rd32(g, list + (uint32_t)i * 4) - CAR_X;
    r4 = rd32(g, a + CAR_X);
    r5 = rd32(g, a + CAR_Y);
    r6 = rd32(g, a + CAR_Z);
    for (j = 0; j <= n; j++)
    {
      b = (uint32_t)rd32(g, list + (uint32_t)j * 4) - CAR_X;
      if (a == b || rd32(g, b + CAR_BUMPED) == 2)
        continue;
      if (iabs(rd32(g, b + CAR_X) - r4) > 0x100000 || iabs(rd32(g, b + CAR_Y) - r5) > 0x100000 ||
          iabs(rd32(g, b + CAR_Z) - r6) > 0x100000)
        continue;
      if (!slow(g, a) || !slow(g, b))
      {
        bump_pair(g, a, b, r4, r5, r6);
      }
      else if (g->tick)   /* two 10 Hz cars bump as at 10 Hz, on their ticks */
      {
        hz = g->hz;
        g->hz = ORIG_HZ;
        bump_pair(g, a, b, r4, r5, r6);
        g->hz = hz;
      }
    }
  }
  particles(g);
}

/* Sideways offset of `other` (a car list entry, at +&64) as seen from the
 * position (x, y), with the matrix of &5D2C8 already built.
 */
static int32_t side(struct sr *g, uint32_t other, int32_t x, int32_t y)
{
  rotate(g, asr(rd32(g, other) - x, 10), asr(rd32(g, other + 4) - y, 10), 0);
  return rd32(g, R_POS + 4);
}

/* &5D830: the nearest two other cars, by the larger of |dx| and |dy|, sorted
 * into the one on the left (*l) and the one on the right (*r) of `car`, for
 * the radar arrows. A slot is 0 when no car is on that side.
 */
void car_nearest(struct sr *g, uint32_t car, uint32_t *l, uint32_t *r)
{
  uint32_t me;
  int32_t  x;
  int32_t  y;
  int32_t  best;
  int32_t  next;
  uint32_t a;
  uint32_t b;
  int      i;
  uint32_t e;
  int32_t  d;
  int32_t  sa;
  int32_t  sb;

  me = car + CAR_X;
  x = rd32(g, me);
  y = rd32(g, me + 4);
  best = 0x800000;
  next = best;
  a = 0;
  b = 0;
  for (i = 0; i < 6; i++)
  {
    e = (uint32_t)rd32(g, V_CARS + (uint32_t)i * 4);
    if (e == me)
      continue;
    d = iabs(rd32(g, e) - x);
    if (d < iabs(rd32(g, e + 4) - y))
      d = iabs(rd32(g, e + 4) - y);
    if (d <= best)
    {
      best = d;
      a = e;
    }
  }
  for (i = 0; i < 6; i++)
  {
    e = (uint32_t)rd32(g, V_CARS + (uint32_t)i * 4);
    if (e == me || e == a)
      continue;
    d = iabs(rd32(g, e) - x);
    if (d < iabs(rd32(g, e + 4) - y))
      d = iabs(rd32(g, e + 4) - y);
    if (d <= next)
    {
      next = d;
      b = e;
    }
  }
  *l = 0;
  *r = 0;
  if (a == 0)
    return;
  wr32(g, R_ANGLES, asr(rd32(g, car + CAR_YAW), 12) * 4);
  wr32(g, A_5D2B8, 0);
  wr32(g, A_5D2BC, 0);
  matrix(g);
  sa = side(g, a, x, y);
  a -= CAR_X;
  if (b == 0)
  {
    if (sa > 0)
      *l = a;
    else
      *r = a;
    return;
  }
  sb = side(g, b, x, y);
  b -= CAR_X;
  if (sa > 0 && sb > 0)
  {
    *l = sa < sb ? a : b;
  }
  else if (sa <= 0 && sb <= 0)
  {
    *r = sa > sb ? a : b;
  }
  else if (sa > 0)
  {
    *l = a;
    *r = b;
  }
  else
  {
    *l = b;
    *r = a;
  }
}
