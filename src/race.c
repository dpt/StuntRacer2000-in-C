/* race.c -- race frame (Control &6F77C-&6F8CC), one-player path */

#include "race.h"
#include <stddef.h>
#include <string.h>
#include "car.h"
#include "fixmath.h"
#include "addr.h"
#include "hud.h"
#include "mem.h"
#include "model.h"
#include "sound.h"
#include "view.h"
#include "world.h"


/* car_reset's `which` for every car. */
#define ALL_CARS 0xFF

static void car_reset(struct sr *g, int32_t full, int32_t which);

static uint32_t car_at(struct sr *g, int32_t slot)
{
  return (uint32_t)rd32(g, R_CARS + 4 * (uint32_t)slot);
}

/* &6F904/&6F934: a human player's distance, counted in place of the update. */
static void count(struct sr *g, int32_t slot, uint32_t total)
{
  if (rd32(g, R_FROZEN) != 1)
    wr32(g, total, rd32(g, total) + rate_step(g, rd32(g, car_at(g, slot) + CAR_SPEED)));
}

static void step(struct sr *g, int32_t slot, int32_t ai, int32_t player);

static void human(struct sr *g, int32_t slot, int32_t view)
{
  if (slot != 0xFF)
    step(g, slot, slot == view ? 0 : 1, 0);
}

/* &24868: forget the objects inserted last frame and empty the depth-sort list. */
static void world_restart(struct sr *g)
{
  wr32(g, M_FREE, rd32(g, M_FREE_START));
  wr32(g, M_SLOTS, rd32(g, M_SLOTS_START));
  wr32(g, S_COUNT, rd32(g, S_COUNT_START));
  model_sort_reset(g);
}

/* pn% (&6EEC8): FNk's entrant browser, one frame from the camera car (the
 * seventh, Qf%!24): the six cars are placed without moving, then the camera,
 * then the scene with no dashboard. The bank flip and its wait (C% = 1,
 * &6EF90) are the platform's. It runs on the front end's clocks, not
 * the race's, so the car code steps as at 10 Hz.
 */
void race_view(struct sr *g, uint32_t cam)
{
  int32_t hz;
  int32_t slot;

  hz = g->hz;
  g->hz = ORIG_HZ;
  g->tick = 1;
  wr32(g, cam + CAR_VIEW, 2);
  wr32(g, G_SOUND, 1);
  world_restart(g);
  wr32(g, C_COLLIDED, 0);
  for (slot = 0; slot < 6; slot++)
    car_update(g, car_at(g, slot), 1, 0);
  wr32(g, A_5ACA8, 1);
  car_update(g, cam, 0, 0);
  wr32(g, A_5ACA8, 0);
  /* ponytail: r2-r5 are left over from the car code; with +&18 = 2 only the radar flag counts */
  view_draw(g, cam, 0, 0, 0, 0, 0);
  g->hz = hz;
}

/* Car_code &5AD88 (Da%, vector 12): model `type` alone, turned by `angle`,
 * drawn with no sky into a 160 x 128 window at `screen`. The camera stands
 * further off as `shift` grows. The return address &5ADD0 goes to
 * world_insert as the original's BL leaves it. The sky pattern (R10, unused
 * with &2499C set) is the &100000 world_insert leaves there.
 */
void race_model(struct sr *g,
                uint32_t   screen,
                int32_t    type,
                int32_t    angle,
                int32_t    shift)
{
  g->tick = 1;  /* the front end's clock: its ball turns each frame */
  wr32(g, S_NOSKY, 1);
  world_restart(g);
  world_insert(g, angle & ~3, 0, 0, 0x100000, 0x100000, 0, 0, 0, 0, type, 0x5ADD0);
  model_scene(g, screen, 0, 0x154, 0, 0x100000, 0x100000 - (0x201 << shift), -(0x101 << shift), 0x100000, 0x9F,
              0x7F);
  wr32(g, S_NOSKY, 0);
}

/* Does the car in `slot` step at 10 Hz? */
static int slow(struct sr *g, int32_t slot)
{
  if (g->hz == ORIG_HZ)
    return 0;
  if (slot != rd32(g, R_P1) && slot != rd32(g, R_P2))
    return 1;
  return rd8(g, REC_HZ) == 0;
}

/* The car in `slot` takes its race step. */
static void step(struct sr *g, int32_t slot, int32_t ai, int32_t player)
{
  int32_t n;

  n = g->hz / ORIG_HZ;
  if (slow(g, slot))  /* R_FRAMES has counted this step */
    car_step10(g, car_at(g, slot), ai, player, (rd32(g, R_FRAMES) + n - 1) % n);
  else
    car_update(g, car_at(g, slot), ai, player);
}

void race_frame(struct sr *g)
{
  int32_t slot;
  int32_t view;

  world_restart(g);
  wr32(g, C_COLLIDED, 0);
  for (slot = 5; slot >= 0; slot--)
  {
    wr32(g, R_SLOT, slot);
    if (slot == rd32(g, R_P1))
    {
      count(g, slot, R_DIST1);
      continue;
    }
    if (slot == rd32(g, R_P2))
    {
      count(g, slot, R_DIST2);
      continue;
    }
    if (rd32(g, R_ACTIVE + 4 * (uint32_t)slot) == 0)
      continue;
    step(g, slot, slot == rd32(g, R_VIEW) ? 0 : 1, 0);
  }
  view = rd32(g, R_VIEW);
  if (view == 6)
  {
    /* &6F9E8: split screen, each player's keys move its own camera.
     * [&7BDD8] = 1 (the second player leads) updates player 2 first.
     */
    if (rd32(g, D_P2_LEADS) == 1)
    {
      step(g, rd32(g, R_P2), 0, 2);
      step(g, rd32(g, R_P1), 0, 1);
    }
    else
    {
      step(g, rd32(g, R_P1), 0, 1);
      step(g, rd32(g, R_P2), 0, 2);
    }
    car_collide(g);
    /* &6FA74: the top half for player 1 and the bottom for player 2,
     * with the small dashboard. The flip waits are the platform's.
     */
    view_draw(g, car_at(g, rd32(g, R_P1)), 1, (uint32_t)rd32(g, A_6FC48), rd32(g, R_RADAR), rd32(g, R_R4), rd32(g, R_R5));
    model_sort_reset(g);
    view_draw(g, car_at(g, rd32(g, R_P2)), 2, (uint32_t)rd32(g, A_6FC48), rd32(g, R_RADAR + 4), rd32(g, R_R4), rd32(g, R_R5));
    return;
  }
  if (rd32(g, D_P2_LEADS) == 1)   /* &6F964 */
  {
    human(g, rd32(g, R_P2), view);
    human(g, rd32(g, R_P1), view);
  }
  else
  {
    human(g, rd32(g, R_P1), view);
    human(g, rd32(g, R_P2), view);
  }
  car_collide(g);
  /* The 10 Hz limiter and the wait for the flip (&6F870-&6F8A8) are the
   * platform's job.
   */
  view_draw(g, car_at(g, view), 0, (uint32_t)rd32(g, R_DASH), rd32(g, R_RADAR), rd32(g, R_R4), rd32(g, R_R5));
}


