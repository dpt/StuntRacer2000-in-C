/* race.h -- race frame loop (Control) */

#ifndef SR_RACE_H
#define SR_RACE_H

#include <stdint.h>

struct sr;

/* R_END_TIMER and R_WRECK_TIMER hold this when not running. */
#define TIMER_OFF 0xFF

/* &6F77C: reset the world lists, move every car one step, then draw the
 * player's view into the next screen bank. The lap and timer logic between
 * frames is in race_run.
 */
void race_frame(struct sr *g);

/* pn% (&6EEC8): the entrant browser's view from the camera car `cam`. */
void race_view(struct sr *g, uint32_t cam);

/* Car_code &5AD88 (Da%, vector 12): model `type` turned by `angle` on its
 * own, no sky, in a 160 x 128 window at `screen`; a larger `shift` draws it
 * smaller. PROCOa (line 14860) calls it for the Killer menu's cars.
 */
void race_model(struct sr *g,
                uint32_t   screen,
                int32_t    type,
                int32_t    angle,
                int32_t    shift);

/* &6F0EC: run `frames` frames of the race: keys, control bits, track
 * animations, lap times, checkpoints and laps, then race_frame. `play` is 0
 * while paused. The players' control bits come from race_input.
 */
void race_run(struct sr *g, int32_t frames, int32_t r1, int32_t play);

/* &6FFC0-&709BC: one pass of the race loop: the computer cars' race order,
 * race_run for one frame and the overlay. Returns 0 when the race should stop
 * ([&7504C] is no longer &FF).
 */
int race_loop(struct sr *g);

/* &6FCD0-&6FFBC: start a race once the files and the front end's settings
 * are in memory (see load.h): the cars on the grid, the first frame and the
 * control streams rewound. Returns 0 if the front end's settings say not to
 * race.
 */
int race_start(struct sr *g);

/* ud%, &6FE30: the rest of race_start, after it returns 0 for a loaded
 * video (state 4) so the front end can show the video's details first.
 * Returns 1.
 */
int race_resume(struct sr *g);

/* &71340: a replay back to its start, paused. */
void race_rewind(struct sr *g);

/* The recording at &75CCC, just loaded, to g->hz: its length, and its
 * players' streams if they are not 10 Hz (race.c's "recordings at N Hz").
 */
void race_rescale(struct sr *g);

/* The recording's length [&7BDF0] as its file holds it: in steps at the
 * players' streams' rate.
 */
int32_t race_rec_length(struct sr *g);

#endif
