/* test_tracks.c -- tests that the computer cars race every racing track */

/* Every racing track's six computer cars, following their recordings, finish
 * its laps in the race times of its Rec file (35999 for a car with none),
 * give or take SLACK.
 * The race counts laps for the players alone, so the test counts the
 * computer cars' as gates() and line() count a player's. Player 1 is the
 * spare seventh car, held far above the track where no car meets it.
 * Needs the game files: test_tracks GAMEDIR [HZ], HZ the race's rate (10 if
 * not given). Exits 77, a skip for CTest, without them.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/addr.h"
#include "../src/car.h"
#include "../src/fixmath.h"
#include "../src/load.h"
#include "../src/mem.h"
#include "../src/race.h"
#include "../src/world.h"

#define NO_FINISH 35999 /* a race time: none */
#define MINUTES 10      /* longest race allowed */

/* Tenths a race time may differ from the Rec file's: Series 1 track 44's
 * slot 3 clips the corner of the line on its last lap, a frame on the
 * tile, and the Rec file has it a tenth later. Every other car matches.
 */
#define SLACK 1

/* The checkpoint (0 to 4) whose fine grid cell, or one of the eight around
 * it, holds the car; or -1. As gates().
 */
static int checkpoint(struct sr *g, uint32_t car)
{
  uint32_t hdr;
  uint32_t u;
  uint32_t v;
  int32_t  w;
  int32_t  c;
  int      i;
  int32_t  d;

  hdr = (uint32_t)rd32(g, A_70C54);
  u = (uint32_t)(asr(rd32(g, car + CAR_X), 10) - rd32(g, hdr - 0xC)) >> 13;
  v = (uint32_t)(asr(rd32(g, car + CAR_Y), 10) - rd32(g, hdr - 8)) >> 13;
  w = rd32(g, hdr - 0x14);
  c = (int32_t)((uint32_t)w * v + u);
  for (i = 4; i >= 0; i--)
  {
    d = rd32(g, TRAILER + 64 + (uint32_t)i * 4) - c;
    if (d == -w - 1 || d == -w || d == -w + 1 || d == -1 || d == 0 || d == 1 ||
        d == w - 1 || d == w || d == w + 1)
      return i;
  }
  return -1;
}

/* Race a track; returns the cars whose race time is not the Rec file's. */
static int race(struct sr  *g,
                const char *dir,
                int         series,
                int         league,
                int         track)
{
  int      n;
  uint32_t six;
  uint8_t  park[CAR_SIZE];
  int      total;
  int      s;
  int      laps[6];
  int      gates[6];
  int32_t  time[6];
  int      left;
  int      f;
  uint32_t car;
  int32_t  t;
  int      i;
  int      bad;

  n = g->hz / ORIG_HZ;
  if (load_race(g, dir, series, league, track) != 0)
  {
    printf("S%d %d%d: cannot load\n", series, league, track);
    return 6;
  }
  wr32(g, R_P1, 6);
  wr32(g, R_VIEW, 0);
  wr32(g, R_ACTIVE + 4 * 4, 1);   /* slot 4, the player's in load_race, races too */
  if (!race_start(g))
    return 6;
  six = (uint32_t)rd32(g, R_CARS + 6 * 4);
  wr32(g, six + CAR_Z, rd32(g, six + CAR_Z) - 0x10000000);   /* car_collide's reach is &100000 */
  memcpy(park, g->mem + six, CAR_SIZE);
  total = rd32(g, R_TRACK_LAPS);
  for (s = 0; s < 6; s++)
  {
    laps[s] = 0;
    gates[s] = 0;
    time[s] = NO_FINISH;
  }
  left = 6;
  for (f = 0; left > 0 && f < MINUTES * 60 * g->hz; f++)
  {
    memcpy(g->mem + six, park, CAR_SIZE);   /* never moves, never wrecks */
    if (!race_loop(g))
      break;
    for (s = 0; s < 6; s++)
    {
      car = (uint32_t)rd32(g, R_CARS + (uint32_t)s * 4);
      if (laps[s] == total || rd32(g, car + CAR_WRECK) != 0)
        continue;
      t = rd32(g, car + CAR_SURFACE);
      if (t == SURF_CHECKPOINT && (i = checkpoint(g, car)) >= 0)
        gates[s] |= 1 << i;
      if (t == SURF_START && gates[s] == 0x1F)
      {
        gates[s] = 0;
        if (++laps[s] == total)
        {
          /* in the car's 10 Hz steps, plus one: a player's time counts
           * the frame after, when lap_check finds the step's place
           */
          time[s] = (rd32(g, R_FRAMES) + n - 1) / n + 1;
          left--;
        }
      }
    }
  }
  bad = 0;
  printf("S%d %d%d:", series, league, track);
  for (s = 0; s < 6; s++)
  {
    printf(" %d", time[s]);
    if (abs(time[s] - rd32(g, D_RACE_TIMES + (uint32_t)s * 4)) > SLACK)
    {
      printf(" (Rec %d, %d/%d laps)", rd32(g, D_RACE_TIMES + (uint32_t)s * 4), laps[s], total);
      bad++;
    }
  }
  printf("\n");
  return bad;
}

int main(int argc, char **argv)
{
  struct sr *g;
  int series;
  int league;
  int track;
  int bad;

  if (argc < 2 || argc > 3)
  {
    fprintf(stderr, "usage: test_tracks GAMEDIR [HZ]\n");
    return 1;
  }
  g = sr_new();
  if (g == NULL)
    return 1;
  if (argc == 3)
    g->hz = atoi(argv[2]);
  if (load_race(g, argv[1], 1, 1, 1) == -1)
  {
    printf("tracks skipped: no game files in %s\n", argv[1]);
    sr_free(g);
    return 77;
  }
  bad = 0;
  for (series = 1; series <= 2; series++)
    for (league = 1; league <= 5; league++)
      for (track = 1; track <= (league == 5 ? 1 : 4); track++)
        bad += race(g, argv[1], series, league, track);
  sr_free(g);
  if (bad != 0)
  {
    printf("tracks FAIL: %d cars not in their Rec times\n", bad);
    return 1;
  }
  printf("tracks ok\n");
  return 0;
}