/* RISC OS INKEY with a negative number: is internal key `key` down? */
static int inkey(struct sr *g, int key)
{
  return g->key_state[key] != 0;
}

/* Edge-triggered toggle of the pause flag [&75054] on `key`, with the key's
 * last state in [&751F0]. Returns the flag.
 */
static int32_t toggle(struct sr *g, int key)
{
  int32_t old;
  int32_t paused;

  paused = rd32(g, R_FROZEN);
  if (!inkey(g, key))
  {
    wr32(g, R_TOGGLE_HELD, 0);
    return paused;
  }
  old = rd32(g, R_TOGGLE_HELD);
  wr32(g, R_TOGGLE_HELD, 0xFF);
  if (old == 0)
  {
    paused = 1 - paused;
    wr32(g, R_FROZEN, paused);
  }
  return paused;
}

/* &75200: the keys read once a frame. Escape on its own asks to quit
 * ([&7504C] = &FE). In a race P pauses; in a replay the keys pick a camera
 * into [&75050] and the pause has its own controls.
 */
static void race_keys(struct sr *g)
{
  static const struct
  {
    uint8_t key;
    uint8_t cam;
  } cams[] = { { IKEY_1, 0 }, { IKEY_2, 1 }, { IKEY_3, 2 }, { IKEY_4, 3 }, { IKEY_5, 4 }, { IKEY_6, 5 }, { IKEY_7, 6 } };
  int     k;
  size_t  i;
  int32_t shift;

  wr32(g, R_CAMERA, 0xFF);
  if (inkey(g, IKEY_ESCAPE))
  {
    for (k = 1; k < 0x7F; k++)
      if (k != IKEY_ESCAPE && inkey(g, k))
        break;
    if (k == 0x7F)
      wr32(g, R_EXIT, 0xFE);
  }
  if (rd32(g, R_LIVE) != 0)
  {
    toggle(g, IKEY_P);
    return;
  }
  for (i = 0; i < sizeof cams / sizeof cams[0]; i++)
    if (inkey(g, cams[i].key))
      wr32(g, R_CAMERA, cams[i].cam);
  if (toggle(g, IKEY_SPACE) != 1)
    return;
  shift = inkey(g, IKEY_SHIFT) ? 2 : 0;
  if (inkey(g, IKEY_LEFT_ALT))
    wr32(g, R_CAMERA, 0xB + shift);
  if (inkey(g, IKEY_RIGHT_ALT))
    wr32(g, R_CAMERA, 0xC + shift);
}

/* &75674: start a new (bits, frames) step in a recording: the last step's
 * frames are d, the new one waits on &FF &FF. A full buffer (&FFC bytes a
 * slot from [&75090]) notes its slot in [&7505C] and keeps the last step.
 */
static void record_step(struct sr *g,
                        uint32_t   slot,
                        uint32_t  *p,
                        int32_t    d,
                        int32_t    bits,
                        int32_t    now)
{
  if (*p - ((uint32_t)rd32(g, R_STREAMS) + (slot << 12)) >= 0xFFC)
  {
    wr32(g, R_STREAM_FULL, (int32_t)slot);
    return;
  }
  wr8(g, *p + 1, (uint8_t)d);
  *p += 2;
  wr8(g, *p, (uint8_t)bits);
  wr8(g, *p + 1, 0xFF);
  wr8(g, *p + 2, 0xFF);
  wr32(g, R_STREAM_POS + slot * 4, (int32_t)*p);
  wr32(g, R_STEP_START + slot * 4, now);
}

/* &7557C: the input driver's common tail for player p (0 or 1) in `slot`:
 * bit &40 once the player's laps are done, then the bits go on the
 * player's recording for the instant replay. The serial link's stream
 * ([&75070] = slot) is not ported.
 */
static int32_t device(struct sr *g, int p, uint32_t slot)
{
  int32_t  bits;
  uint32_t at;
  int32_t  d;
  int32_t  now;

  bits = g->race_input[p];
  if (rd32(g, R_LAPS + (uint32_t)p * 4) >= rd32(g, R_TRACK_LAPS))
    bits |= 0x40;
  if (rd32(g, R_LIVE) == 1 || rd32(g, R_INPUT_PLAYING) != 1)
    return bits;
  now = rd32(g, R_FRAMES);
  at = (uint32_t)rd32(g, R_STREAM_POS + slot * 4);
  d = now - rd32(g, R_STEP_START + slot * 4);
  if (rd8(g, at) != bits)
    record_step(g, slot, &at, d, bits, now);
  if (d >= 0xFF)
    record_step(g, slot, &at, d, bits, now);
  wr8(g, at + 1, (uint8_t)(d + 1));
  return bits;
}

/* ----- recordings at N Hz ----- */

/* The computer cars' streams are 10 Hz, as in every original file, and
 * their cars step at 10 Hz (car_step10), so they keep to their lines. The
 * players' streams, recorded every race step, are at the rate in the byte
 * &7BCD2: 0 for 10 Hz, as in every original file. A recording whose
 * players' streams are 10 Hz plays them at 10 Hz too, so the tracks'
 * demos play exactly as at 10 Hz. In memory the length [&7BDF0] counts
 * race steps; in a file, steps at the players' rate.
 */

/* The players' streams' rate. */
static int32_t rec_hz(struct sr *g)
{
  return rd8(g, REC_HZ) != 0 ? rd8(g, REC_HZ) : ORIG_HZ;
}

/* A stream's (bits, steps) pairs hold for their count of race steps.
 * Rescaled, each pair ends at its old end time scaled and rounded, so the
 * stream keeps its timing as a whole; counts past 255 split into more
 * pairs of the same bits. A stream that no longer fits its &FFC bytes is
 * cut short: returns the steps it still holds then, otherwise -1.
 */
static int64_t restream(struct sr *g, uint32_t at, int32_t from, int32_t to)
{
  uint8_t  in[STREAM_SIZE];
  uint32_t n;
  int64_t  t;
  int64_t  done;
  int64_t  kept;
  uint32_t o;
  uint32_t i;
  int64_t  d;
  int32_t  w;

  for (n = 0; n + 2 <= STREAM_SIZE && rd8(g, at + n) != 0xFF; n += 2)
  {
    in[n] = rd8(g, at + n);
    in[n + 1] = rd8(g, at + n + 1);
  }
  t = 0;
  done = 0;
  kept = 0;
  o = 0;
  for (i = 0; i < n; i += 2)
  {
    t += in[i + 1];
    d = (t * to + from / 2) / from - done;
    done += d;
    if (d == 0)
      continue;  /* rounded to no time: race_inputs would hold it a step */
    do
    {
      if (o + 2 > 0xFFC)
        goto full;
      w = d > 0xFF ? 0xFF : (int32_t)d;
      wr8(g, at + o, in[i]);
      wr8(g, at + o + 1, (uint8_t)w);
      o += 2;
      kept += w;
      d -= w;
    }
    while (d > 0);
  }
  kept = -1;
full:
  wr8(g, at + o, 0xFF);
  wr8(g, at + o + 1, 0xFF);
  return kept;
}

