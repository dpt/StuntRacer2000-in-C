/* addr.h -- named addresses in the game's memory image */

/* Addresses of the race's state, shared by the translated routines. They are
 * the 1998 build's addresses.
 */
#ifndef SR_ADDR_H
#define SR_ADDR_H

#define R_SLOT 0x6F728u
#define R_RADAR 0x6F734u
#define R_R4 0x6F740u
#define R_R5 0x6F744u
#define R_FROZEN 0x75054u
#define R_ACTIVE 0x75024u
#define R_P1 0x6FB0Cu
#define R_P2 0x6FB10u
#define R_VIEW 0x6FC14u
#define R_DIST1 0x708B8u
#define R_DIST2 0x708BCu
#define R_CARS 0x6ECF0u
#define R_P1_STREAM 0x75068u  /* the stream slot each player records into */
#define R_P2_STREAM 0x7506Cu
#define R_DASH 0x6FC44u
#define R_PLAYERS 0x701A4u  /* 1 or 2 human players */
#define R_FRAMES 0x75058u  /* race steps since the start */
#define R_BITS 0x75074u  /* control bits for each car this frame */
#define R_LIVE 0x75040u  /* 0 while a replay plays */
#define R_STATE 0x6FC8Cu
#define R_LAPS 0x6FC30u  /* laps done, per player */
#define R_LAP_TIME 0x70418u  /* tenths in the current lap, per player */
#define R_BEST 0x71094u  /* best lap in frames, per player */
#define R_GATES 0x71084u  /* 8 bytes per player: &FF for each checkpoint passed */

/* ----- from world.h ----- */

#define TRACK 0x5444Cu /* track buffer */
/* The two grids over the object list: a header of five words, then the
 * cells. The coarse grid stores its origin negated.
 */
#define FINE_GRID (TRACK + 0x2800u - GRID_CELLS)
#define COARSE_GRID (TRACK + 0x5000u - GRID_CELLS)
#define GRID_COLS 0x00u
#define GRID_ROWS 0x04u
#define GRID_X 0x08u
#define GRID_Y 0x0Cu
#define GRID_CELLS 0x14u
#define MODELS 0x2B8CCu /* 256 model pointers */
#define SIN 0x51F44u /* sine, 4096 = 1.0, &5A0 entries per turn, indexed by byte offset */
#define COS 0x524E4u
#define PROBE_Z 0x23CA0u /* minus the probe height */
#define PROBE_TYPE 0x23CA4u /* SURF_ type (world.h) */
#define PROBE_H 0x23CA8u /* surface height */
#define PROBE_N 0x23CACu /* handler calls + 1 */

/* ----- from model.c ----- */

#define M_TYPE 0x24FB4u
#define M_CAM_NEG 0x24FB8u
#define M_COUNTER 0x24FC8u
#define M_VIEW 0x24DDCu
#define M_NEAR 0x25454u
#define M_CULL 0x25458u
#define M_NVERT 0x25468u
#define M_FAR 0x2546Cu
#define M_MATRIX 0x25594u
#define M_ANGLES 0x255C4u
#define M_FACES 0x255D0u
#define M_COLOUR 0x255ECu
#define M_CAM 0x255F8u
#define M_DIST 0x25604u
#define M_ELL_X 0x25F60u
#define M_ELL_Y 0x25F64u
#define M_BALL 0x25EA4u
#define M_SCALE 0x26270u
#define M_SHIFT 0x26274u
#define VERTS 0x4AFF8u
#define VERT1 0x4AFE8u
#define FACEV 0x4A764u
#define PROJ 0x4B888u
#define PTAB 0x4BB5Cu
#define L_USED 0x23224u
#define L_MAX 0x23228u
#define L_HEAD 0x2322Cu
#define L_MIN 0x23230u
#define L_MINNODE 0x23234u
#define L_BUF 0x23238u
#define S_NOSKY 0x2499Cu
#define S_FRAME 0x249A4u
#define S_LIST 0x249A8u
#define S_COUNT 0x249ACu
#define S_SKY 0x249C0u
#define S_SKY_LEVEL 0x249C4u
#define S_FILL 0x249D0u
#define S_SCREEN 0x249E0u
#define S_TIMER 0x249E4u
#define S_CAMERA 0x249FCu
#define S_CULLED 0x24A10u
#define S_SORTED 0x24DD4u
#define S_VIEW_SRC 0x230DCu
#define S_POS 0x24E70u
#define S_RAW 0x24E7Cu

