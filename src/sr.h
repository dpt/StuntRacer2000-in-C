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

struct sr
{
  uint8_t      mem[ARC_MEM_SIZE];      /* the memory image (mem.h) */
  uint8_t      screen[ARC_SCREEN_SIZE];
  uint8_t      sink;                   /* screen writes outside the banks */
  uint8_t      key_state[256];         /* keys down, by internal key number */
  int32_t      race_input[2];          /* the players' control bits */
  int          dither;                 /* 1 to lock polygon dither to the window's rows (poly.c's fill), 0 as the original */
  int          thin;                   /* 1 to draw a pixel for a polygon's zero-width rows (poly.c's fill), 0 as the original */
  int          far;                    /* the models' radii multiplied by this (model.c's scene), 1 or less as the original */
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