void race_rescale(struct sr *g)
{
  int32_t  from;
  int32_t  to;
  uint32_t i;
  int32_t  s;
  int64_t  kept;

  from = rec_hz(g);
  to = g->hz;
  wr32(g, D_FRAMES, (int32_t)(((int64_t)rd32(g, D_FRAMES) * to + from / 2) / from));
  if (from == ORIG_HZ || from == to)
    return;
  for (i = 0; i < 2; i++)
  {
    s = rd32(g, D_SLOT1 + i * 4);  /* the players' slots */
    if (s < 0 || s >= 6)
      continue;
    if (i == 1 && (rd32(g, D_PLAYERS) != 2 || s == rd32(g, D_SLOT1)))
      continue;  /* no player 2, or player 1's stream, rescaled already */
    kept = restream(g, D_STREAMS + (uint32_t)s * STREAM_SIZE, from, to);
    if (kept >= 0 && kept < rd32(g, D_FRAMES))
      wr32(g, D_FRAMES, (int32_t)kept);  /* end with the inputs it kept */
  }
  wr8(g, REC_HZ, (uint8_t)(to == ORIG_HZ ? 0 : to));
}

int32_t race_rec_length(struct sr *g)
{
  return (int32_t)(((int64_t)rd32(g, D_FRAMES) * rec_hz(g) + g->hz / 2) / g->hz);
}

/* &753F0: this frame's control bits for every car into &75074. The computer
 * cars play back streams of (bits, frames) byte pairs from [&750C0 + slot*4];
 * [&750A8 + slot*4] is the frame of the last step. The players' bits come
 * from the input driver (&7555C); here the platform supplies them in
 * race_input.
 */
static void race_inputs(struct sr *g, int32_t play)
{
  int32_t  now;
  int32_t  ip;
  uint32_t p;
  int32_t  at;
  int32_t  bits;
  int32_t  wait;

  wr32(g, R_INPUT_PLAYING, play);
  now = rd32(g, R_FRAMES);
  /* the input driver's devices (&7555C: key tables, joystick, mouse) are
   * the platform's, which supplies race_input; its tail is device()
   */
  if (rd32(g, R_LIVE) != 0)
  {
    if (rd32(g, D_P2_LEADS) == 0 && rd32(g, R_INPUTS) != 1)
      wr32(g, R_KEYS + 4, device(g, 1, (uint32_t)rd32(g, R_P2_STREAM)));
    wr32(g, R_KEYS, device(g, 0, (uint32_t)rd32(g, R_P1_STREAM)));
    if (rd32(g, D_P2_LEADS) != 0)
      wr32(g, R_KEYS + 4, device(g, 1, (uint32_t)rd32(g, R_P2_STREAM)));
  }
  if (rd32(g, R_INPUT_PLAYING) == 1)
  {
    for (ip = 5; ip >= 0; ip--)
    {
      p = (uint32_t)rd32(g, R_STREAM_POS + (uint32_t)ip * 4);
      if (rd32(g, R_ACTIVE + (uint32_t)ip * 4) != 1)
        continue;
      at = now;
      if (slow(g, ip))  /* a 10 Hz stream, in 10 Hz frames, read on ticks */
      {
        if (!g->tick)
          continue;
        at = rate_step(g, now);
      }
      bits = rd8(g, p);
      wait = rd8(g, p + 1);
      if (bits != 0xFF && (wait == 0 || rd32(g, R_STEP_START + (uint32_t)ip * 4) + wait <= at))
      {
        wr32(g, R_STEP_START + (uint32_t)ip * 4, at);
        p += 2;
        wr32(g, R_STREAM_POS + (uint32_t)ip * 4, (int32_t)p);
        bits = rd8(g, p);
      }
      wr32(g, R_BITS + (uint32_t)ip * 4, bits == 0xFF ? 0 : bits);
    }
  }
  if (rd32(g, R_LIVE) != 0 && rd32(g, R_INPUTS) != 0)
  {
    wr32(g, R_BITS + (uint32_t)rd32(g, R_P1_STREAM) * 4, rd32(g, R_KEYS));
    if (rd32(g, R_INPUTS) != 1)
      wr32(g, R_BITS + (uint32_t)rd32(g, R_P2_STREAM) * 4, rd32(g, R_KEYS + 4));
  }
}

/* &6F618: add a tenth of a second to the lap time digits at `t`
 * (bytes m m : s s : t, as digit values).
 */
static void time_tick(struct sr *g, uint32_t t)
{
  static const struct
  {
    uint8_t at;
    uint8_t base;
  } d[] = { { 6, 10 }, { 4, 10 }, { 3, 6 }, { 1, 10 }, { 0, 6 } };
  size_t i;
  int    v;

  for (i = 0; i < sizeof d / sizeof d[0]; i++)
  {
    v = rd8(g, t + d[i].at) + 1;
    if (v < d[i].base)
    {
      wr8(g, t + d[i].at, (uint8_t)v);
      return;
    }
    wr8(g, t + d[i].at, 0);
  }
}

/* &6EFC4: zero the lap time digits of player `which` (1 or 2, 0 for both). */
static void time_clear(struct sr *g, int32_t which)
{
  static const uint8_t at[] = { 0, 1, 3, 4, 6 };
  size_t               i;

  for (i = 0; i < sizeof at; i++)
  {
    if (which == 1 || which == 0)
      wr8(g, A_6F00C + at[i], 0);
    if (which == 2 || which == 0)
      wr8(g, A_6F014 + at[i], 0);
  }
}

/* &70FA4: race position of player p, once each time the car reaches a
 * checkpoint or the line. Progress is 6 per lap plus one per checkpoint.
 */
static void position(struct sr *g, int32_t p)
{
  int32_t  slot;
  uint32_t car;
  int32_t  prog;
  int      i;
  int32_t  rank;

  if (rd32(g, R_RANKED) == 0)
    return;
  slot = rd32(g, R_P1 + (uint32_t)p * 4);
  car = car_at(g, slot);
  if (rd32(g, car + CAR_ON_GATE) == 1)
    return;
  wr32(g, car + CAR_ON_GATE, 1);
  prog = rd32(g, R_LAPS + (uint32_t)p * 4) * 6;
  for (i = 0; i < 5; i++)
    prog += rd8(g, R_GATES + (uint32_t)p * 8 + (uint32_t)i) >> 7;
  prog += 1;
  wr32(g, car + CAR_PROGRESS, prog);
  rank = 1;
  for (i = 5; i >= 0; i--)
    if (i != slot && rd32(g, car_at(g, i) + CAR_PROGRESS) >= prog)
      rank++;
  wr32(g, car + CAR_RANK, rank);
}

