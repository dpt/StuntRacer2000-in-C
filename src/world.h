/* world.h -- track world: collision probe and display-list insert */

#ifndef SR_WORLD_H
#define SR_WORLD_H

#include <stdint.h>

#include "addr.h"

struct sr;

/* Collision results, written by world_probe (&23CB4). */

/* Surface types: what a collision handler finds under a probe point, from
 * the model table at &2B8CC and the pieces in docs/srdesign.md (the numbers
 * in brackets). -11 and -12 are the bouncy maze blocks (280, 281), which
 * bounce along one axis each; they, SURF_BOX and SURF_HAMMER are walls.
 * A car with CAR_FREE clear sees SURF_LIFT and SURF_SQUARE as road.
 */
enum
{
  SURF_NONE       = 1,   /* nothing: off the track */
  SURF_ROAD       = 0,
  SURF_BANK       = -1,  /* banked curves (34-37) */
  SURF_SLIPPERY   = -2,  /* oil, water and ice patches (179-181) */
  SURF_START      = -3,  /* the start line (57, 182) */
  SURF_CHECKPOINT = -4,  /* checkpoints (183, 184) */
  SURF_GATE_X2    = -5,  /* the x2 gates (185, 186): speed up */
  SURF_GATE_HALF  = -6,  /* the /2 gates (194, 195): slow down */
  SURF_HAMMER     = -7,  /* the hammer (167), while down */
  SURF_LOOP_TOP   = -8,  /* a loop's upper half (201, above &2000) */
  SURF_LOOP       = -10, /* a loop's lower half */
  SURF_BOX        = -13, /* solid blocks: signs, tunnels, maze blocks */
  SURF_JUMP       = -14, /* -14 to -17: the four kinds of jump (18-33) */
  SURF_JUMP_LAST  = -17,
  SURF_RESET      = -18, /* -18 to -28: the reset tiles (counters 132-142) */
  SURF_BUMP       = -29, /* bumps (46, 47) */
  SURF_BANK_EDGE  = -30, /* banked transitions and straights (38-45, 197-200) */
  SURF_LIFT       = -50, /* the lift (168) and type 175 */
  SURF_SQUARE     = -51  /* the big square (233) */
};

/* Track types (G_TERRAIN, G_TYPE): the trailer's byte +4. */
enum { TERRAIN_COUNTRY, TERRAIN_ARCTIC, TERRAIN_DESERT, TERRAIN_LUNAR };

void world_probe(struct sr *g, int32_t x, int32_t y, int32_t z);
void world_insert(struct sr *g,
                  int32_t    a0,
                  int32_t    a1,
                  int32_t    a2,
                  int32_t    x,
                  int32_t    y,
                  int32_t    z,
                  int32_t    d1,
                  int32_t    d2,
                  int32_t    d3,
                  int32_t    type,
                  uint32_t   ret);
/* &2B4B0, &2B64C, &2B594: move the animated track parts one frame. */
void world_animate(struct sr *g);

/* &25B74 (gl%, Code vector 56): View Track's plan of the track, every
 * object's upward faces (normal word > &1000) drawn flat with the height
 * leaning them right and down by z / 8, x and y less (x0, y0), shifted
 * right by zoom. `marker` plots a point at each object's origin; `small`
 * = 1 draws the faces marked &FF as small triangles. View Track passes
 * A% = 0, B% = zoom, C% = x0, D% = y0, F% = 0 and G%.
 */
void world_map(struct sr *g,
               int32_t    r0,
               int32_t    zoom,
               int32_t    x0,
               int32_t    y0,
               int32_t    marker,
               int32_t    small);

#endif
