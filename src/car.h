/* car.h -- car physics, camera and per-frame car work (Car_code) */

#ifndef SR_CAR_H
#define SR_CAR_H

#include <stdint.h>

struct sr;

/* Seven car records of &124 bytes from &6E0BC; the table of pointers is at &6ECF0. */
#define CAR_RECORDS 0x6E0BCu
#define CAR_SIZE 0x124u

/* Sparks and crash debris at SPARKS (addr.h): position, velocity, then
 * frames to live.
 */
#define SPARK_COUNT 0x7D
#define SPARK_SIZE 0x1Cu
#define SPARK_V 12u
#define SPARK_LIFE 0x18u

#define NITRO_FULL 0x1400 /* CAR_NITRO when the nitro is all used */
#define WRECK_MODEL 6    /* CAR_MODEL once the car is wrecked */
#define PARKED_MODEL 9   /* CAR_MODEL of a car parked at a Killer spare place */

/* Car record offsets (bytes). Words unless noted. */
enum
{
  CAR_VIEW_ANG = 0x00,  /* +00..+08: view angles (table offsets) */
  CAR_VIEW_POS = 0x0C,  /* +0C..+14: view position >> 10 */
  CAR_VIEW = 0x18,  /* camera mode: 0 cockpit, 2 chase, 3 track-side */
  CAR_DRAW = 0x1C,  /* +1C..+24: angles passed to the model insert */
  CAR_DRAW_POS = 0x28,  /* +28..+30: position passed to the model insert */
  CAR_MODEL = 0x34, /* model type */
  CAR_CAM = 0x38,   /* +38..+40: camera angles */
  CAR_CAM_VEC = 0x44, /* +44..+4C: camera offset from the car, the zoom times its direction */
  CAR_INPUT = 0x54, /* control bits: 2/1 steer, 4 accelerate, 8 brake, &10, &20, &40;
                       after the update, sounds: 1 bottoming out, 2 a scrape */
  CAR_YAW = 0x58,   /* angles << 10, a full turn is &5A0000 */
  CAR_PITCH = 0x5C,
  CAR_ROLL = 0x60,
  CAR_X = 0x64,
  CAR_Y = 0x68,
  CAR_Z = 0x6C,   /* height, negative is up */
  CAR_STEER = 0x70,
  CAR_SPEED = 0x74,
  CAR_SPEED2 = 0x78,
  CAR_VX = 0x7C,
  CAR_VY = 0x80,
  CAR_VZ = 0x84,
  CAR_AIR = 0x88,   /* 1 when airborne */
  CAR_NITRO = 0x8C, /* nitro used, NITRO_FULL = all; the dashboard's bar shows what is left */
  CAR_SKID = 0x90,  /* how hard the car slides, for the engine sound */
  CAR_LEAN = 0x94,  /* steering times speed, added to the roll when drawn */
  CAR_ACCEL = 0x98, /* acceleration over a frame, taken off the pitch when drawn */
  CAR_CAM_PITCH = 0x9C, /* the pitch the camera follows, slewed a table step (&80) a frame */
  CAR_SURFACE = 0xA0, /* SURF_ type (world.h) under the centre probe */
  CAR_GRIP = 0xA4,  /* grip, 16384 = 100% (from the recording) */
  CAR_ENGINE = 0xA8, /* engine power, 65536 = 100%; worn down by driving, nitro and boosts */
  CAR_TURBO = 0xAC, /* turbo boost: 64 = one ready, then counts 63 down to 0 while boosting */
  CAR_BUMPED = 0xB0,  /* 2 after a car bump, then counts frames down to 0 */
  CAR_BUMP_POS = 0xB4,  /* +B4..+BC: where a bump parts the car to */
  CAR_FREE = 0xC0,  /* 0 while a computer car keeps to its line; 1 for players and cars knocked off it */
  CAR_LAST_X = 0xC4,  /* +C4..+CC: the position at the start of the update */
  CAR_LAST_Y = 0xC8,
  CAR_LAST_Z = 0xCC,
  CAR_LAST_ROLL = 0xD0, /* the roll and yaw at the last update, and their rates over a frame */
  CAR_ROLL_RATE = 0xD4,
  CAR_LAST_YAW = 0xD8,
  CAR_YAW_RATE = 0xDC,
  CAR_LAST_VX = 0xE0, /* +E0..+E4: the velocity at the start of the update */
  CAR_LAST_VY = 0xE4,
  CAR_SLIDE = 0xE8, /* slide built up by steering at speed; turns the yaw and sounds the skid */
  CAR_REVS = 0xEC,
  CAR_ZOOM = 0xF0,  /* camera distance */
  CAR_SINK = 0xF4,  /* the ground's height less the car's on touching down: below 0, the step sank it */
  CAR_SLOT = 0xF8,  /* the car's grid slot */
  CAR_WRECK = 0xFC, /* crash counter, 0 when racing */
  CAR_GEARS = 0x100,  /* +100..+10C gear change speeds; a wreck's track camera point */
  CAR_RATIO = 0x110, /* the gear's ratio: revs per unit of speed through its band */
  CAR_SQUASH = 0x114, /* suspension squash after a landing, &400 then decaying */
  CAR_RANK = 0x118, /* race position, from 1 */
  CAR_ON_GATE = 0x11C,  /* 1 while on a gate, so it counts once */
  CAR_PROGRESS = 0x120  /* laps and gates passed, for the rank */
};

/* &5BA5C: one physics step for a car. ai is 1 for computer cars; otherwise
 * the keys of player 1 or 2 move the camera first.
 */
void car_update(struct sr *g, uint32_t car, int32_t ai, int32_t player);

/* A computer car's step in an N Hz race: its 10 Hz update, exactly as at
 * 10 Hz, on the step that starts a 10 Hz frame (g->tick); between, k steps
 * after it, it is drawn moved on by k / (hz / 10) of that frame's change.
 */
void car_step10(struct sr *g,
                uint32_t   car,
                int32_t    ai,
                int32_t    player,
                int32_t    k);

/* &5D35C (entry &5ACC0): once a frame after all cars have moved, push apart
 * cars that touch, then move the sparks.
 */
void car_collide(struct sr *g);

/* &5D068: angle of the vector (ip, fp) as a table offset, &1680 a turn.
 * ret is the caller's return address, which the original keeps at &5D15C.
 */
int32_t car_angle(struct sr *g, int32_t fp, int32_t ip, uint32_t ret);

/* &5D830: the nearest other car on each side of `car`, or 0. */
void car_nearest(struct sr *g, uint32_t car, uint32_t *l, uint32_t *r);

#endif