/* &70F0C: the lap is done. Keep the best lap and its time digits, then start
 * the next lap.
 */
static void lap_done(struct sr *g, int32_t p, int32_t more)
{
  int32_t  t;
  int32_t  best;
  uint32_t src;
  uint32_t dst;
  int      i;

  t = rd32(g, R_LAP_TIME + (uint32_t)p * 4);
  best = rd32(g, R_BEST + (uint32_t)p * 4);
  if (t <= best || best == 0)
  {
    wr32(g, R_BEST + (uint32_t)p * 4, t);
    src = (uint32_t)rd32(g, R_TIME_TEXT + (uint32_t)p * 4);
    dst = (uint32_t)rd32(g, R_BEST_TEXT + (uint32_t)p * 4) + 1;
    for (i = 7; i >= 0; i--)
      wr8(g, dst + (uint32_t)i, rd8(g, src + (uint32_t)i));
  }
  wr32(g, R_LAP_TIME + (uint32_t)p * 4, 0);
  wr8(g, R_GATE_TEXT + (uint32_t)p * 4 + 1, 0);
  time_clear(g, p + 1);
  wr32(g, R_LAP_FLASH + (uint32_t)p * 4, rate_frames(g, 150));
  if (more)
    position(g, p);
}

/* &70D5C: player p's car is on the line. A lap counts once all five
 * checkpoints are passed.
 */
static void line(struct sr *g, int32_t p)
{
  uint32_t gate;
  int      i;
  int32_t  laps;
  int32_t  total;
  uint32_t car;
  int32_t  r4;

  wr32(g, R_MORE_LAPS, 0);
  gate = R_GATES + (uint32_t)p * 8;
  for (i = 4; i >= 0; i--)
    if (rd8(g, gate + (uint32_t)i) != 0xFF)
    {
      position(g, p);
      return;
    }
  wr32(g, gate, 0);
  wr32(g, gate + 4, 0);
  snd_attach(g, rd32(g, R_CHANNEL) + 4, "Lap"); /* &70B50 */
  snd_control(g, rd32(g, R_CHANNEL) + 4, -15, rd32(g, R_LAP_PITCH + (uint32_t)p * 4), -1);
  laps = rd32(g, R_LAPS + (uint32_t)p * 4) + 1;
  wr32(g, R_LAPS + (uint32_t)p * 4, laps);
  total = rd32(g, R_TRACK_LAPS);
  if (laps < total)
  {
    wr32(g, R_MORE_LAPS, 1);
    wr8(g, R_LAPS_TEXT + (uint32_t)p * 4 + 1, (uint8_t)(total - laps));
    wr32(g, R_LAPS_FLASH + (uint32_t)p * 4, rate_frames(g, 40));
    lap_done(g, p, rd32(g, R_MORE_LAPS) == 1);
    return;
  }
  if (laps == total)
  {
    car = car_at(g, rd32(g, R_P1 + (uint32_t)p * 4));
    wr32(g, car + CAR_VIEW, 2);
    r4 = rd32(g, R_PLAYERS);
    if (r4 == 2)
    {
      /* &70E1C: the register keeps whatever was loaded last */
      r4 = rd32(g, car_at(g, rd32(g, R_P1 + (uint32_t)(1 - p) * 4)) + 0xFC);
      if (r4 != 0)
      {
        r4 = R_END_TIMER;
        wr32(g, R_END_TIMER, rate_frames(g, 45));
      }
    }
    if (rd32(g, R_R4 + (uint32_t)p * 4) == 0)
    {
      wr32(g, R_R4 + (uint32_t)p * 4, r4);
      snd_attach(g, rd32(g, R_CHANNEL) + 4, "Finished");  /* &70B5C */
      snd_attach(g, rd32(g, R_CHANNEL) + 2, "Finished");
      snd_control(g, rd32(g, R_CHANNEL) + 4, -15, rd32(g, R_FINISH_PITCH), -1);
      snd_control(g, rd32(g, R_CHANNEL) + 2, -15, rd32(g, R_FINISH_PITCH), -1);
      wr32(g, R_RACE_TIME + (uint32_t)p * 4, rate_step(g, rd32(g, R_FRAMES)));  /* in tenths */
      wr32(g, R_FINISHED, rd32(g, R_FINISHED) + 1);
      if (rd32(g, R_FINISHED) >= rd32(g, R_PLAYERS))
        wr32(g, R_END_TIMER, rate_frames(g, 65));
    }
  }
  wr8(g, R_LAPS_TEXT + (uint32_t)p * 4, 0x11);
  wr8(g, R_LAPS_TEXT + (uint32_t)p * 4 + 1, 0x11);
  wr32(g, R_LAPS_FLASH + (uint32_t)p * 4, rate_frames(g, 50));
  lap_done(g, p, rd32(g, R_MORE_LAPS) == 1);
}

/* &70C60: player p's car (at x, y) is on a line or checkpoint tile (SURF_START
 * or SURF_CHECKPOINT). The five checkpoints are fine grid cells listed at &5A88C; the car
 * passes one when it is in that cell or one of the eight around it.
 */
static void gates(struct sr *g,
                  int32_t    p,
                  int32_t    type,
                  int32_t    x,
                  int32_t    y)
{
  uint32_t hdr;
  uint32_t u;
  uint32_t v;
  int32_t  w;
  int32_t  c;
  int32_t  cell;
  int      i;
  int      dx;
  int      dy;
  uint32_t gate;
  uint32_t b;

  if (type == SURF_START)
  {
    line(g, p);
    return;
  }
  hdr = (uint32_t)rd32(g, A_70C54);
  u = (uint32_t)(asr(x, 10) - rd32(g, hdr - 0xC)) >> 13;
  v = (uint32_t)(asr(y, 10) - rd32(g, hdr - 8)) >> 13;
  w = rd32(g, hdr - 0x14);
  c = (int32_t)((uint32_t)w * v + u);
  for (i = 4; i >= 0; i--)
  {
    cell = rd32(g, TRAILER + 64 + (uint32_t)i * 4);
    for (dy = -1; dy <= 1; dy++)
      for (dx = -1; dx <= 1; dx++)
        if (cell == c + dy * w + dx)
          goto hit;
  }
  return;
hit:
  gate = R_GATES + (uint32_t)p * 8;
  if (rd8(g, gate + (uint32_t)i) == 0xFF)
    return;
  wr8(g, gate + (uint32_t)i, 0xFF);
  b = R_GATE_TEXT + (uint32_t)p * 4;
  wr8(g, b, 0x14);
  wr8(g, b + 1, (uint8_t)(rd8(g, b + 1) + 1));
  wr32(g, R_GATE_SOUND + (uint32_t)p * 4, rd8(g, b + 1));
  wr32(g, R_GATE_FLASH + (uint32_t)p * 4, rate_frames(g, 30));
  position(g, p);
}

/* &6F350: a car on a reset tile (SURF_RESET to SURF_RESET - 10) goes back to the start
 * point for that tile from the table at [&6FC6C].
 */