/* ----- from view.c ----- */

#define V_BASE 0x5ACBCu
#define V_SCREEN 0x5ACE4u
#define V_PTS 0x5ACE8u
#define V_BANK 0x5AD78u
#define V_SPLIT 0x5AD7Cu
#define V_DASH 0x5AD80u
#define V_RADAR 0x5B11Cu
#define V_R4 0x5BA40u
#define V_R5 0x5BA44u
#define V_DOT 0x5BA48u
#define V_WARN 0x5BA4Cu
#define V_SKY 0x5BA54u
#define V_CAR 0x5BF58u
#define R_ANGLES 0x5D2B4u
#define R_POS 0x5D16Cu  /* a rotated vector (3 words), then the vector to rotate (3 words) */
#define R_MATRIX 0x5D32Cu
#define V_CARS 0x5D808u
#define NCARS 0x5C9CCu

/* ----- from car.c ----- */

#define G_CAR 0x5BF58u /* car being updated */
#define G_AI 0x5BF68u /* r1 of the call: 1 for computer cars */
#define G_TYPE 0x5C9D0u /* copy of G_TERRAIN: 3 (Lunar) has low gravity */
#define G_LOOP 0x5C500u /* extra substeps left, -1 when none */
#define G_RETRY 0x5C4FCu /* set (to a PC value) after a probe retry */
#define G_PROBE 0x5ACE8u /* probe point and wheel offsets */
#define P_LEFT 0x5C638u /* (type, height) under each probe point */
#define P_RIGHT 0x5C640u
#define P_CENTRE 0x5C648u

/* ----- from poly.c ----- */

#define P_SCREEN 0xC68Cu
#define P_W 0xC690u
#define P_H 0xC694u
#define P_TOP 0xC698u
#define P_BOTTOM 0xC69Cu
#define P_PTS 0xC6A0u
#define P_COLOUR 0xC6A4u
#define EDGE_L 0xB824u
#define EDGE_R 0xB828u

/* ----- from hud.c ----- */

#define H_BASE 0x70C28u /* the screen base, bank 0 */
#define H_SCREEN 0x70C18u /* the bank being drawn */
#define NUMBER 0x708D8u /* one-character string for the small font */

/* ----- from game.c ----- */

#define PRIZE 0x5A7BCu /* Ka%: the prize money for places 1-3 */

/* ----- from race.c ----- */

#define C_COLLIDED 0x5ACACu

/* ----- from load.c ----- */

#define TRAILER 0x5A84Cu /* the last 336 bytes of the track file */

/* ----- from runimage.c ----- */

#define SCREEN_BASE 0x5ACBCu
#define BANK 0x5AD78u

/* ----- addresses not yet named: rename as their meaning is found ----- */

