# SRDesign, the track designer

`!SRDesign` v1.10 (21 Aug 1998) is a desktop track editor written in BBC BASIC V by David O'Shea. It is based on the original editor by Andrew Hutchings of Fednet, which Nathan Atkinson of Visions Of The Impossible released as freeware in 1998. It is not part of the game and the repository does not ship it. Its `!Design,ffb` is plain tokenised BASIC (`tools/basic.py` lists it) with its ARM assembler inline. It loads the game's own `Code` and `Poly_Code`, so it uses the game's renderer to draw the track and holds the track in the game's memory layout. That makes it the best source for the `TrackNN` format: see `docs/formats.md`.

## Files

| File                                                 | Content                                                                                                                                                                                                                                                                       |
| ---------------------------------------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `!Design,ffb`                                        | The program.                                                                                                                                                                                                                                                                  |
| `Code/Code,ffd`                                      | The game's `Code`, unpacked, from an earlier build (30 May 1998) than `orig/SR2000-1998`. Same size, different content.                                                                                                                                                       |
| `Code/Poly_Code,ffd`                                 | Identical to the unpacked `Poly_Code` of the 1998 build.                                                                                                                                                                                                                      |
| `Code/Comp,ffa`, `DeComp,ffa`                        | Modules for `*CSave` (the original 1993 "Compression module", by The fourth dimension) and `*CLoad` (O'Shea's reimplementation, v1.01).                                                                                                                                       |
| `Pieces,ffd`                                         | The piece palette: 85 records of 5 words, the same as a track's objects (X, Y, Z, type, 0), laid out in a row 4096 apart and drawn with the track renderer. Type is at +12.                                                                                                   |
| `Rotate,ffd`                                         | 284 words. Entry n is the type that adjust-click gives for type n. Cycles: corners (0–3, 4–7, 8–11), jumps and signs by direction, `Tree` ⇄ `Cactus`, `Tower 1`, `2`, `3`, the 20 `surfy` pieces, the counters 132–142 and so on. A type that maps to itself does not rotate. |
| `Templates,fec`, `Sprites`, `AltSprites`, `!Sprites` | Wimp windows and icons. Not game data.                                                                                                                                                                                                                                        |

The editor loads `Poly_Code` at `&8F00` and `Code` at `&23028`, as the game does. It takes its entry points from a table at the start of `Code`:

| `Code` offset                 | Value in the editor's build            | Use                                                                                              |
| ----------------------------- | -------------------------------------- | ------------------------------------------------------------------------------------------------ |
| `+&00`                        | `&24C2C`                               | 3D drawing (`CODE3D`)                                                                            |
| `+&04`                        | `&24710`                               | Draw a flat plane (`REALPLANE`)                                                                  |
| `+&08`                        | `&24A84`                               | Set the clip height (`SETTY`)                                                                    |
| `+&0C`, `+&10`                | `&524E4`, `&51F44`                     | Cosine and sine tables                                                                           |
| `+&2C`                        | `&2B8CC`                               | Model table                                                                                      |
| `+&30`                        | `&5444C`                               | Track buffer (`MAP_START`)                                                                       |
| `+&34`                        | `&24BC8`                               | Object count variable (the editor reads it at `+4`)                                              |
| `+&38`                        | `&25CB8`                               | Map plot routine (`PLT_MAP`)                                                                     |
| `+&48`, `+&4C`, `+&50`–`+&54` | `&2B4B0`, `&23C24`, `&2B64C`, `&2B594` | Animation updates for the surf, lift and hammer pieces (the editor calls `+&48`, `+&50`, `+&54`) |

The editor stores `32` at `+&B4`. Its meaning is unknown.

## Track in memory

`docs/formats.md` has the file layout. The editor's names for its parts differ from the ones there: its "footballs" (`&616C`, ball tool, four at most, flag at trailer +20) are Killer's spare grid places, its "transport gates" (`&637C`, eleven, X and Y times 1024) are the reset points with the trailer's byte +5 as the flag, its "tracking cameras" are the track-side cameras, its type, rating and direction fields are the trailer's +4, +14 and +15, and its "check words" at trailer +64 are the checkpoints, which the editor never sets. The editor's own checkpoint pieces are types 183 and 184.

The editor keeps a `TrackNN` in the game's buffer and saves it by `*Save` or `*CSave` of `MAP_START` to `MAP_START + &6550` (25936 bytes). It sets the file type `&154` for a packed file and `&400` for a plain one, and accepts only a 25936-byte plain file. It limits a track to 501 objects (`!NO_OBJECTS% > 500` is refused) and 40 cameras (it allows 60, so more than 40 overwrite the gates and the prizes: a bug of the editor). New tracks start with record 0 a `Big square` (type 196) at 0, 0, 0, 3 laps, surf speed 128, prizes 1000, 500 and 100, series, league and track 1, code version 1.

Coordinates are in units where the editor's pieces snap to 1024 (the "grid lock" menu entry) and roads are 2048, 4096, 8192 or 16384 long. Z is the negated height: the height slider runs 0 to 10240 in steps of 25, 1150 is the usual raised level and 10240 is the cloud level. A mouse position on the map is the world position at scale `2^(zoom+1)`.

### Collision grids

On saving, `FNcollision` rebuilds the two grids. The track's bounding box is taken from the objects' extremes (`FNupdatebbox`). Objects fall into three kinds by the model's collision type:

| Type | Kind         | Grid           |
| ---- | ------------ | -------------- |
| 1    | Small piece  | A, 8192 cells  |
| 0    | Large piece  | B, 16384 cells |
| 2    | Always drawn | none           |

A negative object type, an object outside the bounding box and any type-2 object also go in the third group, which has no grid and which the game presumably always draws. Within a cell the editor bubble-sorts by `precedence` (high first), then by Z. The grid header is `columns = width / cell + 3`, `rows = height / cell + 3` and `left`, `bottom` shifted half a cell out, and the cell tables have room for 2560 (A) and about 1100 (B) cells. The game's `check_collision_8192` and `check_collision_16384` routines (in the editor's assembler) look an object up: subtract `left` and `bottom` (A) or add them (B), shift right by 13 or 14, bounds-check against columns and rows, then read `cells[row * columns + column]`. Cell `(offset << 8) | count`, offset from the file start. Track 11's grids match this (71 of 74 grid A objects and all 14 grid B objects are in the cell computed).

## Piece types

`obj_name$(n)` is the editor's table (line 11080 on). The columns are the type, a name, the edit step (the snap in the Add tool; it is 2048 for most), the "random" flag (the tree and cactus change when adjust is clicked), the drawing precedence, the collision type and the default height. The type is also the index into the game's model table at `&2B8CC`. Types of note:

| Types                   | Piece                                                                                                                                                       |
| ----------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------------- |
| 0–11                    | Corners: 4096, 8192 and 16384 long, four orientations each (upper right, upper left, bottom left, bottom right).                                            |
| 12–17                   | Straight roads: 2048, 4096, 8192, each horizontal and vertical. 173, 174: 16384 roads. 187, 188: unmarked. 192, 193: bridged.                               |
| 18–33                   | Jumps and mega jumps, 2048 and 4096, N E S W.                                                                                                               |
| 34–45                   | Banked curves and the transitions from straight roads. 197–200: banked straights.                                                                           |
| 46, 47                  | 2048 bumps.                                                                                                                                                 |
| 48–55                   | Chevrons (the editor does not know what they are).                                                                                                          |
| 56–58                   | Starting grid, start (V) (182 is the horizontal one), finish banner.                                                                                        |
| 59–102                  | Road signs in four directions each: `!`, 90 mph, left bend, right bend, roads merge, 120 mph, 150 mph, merge from left, merge from right, jump, crossroads. |
| 103, 130, 131, 211, 239 | Towers (`Tag Tower` is 239).                                                                                                                                |
| 104, 217                | Tree and cactus. 216 and 129 are clouds (grey and plain), at height 10240.                                                                                  |
| 105–126                 | SURF, 20 "surfy" pieces, then north and south ones: the surf animation uses these.                                                                          |
| 127, 128, 189–191       | Hills: green, desert and moon.                                                                                                                              |
| 132–152                 | Counters. 132–142 count 0 to 10, 143–145 are the lift, hammer and surf counters, the rest are spare.                                                        |
| 153–166                 | Raised curves, straights and ground-to-raised ramps (four parts a ramp). 219–232 are the BIG versions.                                                      |
| 167, 168                | Hammer and lift.                                                                                                                                            |
| 169–171, 241            | Tunnel entrances, a section and a big tunnel. 212 and 213 are the tunnel's top.                                                                             |
| 172, 175, 196, 233      | A field, a big yellow box, a big square.                                                                                                                    |
| 176                     | Prisoner Ball.                                                                                                                                              |
| 177, 178, 240           | Sun, Earth and Star.                                                                                                                                        |
| 179–181                 | Oil, water and ice patches.                                                                                                                                 |
| 183, 184                | Checkpoints (V and H). The editor counts them.                                                                                                              |
| 185, 186, 194, 195      | The x2 and /2 gates.                                                                                                                                        |
| 201–210                 | Loop and maze blocks, 1 to 5 long.                                                                                                                          |
| 214, 215                | Fences. 218 is the house. 234 and 235 are "James bond" up and down. 236 is the space igloo, 237 a track block, 238 a sine bridge.                           |
| 242, 243, 280, 281      | Bouncy maze blocks.                                                                                                                                         |
| 244–247                 | The red and blue goal pointers and the goal posts (for a football game).                                                                                    |

The table has holes: types 248–279 and 282 and 283 have no entry, but `Rotate` has entries for them (244–279 map to themselves). Whether the model table has them is unconfirmed.

Drawing precedence (the sort key) runs from -5 (sun, earth, star, drawn first) and -1 (hills, clouds) through 1 (cactus, goal pointers), 2–4 (towers, chevrons, trees, surf), 5 (fences), 6–10 (roads and corners), 13 (bumps), 15 (tunnel tops), 20 (start, checkpoints, gates), 22 (starting grid, finish), 30 (raised roads, banked curves), 35 (goal posts), 40 (tag tower), 90 (oil, water, ice), 99 (prisoner ball) to 200 (tunnel entrance and sections).

## Other facts

- A transport gate is chosen with adjust in the editor (0 to 10) and placed with select. Cameras are 1024 apart at the closest; the editor removes the nearest one within 1024.
- The editor's prize fields and record times: the first, second and third prize are `&6370`, `&6374` and `&6378`. Earlier notes called them record times.
- `OrigHelp` is the readme of Hutchings's original editor v0.98 (1992/1993, dated 4/12/92 in a comment about the border handling). It documents nothing about the format.
- The sprites in `Sprites` and `AltSprites` are the tool icons and not the game's.