static void reset_tile(struct sr *g, int32_t p)
{
  uint32_t car;
  int32_t  n;
  uint32_t src;

  car = car_at(g, rd32(g, R_P1 + (uint32_t)p * 4));
  n = SURF_RESET - rd32(g, car + CAR_SURFACE);
  if (n < 0 || n > 10)
    return;
  wr32(g, R_LAST_RESET + (uint32_t)p * 4, n);
  src = (uint32_t)rd32(g, A_6FC6C) + (uint32_t)n * 12;
  wr32(g, car + CAR_X, rd32(g, src));
  wr32(g, car + CAR_LAST_X, rd32(g, src));
  wr32(g, car + CAR_Y, rd32(g, src + 4));
  wr32(g, car + CAR_LAST_Y, rd32(g, src + 4));
  wr32(g, car + CAR_Z, rd32(g, src + 8));
  wr32(g, car + CAR_LAST_Z, rd32(g, src + 8));
  wr32(g, A_6F04C, rd32(g, A_6F04C) + 4);
  if (rd32(g, R_RESET_SOUND) != 0)
  {
    snd_attach(g, rd32(g, R_CHANNEL) + 4, "Transport"); /* &6F18C */
    snd_control(g, rd32(g, R_CHANNEL) + 4, -15, rd32(g, R_RESET_PITCH), -1);
  }
}

/* &6F4B8: checkpoints and the line for player p. */
static void lap_check(struct sr *g, int32_t p)
{
  uint32_t car;
  int32_t  t;

  car = car_at(g, rd32(g, R_P1 + (uint32_t)p * 4));
  t = rd32(g, car + CAR_SURFACE);
  if (t == SURF_START || t == SURF_CHECKPOINT)
    gates(g, p, t, rd32(g, car + CAR_X), rd32(g, car + CAR_Y));
  else
    wr32(g, car + CAR_ON_GATE, 0);
}

/* &6F758: one frame of play with the camera mode r0. */
static void race_step(struct sr *g, int32_t r0, int32_t r1)
{
  wr32(g, A_6F730, r1);
  if (rd32(g, R_BANK_MODE) != 2)
    wr32(g, V_BANK, rd32(g, R_BANK_MODE));
  wr32(g, A_5ACA8, r0);
  wr32(g, A_6F72C, r0);
  race_frame(g);
  /* &6F8D0: wait for the flip by the vsync event (the platform's job) */
  if (rd32(g, A_6F730) != 0 && rd32(g, R_BANK_MODE) == 2)
    wr32(g, R_FLIPPED, 0xFF);
}

/* A player's car is out (&6F1E0): it loses a life ([&701B0 + 4p], kept
 * at 0) and, with lives left, goes back on the grid. Returns the lives that
 * decide whether the game goes on: the count after the store.
 */
static int32_t out(struct sr *g, int32_t p, int clear)
{
  uint32_t lives;
  int32_t  slot;
  int32_t  n;

  lives = R_LIVES + (uint32_t)p * 4;
  slot = rd32(g, p == 0 ? R_P1 : R_P2);
  if (clear)
    wr32(g, car_at(g, slot) + CAR_WRECK, 0);
  n = rd32(g, lives) - 1;
  if (n >= 0)
    wr32(g, lives, n);
  if (n > 0 || rd32(g, R_REPLAY) > 0)
    car_reset(g, 1, slot);
  return rd32(g, lives);
}

/* &6F1B8: Killer, the timed mode. When a crashed car's countdown
 * ([&701B8 + 4p], started at &6F5A8) runs out it is out; a player with no
 * lives left ends the game, and a player out at the same moment loses a
 * life too.
 */
static void killer(struct sr *g)
{
  int32_t  t;
  int      p;
  uint32_t timer;

  for (p = 0; p < 2; p++)
  {
    timer = R_WRECK_TIMER + (uint32_t)p * 4;
    t = rd32(g, timer);
    if (t == TIMER_OFF)
      continue;
    t -= t == TIMER_OFF + 1 ? 2 : 1;  /* past TIMER_OFF at N Hz */
    wr32(g, timer, t < 0 ? TIMER_OFF : t);
    if (t >= 0)
      continue;
    if (out(g, p, 1) > 0 || rd32(g, R_REPLAY) > 0)
    {
      if (p == 0)
        continue;
      return;
    }
    if (rd32(g, R_WRECK_TIMER + (uint32_t)(1 - p) * 4) != TIMER_OFF)
      out(g, 1 - p, 0);
    wr32(g, R_EXIT, 0);
    return;
  }
}

void race_run(struct sr *g, int32_t frames, int32_t r1, int32_t play)
{
  int32_t a;
  int32_t b;
  int32_t s;

  /* &6F0A0: a replay stops, paused, at the frame the race ended on;
   * the end of a session ([&6FC8C] = 10) leaves
   */
  if (rd32(g, R_REPLAY) == 1 && rd32(g, R_FRAMES) >= rd32(g, D_FRAMES))
  {
    wr32(g, R_FROZEN, 1);
    if (rd32(g, R_STATE) == 10)
      wr32(g, R_EXIT, 10);
    play = 0;
  }
  while (--frames >= 0)
  {
    wr32(g, A_6F050, frames + 1);
    wr32(g, A_6F054, r1);
    wr32(g, R_PLAYING, play);
    wr32(g, A_6F040, frames);
    race_keys(g);
    /* paused, the 10 Hz original still runs its per-frame counters */
    g->tick = g->hz == ORIG_HZ;
    if (rd32(g, R_PLAYING) == 1)
      g->tick = rd32(g, R_FRAMES) % (g->hz / ORIG_HZ) == 0;
    race_inputs(g, rd32(g, R_PLAYING));
    if (rd32(g, R_PLAYING) == 1)
    {
      if (g->tick)
        world_animate(g);
      for (s = 5; s >= 0; s--)
        wr32(g, car_at(g, s) + CAR_INPUT, rd32(g, R_BITS + (uint32_t)s * 4));
      wr32(g, R_FRAMES, rd32(g, R_FRAMES) + 1);
      /* &6F5D8: lap times count tenths */
      if (rd32(g, R_STATE) < 6 && g->tick)
      {
        wr32(g, R_LAP_TIME, rd32(g, R_LAP_TIME) + 1);
        wr32(g, A_7041C, rd32(g, A_7041C) + 1);
        time_tick(g, (uint32_t)rd32(g, R_TIME_TEXT));
        if (rd32(g, R_PLAYERS) == 2 && rd32(g, R_TAG) == 0)
          time_tick(g, (uint32_t)rd32(g, R_TIME_TEXT + 4));
      }
      if (rd32(g, R_KILLER) != 0)
        killer(g);
      a = rd32(g, car_at(g, rd32(g, R_P1)) + CAR_WRECK);
      b = rd32(g, R_PLAYERS) == 1 ? 0xFF : rd32(g, car_at(g, rd32(g, R_P2)) + CAR_WRECK);
      if (a != 0 && b != 0 && rd32(g, R_KILLER) != 1 && rd32(g, R_REPLAY) != 1 &&
          rd32(g, R_END_TIMER) == TIMER_OFF)  /* &6F57C */
        wr32(g, R_END_TIMER, rate_frames(g, 60));
      if (rd32(g, R_KILLER) == 1)   /* &6F5A8 */
      {
        if (a != 0 && rd32(g, R_WRECK_TIMER) == TIMER_OFF)
          wr32(g, R_WRECK_TIMER, rate_frames(g, 50));
        if (b != 0 && rd32(g, R_WRECK_TIMER + 4) == TIMER_OFF)
          wr32(g, R_WRECK_TIMER + 4, rate_frames(g, 50));
      }
      if (rd8(g, TRAILER + 5) == 1)
      {
        reset_tile(g, 0);
        if (rd32(g, R_PLAYERS) == 2)
          reset_tile(g, 1);
      }
      if (rd32(g, R_STATE) < 3)
      {
        lap_check(g, 0);
        if (rd32(g, R_PLAYERS) == 2)
          lap_check(g, 1);
      }
    }
    wr32(g, G_SOUND, 1 - rd32(g, R_PLAYING));
    race_step(g, rd32(g, A_6F054), 1);
  }
}