#define A_0C048 0x0C048u
#define I_Z 0x2437Cu  /* world_insert's z */
#define I_TYPE 0x2438Cu  /* world_insert's type */
#define I_MODEL 0x24390u  /* the type, or the far model, indexing I_MODELS */
#define M_FREE 0x24394u  /* where the next model copy goes */
#define M_FREE_START 0x24398u  /* M_FREE at the start of a frame */
#define M_SLOTS 0x2439Cu  /* models in MODELS; the cars' and objects' copies follow */
#define M_SLOTS_START 0x243A0u  /* M_SLOTS at the start of a frame */
#define I_RET 0x243A8u  /* world_insert's caller's return address */
#define I_DETAIL 0x243ACu  /* 1 near, 2 far */
#define I_MODELS 0x243B4u  /* the models world_insert copies, a word per type */
#define I_SHADOWS 0x24480u  /* the shadows' models, a word per type 0-2 */
#define S_COUNT_START 0x249B0u  /* the track objects before the cars' */
#define MAP_ZOOM 0x25B58u  /* the plan's zoom, a shift */
#define MAP_X 0x25B5Cu  /* the plan's origin */
#define MAP_Y 0x25B60u
#define MAP_MARKER 0x25B64u  /* non-zero: mark each model's origin */
#define MAP_ORIGIN 0x25B68u  /* the last model's origin on the plan (x, y) */
#define MAP_SMALL 0x25B70u  /* 1: draw a point as a small triangle */
#define A_25E0C 0x25E0Cu
#define A_25E10 0x25E10u
#define A_25E20 0x25E20u
#define A_25FF8 0x25FF8u
#define A_25FFC 0x25FFCu
#define A_26004 0x26004u
#define A_26C5C 0x26C5Cu
#define A_29CF8 0x29CF8u
#define A_29D28 0x29D28u
#define A_2B49C 0x2B49Cu
#define M_ANIM_PHASE 0x2B4A0u  /* the animated parts' phase, 0 to a turn */
#define M_ANIM_SPEED 0x2B4A4u  /* the animated parts' phase step a frame */
#define M_WAVE_DATA 0x2B4A8u  /* the wave's model data */
#define M_WAVE_COS 0x2B4ACu  /* the wave's cosine table */
#define M_RAMP_HEIGHT 0x2B574u  /* the ramp's height, 0 to -&1400 */
#define M_RAMP_STEP 0x2B578u  /* the ramp's height step a frame */
#define M_RAMP_DATA 0x2B57Cu  /* the ramp's model data */
#define M_BRIDGE_PHASE 0x2B634u  /* the bridge's phase, falling by &28 a frame */
#define M_BRIDGE_SINE 0x2B638u  /* the bridge's sine table */
#define M_BRIDGE_DATA 0x2B63Cu  /* the bridge's model data */
#define A_3CA60 0x3CA60u
#define MAP_POINT1 0x4AFF0u  /* VERTS less 8: the map's points, 8 bytes each, numbered from 1 */
#define A_5A5D8 0x5A5D8u
#define G_SOUND 0x5ACA4u  /* 1 when the cars make sounds; 0 while paused */
#define A_5ACA8 0x5ACA8u
#define G_TERRAIN 0x5ACC4u  /* the track's type (trailer +4): 0 Country, 1 Arctic, 2 Desert, 3 Lunar */
#define G_SABOTAGE 0x5ACD0u  /* sabotages left (from the recording) */
#define G_SABOTAGE_AT 0x5ACD8u  /* the revs offset that sets off a sabotage */
#define G_CHANNEL 0x5ACDCu  /* the car sounds' channel base: 0, or 4 for player 2 */
#define G_KILLER 0x5ACE0u  /* 1 in Killer */
#define G_SKID_MUTE 0x5AE20u  /* frames the skids stay muted after a crash */
#define G_SPARK_SEED 0x5AE24u  /* 2 words: the sparks' random generator */
#define A_5AF04 0x5AF04u
#define A_5AFF8 0x5AFF8u
#define V_NEAR_ANGLE 0x5B9D4u  /* the angle to the nearest car heard */
#define V_DOPPLER 0x5B9D8u  /* each player's distance to the car heard, for the Doppler shift */
#define V_EAR 0x5B9ECu  /* the listener's position, then a copy (6 words) */
#define V_ENGINE_VOL 0x5BA04u  /* the followed car's engine volume */
#define G_LIST_END 0x5C9C4u  /* the end of the car list */
#define G_LIST 0x5C9C8u  /* the car list: pointers to each car's CAR_X */
#define A_5CE7C 0x5CE7Cu
#define A_5CF48 0x5CF48u
#define A_5CF4C 0x5CF4Cu
#define A_5D15C 0x5D15Cu
#define A_5D2B8 0x5D2B8u
#define A_5D2BC 0x5D2BCu
#define C_RERUN 0x5D7ACu  /* 1 once a hard collision has rerun its passes */
#define A_5E34C 0x5E34Cu
#define MESSAGES 0x6C254u
#define A_6E9B0 0x6E9B0u
#define A_6E9B4 0x6E9B4u
#define R_SPARE_NEXT 0x6E9E8u  /* the next Killer spare grid place (x, z pairs, 0, 0 ending them) */
#define R_SPARES 0x6E9F0u  /* the first Killer spare grid place */
#define R_MODEL_BASE 0x6E9F4u  /* added to each car's model: (1 - car detail) * 10 */
#define R_GRID_YAW 0x6ECE0u  /* each grid layout's starting heading, a word per layout (trailer +15) */
#define R_DEMO 0x6ED0Cu  /* 1 in the demo (!Fd%): every car keeps to its line */
#define R_FLIPPED 0x6ED10u  /* &FF while a bank flip waits for vsync, then 1 */
#define A_6ED14 0x6ED14u
#define A_6ED24 0x6ED24u
#define A_6EE14 0x6EE14u
#define A_6F00C 0x6F00Cu
#define A_6F014 0x6F014u
#define A_6F040 0x6F040u
#define A_6F04C 0x6F04Cu
#define A_6F050 0x6F050u
#define A_6F054 0x6F054u
#define R_PLAYING 0x6F058u  /* 1 when race_run's frame plays, 0 paused */
#define R_RESET_SOUND 0x6F188u  /* 1 to sound Transport on a reset */
#define R_RESET_PITCH 0x6F198u  /* the Transport pitch */
#define A_6F72C 0x6F72Cu
#define A_6F730 0x6F730u
#define R_BANK_MODE 0x6F73Cu  /* !uk%: the screen bank to draw on, or 2 to draw on each in turn and flip */
#define R_REPLAY 0x6FB18u  /* 1 while a replay plays */
#define R_CHECKPOINTS 0x6FB34u  /* 5 words: the checkpoints' fine grid cells (trailer +64) */
#define A_6FB4C 0x6FB4Cu
#define R_TWO_DASH 0x6FB50u  /* 1 for two players' half-height dashboards */
/* The cars' stats, 6 words each, from the recording's D_ tables: grip
 * (16384 = 100%), engine (65536 = 100%), turbo (64 = one boost) and nitro
 * used (5120 = all).
 */
