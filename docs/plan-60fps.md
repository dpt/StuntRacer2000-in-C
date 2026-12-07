# Race at N Hz (e.g. 60) instead of the original's fixed 10 Hz

## Context

The race loop steps the simulation once per 100 ms (`RACE_FRAME_MS`, `src/runimage.c:40,2388`), so a race looks like 10 fps. Every per-step quantity in the translated ARM code assumes one step = 0.1 s: velocities are "displacement per 10 Hz frame", decays like `v -= v>>7` are per 10 Hz frame, timers count 10 Hz frames, and recordings are `(bits, wait)` byte pairs with waits in 10 Hz frames. Goal: race simulation and drawing at a host-chosen rate N, same game feel and timing at any N.

Decisions taken with the user:
- **Variable sim rate**: physics runs at N Hz, every rate rescaled (not render interpolation).
- **Record at N Hz**: player input read every step; recorder streams store waits in N Hz steps, so instant replays are exact. Shipped `.Rec` streams (10 Hz) are converted on load; saved videos carry their rate.

Computer cars step at 10 Hz, drawn smoothly between ticks (phase 4), so they keep their original lines exactly.

## Ground rule: N = 10 stays bit-exact

Every helper below has an `hz == 10` path that is the original expression, unchanged. So at 10 Hz `difftest`, `test_replay` and `ctest` keep passing; they are the regression guard for each phase. N is restricted to multiples of 10 in 10..120, so frame-count scaling `n * hz / 10` is an exact integer.

## Rate plumbing

- `src/sr2000.h`: add `int hz;` to `struct sr_host` (0 means 10).
- `src/sr.h` `struct sr`: add `int32_t hz;` (rate in effect for `car_update` etc.) and `int32_t tick;` (1 on steps that start a new 10 Hz tick, i.e. `step % (hz/10) == 0`).
- `src/sdl.c`: read `SR_HZ` from the environment (like `SR_SHOT`, line 492), default 10 until the physics is rescaled (then 60), clamp/round to a multiple of 10 in 10..120.
- `src/runimage.c`: race steps paced at `1000 / hz` ms (remainder carried); `sr_run` sets `g->hz` from the host; `race_view` (the only caller of `car_update` for `backdrop_frame` and `browse_frame`, on their own menu/10 Hz clocks) forces `g->hz = 10` (camera zoom and flight must not slow down).

## Helpers (`src/fixmath.h` / `fixmath.c`)

All take `g` (or `hz`), all identity-to-original at 10 Hz:
- `rate_step(g, x)` = `x * 10 / hz`: additive per-step changes in big fixed-point units (accelerations, gravity, angular rates, position integration `pos += rate_step(vel)`).
- `rate_frame(g, x)` = `x * hz / 10`: turn a difference measured over one step back into 10 Hz units (`|v - v_last|` grip check, `0x98` acceleration, Doppler).
- `rate_frames(g, n)` = `n * hz / 10`: timer initial values and thresholds counted in steps.
- `rate_decay(g, x, s)`: at 10 Hz `x >> s`; else `x * (1 - (1 - 2^-s)^(10/hz))`, factor from `pow` per call.
- `rate_blend(g, w, one)`: weight of last-step value in `(a*(one-w) + b*w)/one` blends: `one * (w/one)^(10/hz)` (double `pow`, fine at this call rate).

Velocity, speed, heading-rate state keep their 10 Hz units; only how much they change per step and how far they move the car per step scale. So every threshold on a velocity/speed value (damage `0x64000`, crash `0x96000`, clamps, gear bands, `0x3C00` sparks) stays as is. Thresholds on per-step distance (wall tolerance `|speed|<<3`, ground catch `0xB000`, bump step-back) go through `rate_step`.

Small integer stat drains (`0xA4 -= 3`, `0xA8 -= 2/3/0x1E`, `0x8C += 3/4`) and particle spawning/random draws run only when `g->tick` (keeps exact totals and the random stream rate without fractional accumulators).

## Phases (build + `ctest` + `difftest` at 10 Hz after each; commit only on request)