/* &6FFE4: the computer cars on a checkpoint or the line move one step on in
 * the race order (+&120), once per visit (+&11C).
 */
static void ai_progress(struct sr *g)
{
  int32_t  s;
  uint32_t car;
  int32_t  t;

  for (s = 5; s >= 0; s--)
  {
    if (s == rd32(g, R_P1) || s == rd32(g, R_P2))
      continue;
    car = car_at(g, s);
    t = rd32(g, car + CAR_SURFACE);
    if (t != SURF_START && t != SURF_CHECKPOINT)
    {
      wr32(g, car + CAR_ON_GATE, 0);
    }
    else if (rd32(g, car + CAR_ON_GATE) != 1)
    {
      wr32(g, car + CAR_ON_GATE, 1);
      wr32(g, car + CAR_PROGRESS, rd32(g, car + CAR_PROGRESS) + 1);
    }
  }
}

/* &6FF14-&6FFB0: before a qualify, a race or Killer ([&6FCC8]) the grid
 * stands under the start sign, [&70410] = 3, 2, 1 then 0 (GO), 11 frames
 * ([&70414] = 10 down) each with the Start voice at the first. Then the cars
 * go back to their places.
 */
static void countdown(struct sr *g)
{
  int32_t ch;

  if (rd32(g, R_START_FRAMES) < 0)
  {
    wr32(g, R_START_FRAMES, rate_frames(g, 10));
    ch = rd32(g, R_CHANNEL) + 4;
    snd_attach(g, ch, "Start");
    snd_control(g, ch, -15, rd32(g, R_START_PITCH), -1);
  }
  wr32(g, V_BANK, 0);
  car_reset(g, 0, ALL_CARS);
  race_step(g, 0, 0);
  wr32(g, V_BANK, 0);
  hud_start(g, rd32(g, R_START_SIGN));
  /* h% A%=3 B%=1: shown by a copy onto the bank at &1FEC000 */
  memcpy(screen_at(g, ARC_SCREEN), screen_at(g, ARC_SCREEN + ARC_BANK), ARC_BANK);
  wr32(g, R_START_FRAMES, rd32(g, R_START_FRAMES) - 1);
  if (rd32(g, R_START_FRAMES) >= 0)
    return;
  wr32(g, R_START_SIGN, rd32(g, R_START_SIGN) - 1);
  if (rd32(g, R_START_SIGN) < 0)
    car_reset(g, 0, ALL_CARS);
}

int race_loop(struct sr *g)
{
  int     s;
  int32_t c;
  int32_t t;

  /* &70174, in states 10 and 11 or with !Kk% ([&6FB4C]) = 1 (PROCmb's
   * attract mode): OS_Byte 121, and a key sets [&6FC80] = &FF and leaves
   * for BASIC, as does every frame with !Kk% = 1 so that PROCmb can move
   * the camera. The port returns each frame anyway: runimage's
   * attract_step moves the camera and a key ends the attract mode.
   */
  if (rd32(g, R_HAS_START) != 0 && rd32(g, R_START_SIGN) >= 0)
  {
    countdown(g);
    return 1;
  }
  if (rd32(g, R_RANKED) != 0)
    ai_progress(g);
  race_run(g, 1, 0, 1 - rd32(g, R_FROZEN));
  /* The action replay ([&6FC78] = 1 and Tab or a finished player,
   * &70070-&70200: rerun the race from the start to 75 frames before now,
   * then pause in replay mode) is not ported: BASIC always sets !tk% = 0.
   */
  hud_draw(g);
  /* &70850: the original holds the frame while left Ctrl is down (a debug
   * freeze); not kept. &70868: a checkpoint passed this frame sounds.
   */
  for (s = 1; s >= 0; s--)
    if (rd32(g, R_GATE_SOUND + (uint32_t)s * 4) != 0)
    {
      snd_attach(g, rd32(g, R_CHANNEL) + 4, "CheckPt"); /* &70B54 */
      snd_control(g, rd32(g, R_CHANNEL) + 4, -15, rd32(g, R_GATE_PITCH + (uint32_t)s * 4), -1);
      wr32(g, R_GATE_SOUND + (uint32_t)s * 4, 0);
    }
  c = rd32(g, R_END_TIMER);
  if (c == 0)
  {
    /* &70ADC: the race ends, unless a car is still within its first
     * &1E frames of +&FC; then wait another &3C.
     */
    for (s = 5; s >= 0; s--)
    {
      t = rd32(g, car_at(g, s) + CAR_WRECK);
      if (t != 0 && t < 30)
        c = rate_frames(g, 60);
    }
    wr32(g, R_END_TIMER, c);
    if (c == 0)
      wr32(g, R_EXIT, 0);
  }
  else if (c != TIMER_OFF)
  {
    /* at N Hz the count can start past TIMER_OFF: skip it.
     * ponytail: a step short, unseen.
     */
    wr32(g, R_END_TIMER, c == TIMER_OFF + 1 ? TIMER_OFF - 1 : c - 1);
  }
  /* &709C4: leaving the race. The cars' settings go with the recording
   * (&7BD14-&7BDD0, for a saved video); a race, not a replay, notes its
   * length for the replay (&70AC4).
   */
  if (rd32(g, R_EXIT) == 0xFF)
    return 1;
  for (s = 5; s >= 0; s--)
  {
    wr32(g, D_GRIP + (uint32_t)s * 4, rd32(g, R_GRIP + (uint32_t)s * 4));
    wr32(g, D_ENGINE + (uint32_t)s * 4, rd32(g, R_ENGINE + (uint32_t)s * 4));
    wr32(g, D_TURBO + (uint32_t)s * 4, rd32(g, R_TURBO + (uint32_t)s * 4));
    wr32(g, D_NITRO + (uint32_t)s * 4, rd32(g, R_NITRO + (uint32_t)s * 4));
    wr32(g, D_GEARS + (uint32_t)s * 4, rd32(g, R_GEARS + (uint32_t)s * 4));
    wr32(g, D_GEARS + 24 + (uint32_t)s * 4, rd32(g, R_GEARS + 24 + (uint32_t)s * 4));
    wr32(g, D_GEARS + 48 + (uint32_t)s * 4, rd32(g, R_GEARS + 48 + (uint32_t)s * 4));
    wr32(g, D_GEARS + 72 + (uint32_t)s * 4, rd32(g, R_GEARS + 72 + (uint32_t)s * 4));
  }
  if (rd32(g, R_REPLAY) != 1)
    wr32(g, D_FRAMES, rd32(g, R_FRAMES));
  return 0;
}

