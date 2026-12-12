/* sr.h -- the game state */

/* The game state: everything the engine keeps between calls, passed to every
 * function that needs it as `g`. Its interface to a host is sr2000.h.
 */
#ifndef SR_SR_H
#define SR_SR_H

#include <stdint.h>
#include "music.h"
#include "sound.h"
#include "sr2000.h"

#define ARC_MEM_SIZE 0x80000u

/* Screen memory: two mode 9 banks of &A000 bytes at the top of the low 32 MB,
 * 256 rows of 160 bytes (320 pixels at 4 bits) each.
 */
#define ARC_SCREEN 0x1FEC000u
#define ARC_SCREEN_SIZE 0x14000u
#define ARC_BANK 0xA000u
#define ARC_ROW 160u

/* Race steps a second: the original's, and the most the port runs. */
#define ORIG_HZ 10
#define MAX_HZ 120

/* Car records: six cars and the camera (car.h's CAR_RECORDS). */
#define CAR_COUNT 7

/* car.c's grip history for a car at N Hz (see grip_change). */
struct grip
{
  int32_t tx;   /* the last target velocity */
  int32_t ty;
  int32_t vx;   /* the velocity the last step ended with */
  int32_t vy;
  int32_t ran;  /* 2 if the grip test ran in this step, 1 if in the last */
};

/* car.c's car that plays a 10 Hz stream in an N Hz race (see car_step10). */
struct ahead
{
  int32_t at[6];     /* +&58..+&6C after its last tick: angles and position */
  int32_t move[6];   /* what its last tick changed them by */
  int32_t shown[6];  /* what they were last set to between ticks */
  int32_t slow;      /* 1 if it steps at 10 Hz */
};

struct sr
{
  uint8_t      mem[ARC_MEM_SIZE];      /* the memory image (mem.h) */
  uint8_t      screen[ARC_SCREEN_SIZE];
  uint8_t      sink;                   /* screen writes outside the banks */
  uint8_t      key_state[256];         /* keys down, by internal key number */
  int32_t      race_input[2];          /* the players' control bits */
  int32_t      hz;                     /* race steps a second (fixmath.h's rate_*), 10 as the original */
  int32_t      tick;                   /* 1 on a race step that starts a 10 Hz frame */
  struct grip  grip[CAR_COUNT];        /* car.c's grip at N Hz, by car record */
  struct ahead ahead[CAR_COUNT];       /* car.c's 10 Hz cars, by car record */
  int          dither;                 /* 1 to lock polygon dither to the window's rows (poly.c's fill), 0 as the original */
  int          thin;                   /* 1 to draw a pixel for a polygon's zero-width rows (poly.c's fill), 0 as the original */
  int          far_scale;              /* the models' radii multiplied by this (model.c's scene), 1 or less as the original */
  int32_t      sort_spill[0x1F5 * 3];  /* sort-list nodes past the original's room (model.c) */
  uint8_t      names[17 * 6 * 16];     /* the computer drivers' names */
  char         name[16];               /* game_ai_name's and name_at's result */
  uint8_t      text[256][8];           /* Code.SRText's characters (load_text) */
  int          letters;                /* glyphs the front end has drawn, for PROCa's typing */
  int          shown;                  /* 0, or 1 + the glyphs drawn so far of PROCa's typing */
  uint8_t      icons[0x8000];          /* Code.Icons, a sprite file without its size word */
  struct snd   snd;
  struct music music;
};

#endif