1. **Plumbing + loop rate**: host field, `g->hz`, `g->tick`, `SR_HZ`, `RACE_FRAME_MS`, helpers + a unit test of the helpers (`tests/test_game.c` or new `tests/test_rate.c`: `decay` over 6 steps at 60 ≈ one step at 10; identity at 10).
2. **Car physics** (`src/car.c`, ~90 sites from the inventory): apply categories as above. Done. Three sites needed more than a helper. The grip test's `|v - v_last|` is part target change per step and part unmet gap from earlier steps; only the first scales with the step (`grip_change`, history in `g->grip`), or cars slide all the time. Velocity is rebuilt from speed without `asr(speed, 9)`'s rounding at N Hz, which is coarser than a step's change. The heading snap window (`snap`, &6000) is a step's turn, or headings never leave a right angle. Crash counter `&FC`, bump lock `&B0`, boost `&AC`, spark motion, ageing and flash advance on `g->tick`; sparks thrown by events are not gated. With these, a full-throttle start at 60 Hz matches 10 Hz speed within ~3% after 3 s (8% at 120 Hz). Rest of the original plan for this phase: Main groups: `controls` 520-656 (steer rate/decay/self-centre, engine/brake/boost thrust, speed blend+drag, yaw), `move` 787-1013 (tumble, spin decay, grip blend 836-878, speed-to-velocity 898-913, integration 920-953, gravity 961-1001), crash 1036-1049, `collide` 1079-1190, sparks 202-256/1335-1393, `bump_pair` 1441-1536, camera keys 349-400. Timers `0xAC` boost (63), `0xB0` bump lock (2), `0xFC` crash and its thresholds `0x14`/`0x1E`, `0x5AE20` (30), spark lives: via `rate_frames()` or ticked on `g->tick`. Loop substep window (649-656) stays a frame's (`|speed| << 2`): the pitch comes from the ground's heights in jumps wider than a step's window, so a step's window let a car pass vertical without the substeps and fall off the loop's top. The roll and heading rates (`&D4`, `&DC`) are not a step's change times N but a running sum that lets a step's worth go each step (`rate - rate_step(rate) + change`): the roll comes from the ground's heights in jumps too, and times N a loop's flip at vertical spun a car that then left the ground. Keep the original ARM address comments; add a short note at each changed site.
3. **Race timers and clocks** (`src/race.c`, `src/hud.c`, `src/world.c`, `src/runimage.c`): done as below, with two changes. `world_animate` is gated at its race caller (the map screen calls it too). Paused (no play), `g->tick` is 1 at 10 Hz, as the original runs its per-frame counters then, and 0 at N Hz.
   - `R_FRAMES` counts steps. Lap times `0x70418/0x7041C` and `time_tick` advance only on `g->tick`, so lap/best/race times, NO_TIME and driver files stay in tenths. Finish time `0x6FC38` stored as `R_FRAMES * 10 / hz`.
   - HUD/race timers through `rate_frames()`: `0x703F4` (0x96), `0x70404` (0x28/0x32), `0x703FC` (0x1E), end wait `0x701AC` (0x2D/0x41/0x3C and `t < 0x1E`), Killer `0x701B8` (0x32), countdown `0x70414` (10), radar refresh (8), replay step keys (3, 0x14), runimage `grid = 15`, attract camera `& 31` and end at 2000, attract only if length ≥ 300 (tenths: convert).
   - `count()` distance: `rate_step(speed)`. `game_stats`/`penalty` use frames converted to tenths.
   - `world_animate` phases (wave `[0x2B4A4]`, bridge `0x28`, ramp `0x100/0x400`): step on `g->tick` only (simplest; cosmetic stepping at 10 Hz). Upgrade to fractional phase later if it looks jerky.
   - `view.c` Doppler `old - d` through `rate_frame`. `model.c ball_tick` on `g->tick`.
4. **Recordings at N Hz** (`src/race.c`, `src/car.c`, `src/load.c`, `src/game.c`, `src/front.c`): done, with a change of design. Computer cars driven open loop through N Hz physics drifted ~4% and crashed at the first corner, so they step at 10 Hz instead:
   - `car_step10`: a computer car (and a player whose stream is 10 Hz) runs its original 10 Hz `car_update`, bit-exact, on ticks; between ticks it is drawn moved on by `k / (hz/10)` of that tick's change (`struct ahead` in `sr.h`). A car moved by something else (bump, reset) is taken where it is; a jump of more than &400000 is a reset, not drawn moved on. Pairs of 10 Hz cars bump only on ticks, at 10 Hz.
   - Computer streams stay 10 Hz, read on ticks. The players' streams record every step at the race's rate, held in the spare header byte &7BCD2 (0 = 10 Hz, as in every original file). So shipped `RecNN` and old videos need no conversion of their computer streams; `race_rescale` only rescales a loaded recording's player streams (from &7BCD2's rate to N) and its length.
   - Length &7BDF0 counts race steps in memory and steps at the players' rate in a file (`race_rec_length` on save). No trailer: the original reads the file unchanged, apart from ignoring &7BCD2.
   - Recording Length display through `rate_step`. `test_replay GAMEDIR 60` (in the `difftest` target) checks live race, replay, rewind and saved video match exactly at 60 Hz.
   - Grip blend: at N Hz its weights are exact (64-bit) rather than in 1/256s, which lost ~1/256 a step and left cars sliding.
5. **Docs and default**: done. `docs/code.md` Race rate section; `docs/formats.md` rate byte `&7BCD2` and length units. `SR_HZ` defaults to 60 in `sdl.c`.

## Risks

- A player car at N Hz bumps a 10 Hz computer car every step, but the computer car's own physics only answers on ticks; a bumped car may look a little stiff.
- Integer precision in `rate_step` for small values (divide by 6 truncates): if a quantity visibly stalls, move it to `g->tick` or a remainder accumulator.

## Verification

- `cmake --build build && ctest --test-dir build` and `cmake --build build --target difftest` at default 10 Hz core: all pass unchanged (bit-exact guard), after every phase.
- `test_replay` at 10 Hz unchanged; add a run of it at 60 Hz checking each recording still finishes and lap times are within a tolerance of the 10 Hz result.
- Helper unit test (phase 1).
- Manual: `SR_HZ=60 build/sr2000 orig 1 1` practice lap: lap time, top speed (mph stat), countdown length, HUD message durations match 10 Hz by stopwatch; Killer timer; instant replay matches the race; save video at 60, reload at 10 and 60; track demo (`RecNN`) plays at correct speed; computer cars complete laps in a race.