/* &5ACD4: clear the sparks (the original counts &AF blocks of 5 words). */
static void car_wipe(struct sr *g)
{
  uint32_t a;

  for (a = SPARKS; a < SPARKS + SPARK_COUNT * SPARK_SIZE; a += 4)
    wr32(g, a, 0);
}

/* &6EA40: put car `which` (&FF for all, 6 down to 0) on its grid place.
 * `full` clears the whole block; otherwise the first &54 bytes are kept.
 * The grid comes from tables indexed by the track's grid type (byte
 * [&5A85B]); tracks with byte [&5A860] = 1 may park computer cars at the
 * spare places listed from [&5A5B8] instead.
 */
static void car_reset(struct sr *g, int32_t full, int32_t which)
{
  uint32_t start;
  int32_t  s;
  int32_t  last;
  uint32_t car;
  uint32_t off;
  int32_t  v;
  uint32_t grid;
  uint32_t spare;
  int32_t  x;
  int32_t  z;
  int32_t  place;
  int32_t  human;
  uint32_t i;

  wr32(g, A_6E9B0, full);
  wr32(g, A_6E9B4, which);
  start = full == 0 ? CAR_INPUT : 0;
  wr32(g, R_SPARE_NEXT, rd32(g, R_SPARES));
  s = which == ALL_CARS ? 6 : which;
  last = which == ALL_CARS ? 0 : which;
  for (; s >= last; s--)
  {
    if (s == rd32(g, R_P1))
      wr32(g, R_LAST_RESET, 0);
    if (s == rd32(g, R_P2))
      wr32(g, R_LAST_RESET + 4, 0);
    car = car_at(g, s);
    for (off = start; off < CAR_SIZE; off += 4)
    {
      if (off == CAR_VIEW)
        v = rd32(g, R_KILLER) != 0 ? 2 : 0;
      else if (off == CAR_CAM + 4)
        v = rd32(g, R_TWO_DASH) == 0 ? 0x154 : 0x108;
      else if (off == CAR_ZOOM && start == 0)
        v = 0xB;
      else if (off == CAR_ZOOM)
        continue;
      else
        v = 0;
      wr32(g, car + off, v);
    }
    grid = rd8(g, TRAILER + 15);
    wr32(g, car + CAR_YAW, rd32(g, R_GRID_YAW + grid * 4));
    wr32(g, car + CAR_LAST_YAW, rd32(g, R_GRID_YAW + grid * 4));
    if (rd8(g, TRAILER + 20) == 1 && s != rd32(g, R_P1) && s != rd32(g, R_P2) && s != 6)
    {
      spare = (uint32_t)rd32(g, R_SPARE_NEXT);  /* &6EC64 */
      x = (int32_t)((uint32_t)rd32(g, spare) << 10);
      z = (int32_t)((uint32_t)rd32(g, spare + 4) << 10);
      if (x != 0 || z != 0)
      {
        wr32(g, R_SPARE_NEXT, (int32_t)(spare + 8));
        wr8(g, R_ACTIVE + (uint32_t)s * 4, 2);
        wr8(g, D_STATE + (uint32_t)s, 2);
        wr32(g, car + CAR_FREE, 1);
        wr32(g, car + CAR_MODEL, PARKED_MODEL);
        wr32(g, car + CAR_X, x);
        wr32(g, car + CAR_Y, z);
        wr32(g, car + CAR_SLOT, s);
        wr32(g, car + CAR_RANK, s);
        continue;
      }
    }
    x = rd32(g, (uint32_t)rd32(g, A_6ED24 + grid * 4) + (uint32_t)s * 4);
    z = rd32(g, (uint32_t)rd32(g, A_6ED14 + grid * 4) + (uint32_t)s * 4);
    place = rd32(g, A_6EE14 + (uint32_t)s * 4);
    human = 0;
    if (s == rd32(g, R_P1))
    {
      place = rd32(g, D_P1_POLE) == 1 ? 0 : 2;
      human = 1;
    }
    if (s == rd32(g, R_P2))
    {
      place = 2;
      human = 1;
    }
    if (human && rd32(g, D_P2_LEADS) == 1)
      place = 2 - place;
    wr32(g, car + CAR_MODEL, place + rd32(g, R_MODEL_BASE));
    wr32(g, car + CAR_X, x);
    wr32(g, car + CAR_Y, z);
    wr32(g, car + CAR_SLOT, s);
    wr32(g, car + CAR_RANK, s + 1);
    wr32(g, car + CAR_ON_GATE, 0);
    wr32(g, car + CAR_PROGRESS, 0);
    wr32(g, car + CAR_FREE, rd32(g, R_DEMO) == 1 ? 0 : human);
    i = (uint32_t)s * 4;  /* the best and target times from the Rec file */
    wr32(g, car + CAR_GRIP, rd32(g, R_GRIP + i));
    wr32(g, car + CAR_ENGINE, rd32(g, R_ENGINE + i));
    wr32(g, car + CAR_TURBO, rd32(g, R_TURBO + i));
    wr32(g, car + CAR_NITRO, rd32(g, R_NITRO + i));
    wr32(g, car + CAR_GEARS, rd32(g, R_GEARS + i));
    wr32(g, car + CAR_GEARS + 4, rd32(g, R_GEARS + 24 + i));
    wr32(g, car + CAR_GEARS + 8, rd32(g, R_GEARS + 48 + i));
    wr32(g, car + CAR_GEARS + 12, rd32(g, R_GEARS + 72 + i));
  }
}