#define R_GRIP 0x6FB54u
#define R_ENGINE 0x6FB6Cu
#define R_TURBO 0x6FB84u
#define R_NITRO 0x6FB9Cu
#define R_GEARS 0x6FBB4u  /* 4 x 6 words: change speeds for 2nd to 5th, 628.7 a unit */
#define R_BEST_TEXT 0x6FC18u  /* each player's best lap as text */
#define R_TIME_TEXT 0x6FC20u  /* each player's lap time as text */
#define R_RACE_TIME 0x6FC38u  /* each player's race time */
#define A_6FC3C 0x6FC3Cu
#define A_6FC48 0x6FC48u
#define A_6FC54 0x6FC54u
#define A_6FC58 0x6FC58u
#define R_SCENE_ONLY 0x6FC5Cu  /* 1: race_start sets up the scene only (the front end's backdrops) */
#define A_6FC60 0x6FC60u
#define R_CAM_GLYPH 0x6FC61u  /* byte: the replay camera's big-font glyph */
#define A_6FC6C 0x6FC6Cu
#define A_6FC80 0x6FC80u
#define A_6FCA0 0x6FCA0u
#define R_KILLER 0x6FCA4u  /* 1 in Killer's timed mode */
#define R_START_PITCH 0x6FCC4u  /* the Start voice's pitch */
#define R_HAS_START 0x6FCC8u  /* 1 when the race opens under the start sign */
#define R_END_TIMER 0x701ACu  /* the end-of-race countdown */
#define R_LIVES 0x701B0u  /* Killer: each player's lives */
#define R_WRECK_TIMER 0x701B8u  /* Killer: each player's countdown from a crash to losing a life */
#define R_TRACK_LAPS 0x70260u  /* the track's laps (trailer +13) */
#define R_FINISHED 0x703E8u  /* players who have finished */
#define A_703EC 0x703ECu
#define R_LAP_FLASH 0x703F4u  /* frames left showing each player's new lap */
#define R_GATE_FLASH 0x703FCu  /* frames left showing each player's checkpoint count */
#define R_LAPS_FLASH 0x70404u  /* frames left showing each player's laps left */
#define R_START_SIGN 0x70410u  /* the start sign: 3, 2, 1, 0 */
#define R_START_FRAMES 0x70414u  /* frames left on the start sign's number */
#define A_7041C 0x7041Cu
#define R_GATE_SOUND 0x70420u  /* each player's checkpoint passed this frame, to sound */
#define A_70458 0x70458u
#define H_LIVES_AT 0x7045Cu  /* where two-digit lives are drawn */
#define H_LIVES_TENS 0x70460u  /* two-digit lives' tens */
#define H_LIVES_UNITS 0x70464u  /* two-digit lives' units */
#define R_TAG 0x7046Cu  /* 1 in the tag game (serial link) */
#define R_SHOW_LAPS 0x708DCu  /* 1 when the dashboard shows the laps left and position */
#define R_LAST_RESET 0x708E0u  /* Killer: each player's last reset tile */
#define R_GATE_PITCH 0x70B34u  /* each player's CheckPt pitch */
#define R_LAP_PITCH 0x70B3Cu  /* each player's Lap pitch */
#define R_FINISH_PITCH 0x70B44u  /* the Finished pitch */
#define R_GATE_TEXT 0x70B48u  /* each player's checkpoint glyph and count, 4 bytes */
#define R_LAPS_TEXT 0x70B68u  /* each player's laps-left glyphs, 4 bytes */
#define R_ARROW_TIMER 0x70B70u  /* frames to the radar arrows' next search */
#define R_ARROWS 0x70B74u  /* each player's nearest cars on the left and right */
#define R_NAMES 0x70B88u  /* driver names, 16 bytes each (ASCII - 32) */
#define R_RANKED 0x70BE8u  /* 1 when the race ranks the cars: positions and radar arrows */
#define H_P2_OFFSET 0x70C1Cu  /* bytes from player 1's half of the screen to player 2's */
#define A_70C30 0x70C30u
#define A_70C54 0x70C54u
#define R_CHANNEL 0x70D8Cu  /* the race sounds' channel base */
#define R_MORE_LAPS 0x70F6Cu  /* 1 when the lap just done leaves more to go */
#define A_71088 0x71088u
#define A_7108C 0x7108Cu
#define A_71090 0x71090u
#define A_71098 0x71098u
#define R_ENGINE_SOUND 0x710E4u  /* 1 (!Pk%): race_start attaches the engine voices */
#define R_ANIM_SPEED 0x710ECu  /* the track's animation speed (trailer +8) */
#define A_715D4 0x715D4u
#define FONT_SMALL 0x71A54u  /* the small font: 8x8, 32 bytes a glyph */
#define FONT_BIG 0x73AB4u  /* the big font's glyph table: 16x16, AND and OR masks */
#define A_73AB8 0x73AB8u
#define R_INPUTS 0x7503Cu  /* players reading the keys */
#define R_SERIAL 0x75044u  /* 2 words (!vl%, !ul%): the serial link's error flags, &FF while it works */
#define R_EXIT 0x7504Cu  /* &FF while racing; 0 ended, &FE quit, 10 a session's replay done */
#define R_CAMERA 0x75050u  /* the camera chosen in a replay, &FF for none */
#define R_STREAM_FULL 0x7505Cu  /* the slot whose buffer filled, &FF for none */
#define R_DEVICE 0x75060u  /* 2 words: the players' input devices (!Ak%, !Bk%), FNJ of the driver's: 0 keys, 3 mouse, 5 RTFM joystick, 6 Acorn joystick; 1 both on the keys */
#define A_75070 0x75070u
#define R_STREAMS 0x75090u  /* the streams' buffers, &1000 bytes a slot */
#define R_STEP_START 0x750A8u  /* the frame each slot's current step began */
#define R_STREAM_POS 0x750C0u  /* each slot's current step */
#define A_750D8 0x750D8u
#define R_TOGGLE_HELD 0x751F0u  /* &FF while the pause key is held, so it toggles once */
#define R_KEYS 0x753E4u  /* each player's control bits read this frame */
#define R_INPUT_PLAYING 0x753ECu  /* race_inputs' copy of R_PLAYING */
#define A_75B0C 0x75B0Cu
#define D_STATE 0x7BCCCu  /* 6 bytes: 0 not racing, 1 follows its stream, 2 parked (Killer) */
#define REC_HZ 0x7BCD2u  /* the players' streams' rate (dh%'s spare byte) */
#define D_KIND 0x7BCD4u
#define D_QUAL_TIMES 0x7BCD8u  /* 6 words: qualifying lap times in frames */
#define D_RACE_TIMES 0x7BCF0u  /* 6 words: race times in frames */
#define D_TRACK 0x7BD08u
#define D_LEAGUE 0x7BD0Cu
#define D_SERIES 0x7BD10u
#define D_GRIP 0x7BD14u  /* 6 words each: the cars' grip, engine, nitro and turbo */
#define D_ENGINE 0x7BD2Cu
#define D_NITRO 0x7BD44u
#define D_TURBO 0x7BD5Cu
#define D_GEARS 0x7BD74u  /* 4 x 6 words: change speeds for 2nd to 5th */
#define A_7BDD4 0x7BDD4u
#define D_P2_LEADS 0x7BDD8u  /* 1: player 2 updates first and the grid places swap */
#define D_VIEW 0x7BDDCu
#define D_SLOT1 0x7BDE0u
#define D_SLOT2 0x7BDE4u
#define D_PLAYERS 0x7BDE8u
#define D_P1_POLE 0x7BDECu  /* 1 puts player 1 at grid place 0, otherwise 2 */
#define D_FRAMES 0x7BDF0u
#define D_NAME1 0x7BDF4u
#define D_NAME2 0x7BE04u
#define D_SABOTAGE 0x7BE14u
#define D_SABOTAGE_AT 0x7BE18u  /* the sabotage's position (to [&5ACD8]) */
#define D_DISTANCES 0x7BE1Cu  /* 6 words: race distances in 1/100 mile */
#define M_COPIES_END 0x4A74Cu  /* the end of the model copies' space */
#define A_5A5DC 0x5A5DCu
#define SPARKS 0x60098u   /* SPARK_COUNT slots of SPARK_SIZE bytes (car.h) */
#define TERRAIN_NAMES 0x6E05Cu  /* Yp%: the track types' names, 16 bytes each (FN_) */
#define MESSAGES_PTR 0x6F068u
#define A_6FC40 0x6FC40u
#define A_6FC4C 0x6FC4Cu
#define A_6FCA8 0x6FCA8u
#define KIND_NAMES 0x715D8u  /* ap%: the recording kinds' names, 16 bytes each (FNK) */
#define A_74928 0x74928u
#define SCREEN_START 0x7499Cu  /* zo%: the screen's start, from OS_ReadVduVariables */
#define D_STREAMS 0x75CCCu  /* the recording's streams, STREAM_SIZE bytes per car slot */
#define STREAM_SIZE 0x1000u

/* ----- module load addresses ----- */

#define CODE_POLY 0x08F00u
#define CODE_CODE 0x23028u
#define CODE_DASHBD1 0x61058u
#define CODE_DASHBD2 0x68C44u
#define CODE_CAR 0x5AC9Cu
#define CODE_CONTROL 0x6DE54u

#endif