/* &750DC: rewind the control streams and the race flags. */
static void stream_reset(struct sr *g)
{
  int32_t  sl;
  uint32_t p;
  uint32_t i;
  int32_t  v;

  sl = rd32(g, R_INPUTS);
  if (rd32(g, R_DEVICE) == 0 && rd32(g, R_DEVICE + 4) == 0 && sl == 2)
  {
    wr32(g, R_DEVICE, 1);
    wr32(g, R_DEVICE + 4, 1);
  }
  if (rd32(g, R_LIVE) == 2)
  {
    /* a live race: each human's recording starts empty, at the race's rate */
    wr8(g, REC_HZ, (uint8_t)(g->hz == ORIG_HZ ? 0 : g->hz));
    p = (uint32_t)rd32(g, R_STREAMS + (uint32_t)rd32(g, R_P1_STREAM) * 4);
    wr8(g, p, 0);
    wr8(g, p + 1, 0xFF);
    wr8(g, p + 2, 0xFF);
    if (sl == 2)
    {
      p = (uint32_t)rd32(g, R_STREAMS + (uint32_t)rd32(g, R_P2_STREAM) * 4);
      wr8(g, p, 0);
      wr8(g, p + 1, 0xFF);
      wr8(g, p + 2, 0xFF);
    }
  }
  for (i = 0; i < 6; i++)
  {
    wr32(g, R_STREAM_POS + i * 4, rd32(g, R_STREAMS + i * 4));
    wr32(g, R_STEP_START + i * 4, 0);
  }
  wr32(g, R_SERIAL, 0xFF);
  wr32(g, R_SERIAL + 4, 0xFF);
  wr32(g, R_STREAM_FULL, 0xFF);
  wr32(g, R_EXIT, 0xFF);
  wr32(g, R_CAMERA, 0xFF);
  wr32(g, R_FROZEN, 0);
  wr32(g, A_750D8, 0);
  wr32(g, R_FRAMES, 0);
  wr32(g, R_TOGGLE_HELD, 0);
  v = 0xFF;
  if (rd32(g, R_DEVICE) == 4)
    v = rd32(g, R_P2_STREAM);
  if (rd32(g, R_DEVICE + 4) == 4)
    v = rd32(g, R_P1_STREAM);
  wr32(g, A_75070, v);
}

/* &710F8: set up a race: cars on the grid, streams, track animations,
 * timers, laps and the overlay state. Sounds (&71138-&71178) are M4.
 */
static void race_setup(struct sr *g, int32_t full)
{
  static const uint32_t zero[] =
  {
    R_LAST_RESET, R_LAST_RESET + 4, R_R4, R_R5, R_ARROWS, R_ARROWS + 8, R_ARROWS + 4, R_ARROWS + 12,
    R_ARROW_TIMER, R_DIST1, R_DIST2, R_FINISHED, R_GATES, A_71088, A_7108C,
    A_71090, R_LAPS, R_LAPS + 4, R_LAP_FLASH, R_LAP_FLASH + 4, R_BEST, R_BEST + 4,
    A_6F04C, A_6FC58, R_RACE_TIME, A_6FC3C, R_GATE_FLASH, R_GATE_FLASH + 4, R_LAPS_FLASH,
    R_LAPS_FLASH + 4, R_GATE_SOUND, R_GATE_SOUND + 4, R_LAP_TIME, R_LAP_TIME + 4
  };
  size_t i;

  car_reset(g, full, ALL_CARS);
  memset(g->grip, 0, sizeof g->grip);  /* car.c's N Hz history starts afresh */
  memset(g->ahead, 0, sizeof g->ahead);
  wr32(g, R_P1_STREAM, rd32(g, R_P1));
  wr32(g, R_P2_STREAM, rd32(g, R_P2));
  wr32(g, A_75B0C, 0);
  car_wipe(g);
  stream_reset(g);
  if (rd32(g, R_ENGINE_SOUND) == 1)
  {
    snd_attach(g, rd32(g, R_CHANNEL) + 1, "Engine");  /* &710DC */
    snd_attach(g, rd32(g, R_CHANNEL) + 3, "Engine");
  }
  snd_stereo(g, rd32(g, R_CHANNEL) + 1, -0x5A);
  snd_stereo(g, rd32(g, R_CHANNEL) + 3, 0x5A);
  wr32(g, M_ANIM_SPEED, rd32(g, R_ANIM_SPEED)); /* the track's animation speed */
  wr32(g, M_ANIM_PHASE, 0);   /* &712FC: animation phases */
  wr32(g, M_BRIDGE_PHASE, 0);
  wr32(g, M_RAMP_HEIGHT, 0);
  wr32(g, M_RAMP_STEP, -0x80);
  time_clear(g, 0);
  wr32(g, R_FLIPPED, 0);
  wr32(g, V_BASE, rd32(g, (uint32_t)rd32(g, A_703EC)));
  wr32(g, R_START_SIGN, 3);
  wr32(g, A_6FC54, rd32(g, A_7BDD4));
  wr32(g, G_SABOTAGE, rd32(g, D_SABOTAGE));
  wr32(g, G_SABOTAGE_AT, rd32(g, D_SABOTAGE_AT));
  for (i = 0; i < sizeof zero / sizeof zero[0]; i++)
    wr32(g, zero[i], 0);
  wr8(g, R_GATE_TEXT + 1, 0);
  wr8(g, R_GATE_TEXT + 5, 0);
  wr8(g, R_GATE_TEXT, 0x14);
  wr8(g, R_GATE_TEXT + 4, 0x14);
  wr32(g, R_END_TIMER, TIMER_OFF);
  wr32(g, R_WRECK_TIMER + 4, TIMER_OFF);
  wr32(g, R_WRECK_TIMER, TIMER_OFF);
}

void race_rewind(struct sr *g)
{
  race_setup(g, 0);      /* &71340 */
  wr32(g, R_FROZEN, 1);
  race_run(g, 1, 1, 1);
}

int race_start(struct sr *g)
{
  int32_t m;


  car_wipe(g);
  car_reset(g, 1, ALL_CARS);
  wr32(g, A_6FC80, 0);
  m = rd32(g, R_STATE);
  wr32(g, R_REPLAY, m == 3 || m == 4 || m == 5 || m == 10 || m == 11);
  wr32(g, R_KILLER, m == 7 || (rd32(g, R_REPLAY) == 1 && rd32(g, D_KIND) == 7));
  wr32(g, G_KILLER, rd32(g, R_KILLER) == 1);
  wr32(g, R_HAS_START, m == 1 || m == 2 || m == 6 || m == 7 || m == 8 || m == 9);
  wr32(g, R_SHOW_LAPS, m == 0 || m == 2);
  wr32(g, G_SOUND, 1);
  if (rd32(g, R_SCENE_ONLY) != 0)
    return 0;
  race_setup(g, 1);
  /* &6FDB0-&6FDF8: display bank, palette and buffer flushes (platform) */
  wr32(g, V_BANK, 0);
  race_step(g, 0, 0);
  /* &6FE14: the "get ready" text by VDU (&71388) is the platform's */
  if (m == 4)
    return 0;
  return race_resume(g);
}

int race_resume(struct sr *g)
{
  /* &6FE30-&6FEE4: the engine sounds (M4) and the 1.5 s pause on the grid */
  wr32(g, V_BANK, 0);
  stream_reset(g);
  /* The start sign's countdown ([&6FCC8], &6FF14-&6FFB0) runs in race_loop,
   * a frame a call.
   */
  if (rd32(g, R_HAS_START) != 0)
    wr32(g, R_START_FRAMES, -1);
  car_reset(g, 0, ALL_CARS);
  return 1;
}
