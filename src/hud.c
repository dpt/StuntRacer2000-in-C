/* hud.c -- race overlay text (Control &70204-&70850) */

#include "hud.h"
#include "car.h"
#include "addr.h"
#include "fixmath.h"
#include "mem.h"
#include "race.h"


/* &73B78: n characters of the big font from the string at s, at screen
 * address at. Each glyph is 16 rows of 16 pixels (an AND and an OR word
 * pair a row); the table at &73AB4 holds its address and its advance.
 */
static void text(struct sr *g, uint32_t at, uint32_t s, int n)
{
  int      i;
  int      c;
  uint32_t glyph;
  int32_t  adv;
  uint32_t p;
  int      row;

  for (i = 0; i < n; i++)
  {
    c = rd8(g, s + (uint32_t)i);
    glyph = (uint32_t)rd32(g, FONT_BIG + (uint32_t)c * 8);
    adv = rd32(g, A_73AB8 + (uint32_t)c * 8);
    p = at;
    for (row = 0; row < 16; row++)
    {
      arc_store(g, p, (arc_load(g, p) & (uint32_t)rd32(g, glyph)) | (uint32_t)rd32(g, glyph + 4));
      arc_store(g, p + 4, (arc_load(g, p + 4) & (uint32_t)rd32(g, glyph + 8)) | (uint32_t)rd32(g, glyph + 12));
      glyph += 16;
      p += ARC_ROW;
    }
    at += (uint32_t)adv;
  }
}

/* &71880: n characters (at least one) from s in the small font, 8 pixels by
 * 8 rows, ORed over the screen at at + bg and written at at, then a ninth row
 * copied plain.
 */
static void small(struct sr *g, uint32_t at, uint32_t s, int n, int32_t bg)
{
  uint32_t src;
  uint32_t end;
  uint32_t glyph;
  int      row;

  src = at + (uint32_t)bg;
  end = s + (uint32_t)n;
  do
  {
    glyph = FONT_SMALL + (uint32_t)rd8(g, s++) * 32;
    for (row = 0; row < 8; row++)
    {
      arc_store(g, at, arc_load(g, src) | (uint32_t)rd32(g, glyph));
      glyph += 4;
      at += ARC_ROW;
      src += ARC_ROW;
    }
    arc_store(g, at, arc_load(g, src));
    at -= 8 * ARC_ROW - 4;
    src -= 8 * ARC_ROW - 4;
  }
  while (s < end);
}

/* &70328: the radar arrow for a nearby car, its colour from the car's
 * model (+&F8) in the table at &70B88.
 */
static void arrow(struct sr *g, uint32_t car, uint32_t at, int left)
{
  uint32_t e;
  int      n;

  e = R_NAMES + (uint32_t)rd32(g, car + CAR_SLOT) * 16;
  n = rd8(g, e + 0xF);
  if (!left)
    at += (uint32_t)(0x10 - n) * 4;
  small(g, at, e, n, 0);
}

/* A countdown in [t]: while it runs draw n characters of s at at. */
static void flash(struct sr *g, uint32_t t, uint32_t at, uint32_t s, int n)
{
  if (rd32(g, t) == 0)
    return;
  text(g, at, s, n);
  wr32(g, t, rd32(g, t) - 1);
}

/* &70470/&70484: player p's [&708E0 + 4p] digit after the lives drawn last. */
static void tail(struct sr *g, int p)
{
  text(g, (uint32_t)rd32(g, A_70458) + 0x10, R_LAST_RESET + (uint32_t)p * 4, 1);
}

/* &70428/&708F4: Killer, player p's lives (the big font's glyph n is the
 * digit n), on the screen's top bank while the car's countdown runs, then
 * the digit from tail.
 */
static void lives(struct sr *g, int p, uint32_t at)
{
  uint32_t n_at;
  uint32_t s;
  int32_t  n;

  n_at = R_LIVES + (uint32_t)p * 4;
  s = n_at;
  n = rd32(g, n_at);
  if (n >= 10)      /* &70498 */
  {
    wr32(g, H_LIVES_AT, (int32_t)at);
    wr32(g, H_LIVES_TENS, n / 10);
    wr32(g, H_LIVES_UNITS, n % 10);
    text(g, at, H_LIVES_TENS, 1);
    at += 8;
    s = H_LIVES_UNITS;
  }
  wr32(g, A_70458, (int32_t)at);
  text(g, at, s, 1);
  tail(g, p);
}

/* &70630: the second player's half, 128 rows lower. */
static void second(struct sr *g, uint32_t base)
{
  uint32_t scr;
  uint32_t car;
  uint32_t l;
  uint32_t r;

  scr = (uint32_t)rd32(g, H_SCREEN);
  if (rd32(g, R_TAG) == 1 || rd32(g, R_STATE) == 7)
  {
    if (rd32(g, R_STATE) != 7)
      return;
    if (rd32(g, R_WRECK_TIMER + 4) != TIMER_OFF)  /* &708F4 */
      scr = base;
    lives(g, 1, scr + (rd32(g, R_TAG) != 0 ? 0x80u : (uint32_t)rd32(g, H_P2_OFFSET)));
    return;
  }
  if (rd32(g, R_TAG) != 0)
    return;
  scr += (uint32_t)rd32(g, H_P2_OFFSET);
  wr32(g, H_SCREEN, (int32_t)scr);
  wr32(g, A_70458, (int32_t)(scr + 0x80));
  text(g, scr, (uint32_t)rd32(g, R_TIME_TEXT + 4), 7);
  if (rd32(g, R_STATE) == 6)
  {
    tail(g, 1);
    return;
  }
  car = (uint32_t)rd32(g, R_CARS + (uint32_t)rd32(g, R_P2) * 4);
  if (rd32(g, R_RANKED) != 0)
  {
    /* R_P1's countdown already ran this frame: P2 looks at 0. */
    if (rd32(g, R_ARROW_TIMER) == 0)
    {
      car_nearest(g, car, &l, &r);
      wr32(g, R_ARROWS + 8, (int32_t)l);
      wr32(g, R_ARROWS + 12, (int32_t)r);
    }
    if (rd32(g, R_ARROWS + 8) != 0)
      arrow(g, (uint32_t)rd32(g, R_ARROWS + 8), scr + 27 * ARC_ROW, 1);
    if (rd32(g, R_ARROWS + 12) != 0)
      arrow(g, (uint32_t)rd32(g, R_ARROWS + 12), scr + 27 * ARC_ROW + 96 - 4, 0);  /* &7071C: 15 - n */
  }
  flash(g, R_LAP_FLASH + 4, scr + 0x66, (uint32_t)rd32(g, R_BEST_TEXT + 4), 8);
  flash(g, R_GATE_FLASH + 4, scr + 0x50, R_GATE_TEXT + 4, 2);
  if (rd32(g, R_SHOW_LAPS) != 0 && rd32(g, car + CAR_VIEW) == 0)
  {
    wr32(g, NUMBER, rd32(g, R_TRACK_LAPS) - rd32(g, R_LAPS + 4) + 0x10);
    small(g, scr + 119 * ARC_ROW + 120, NUMBER, 0, 0);
    if (rd32(g, R_RANKED) != 0)
    {
      wr32(g, NUMBER, rd32(g, car + CAR_RANK) + 0x10);
      small(g, scr + 119 * ARC_ROW + 128, NUMBER, 0, 0);
    }
  }
  flash(g, R_LAPS_FLASH + 4, base + 128 * ARC_ROW + 80, R_LAPS_TEXT + 4, 2);
}

static void first(struct sr *g, uint32_t scr, uint32_t car, uint32_t base);

/* &717D8 with no offsets: message m of the Messages file (&6C254), lines
 * of (row, column byte, length, glyphs) ended by &FF, in the small font.
 * The clipping of the first line's top 8 rows never bites on the messages
 * drawn here.
 */
static void message(struct sr *g, uint32_t at, int m)
{
  uint32_t p;
  uint32_t y;
  int      n;

  p = MESSAGES + (uint32_t)rd32(g, MESSAGES + (uint32_t)m * 4);
  while (rd8(g, p) != 0xFF)
  {
    y = rd8(g, p) * 8u;
    n = rd8(g, p + 2);
    if (y >= 0xF6)
      return;
    if (n > 0)
      small(g, at + rd8(g, p + 1) + y * ARC_ROW, p + 3, n, 0);
    p += 3 + (uint32_t)n;
  }
}

/* &70234-&702DC: a replay's controls and captions. A camera key (1-7)
 * follows a car in the race, or the split view; paused, left Alt rewinds,
 * right Alt steps 3 frames and Shift-right Alt 20. The caption glyph goes
 * in [&6FC61]; "R" ([&6FC60]) marks a replay below session state 10.
 */
static void replay(struct sr *g, uint32_t scr, uint32_t base)
{
  int32_t k;
  int     caption;

  k = rd32(g, R_CAMERA);
  caption = 0;
  if (k == 0xFF)
  {
    if (rd32(g, R_FROZEN) != 0)
    {
      wr8(g, R_CAM_GLYPH, 0xC);
      caption = 1;
    }
  }
  else if (k <= 6)      /* &70938 */
  {
    if (k == 6 ? rd32(g, R_TWO_DASH) == 1
        : k == rd32(g, R_P1) || k == rd32(g, R_P2) || rd32(g, R_ACTIVE + (uint32_t)k * 4) != 0)
    {
      wr32(g, R_VIEW, k);
      wr8(g, R_CAM_GLYPH, (uint8_t)(k < 6 ? k + 1 : 2));
      caption = 1;
    }
  }
  else if (k == 0xB || k == 0xD)
  {
    wr8(g, R_CAM_GLYPH, 0xE);
    race_rewind(g);
    caption = 1;
  }
  else if (k == 0xC)
  {
    wr8(g, R_CAM_GLYPH, 0xF);
    race_run(g, rate_frames(g, 3), 1, 1);
    caption = 1;
  }
  else if (k == 0xE)
  {
    wr8(g, R_CAM_GLYPH, 0x10);
    race_run(g, rate_frames(g, 20), 1, 1);
    caption = 1;
  }
  if (caption)
    text(g, scr + 0x40, R_CAM_GLYPH, 1);
  if (rd32(g, R_STATE) < 10)
    text(g, base + 0x38, A_6FC60, 1);
  /* &6F070: the end of the recording. The original draws it once, into
   * bank 0, as race_run starts; here it goes over every frame drawn.
   */
  if (rd32(g, R_FRAMES) >= rd32(g, D_FRAMES) && (rd32(g, R_STATE) == 3 || rd32(g, R_STATE) == 4))
    message(g, scr, 4);
}

void hud_draw(struct sr *g)
{
  uint32_t base;
  uint32_t scr;
  int32_t  n;
  uint32_t car;
  uint32_t l;
  uint32_t r;

  base = (uint32_t)rd32(g, (uint32_t)rd32(g, A_703EC));
  wr32(g, H_BASE, (int32_t)base);
  scr = base + (uint32_t)rd32(g, V_BANK) * ARC_BANK;
  wr32(g, H_SCREEN, (int32_t)scr);
  wr32(g, A_70C30, (int32_t)scr);
  if (rd32(g, R_REPLAY) != 0)
    replay(g, scr, base);
  car = (uint32_t)rd32(g, R_CARS + (uint32_t)rd32(g, R_P1) * 4);
  if (rd32(g, R_RANKED) != 0)
  {
    n = rd32(g, R_ARROW_TIMER) - 1;
    wr32(g, R_ARROW_TIMER, n < 0 ? rate_frames(g, 8) - 1 : n);
    if (n < 0)
    {
      car_nearest(g, car, &l, &r);
      wr32(g, R_ARROWS, (int32_t)l);
      wr32(g, R_ARROWS + 4, (int32_t)r);
    }
    if (rd32(g, R_ARROWS) != 0)
      arrow(g, (uint32_t)rd32(g, R_ARROWS), scr + 27 * ARC_ROW, 1);
    if (rd32(g, R_ARROWS + 4) != 0)
      arrow(g, (uint32_t)rd32(g, R_ARROWS + 4), scr + 27 * ARC_ROW + 96, 0);
  }
  if (rd32(g, R_STATE) == 7)
  {
    lives(g, 0, rd32(g, R_WRECK_TIMER) != TIMER_OFF ? base : scr);
  }
  else
  {
    text(g, scr, (uint32_t)rd32(g, R_TIME_TEXT), 7);
    if (rd32(g, R_STATE) == 6)
      tail(g, 0);
    else
      first(g, scr, car, base);
  }
  if (rd32(g, R_REPLAY) != 1 && rd32(g, R_PLAYERS) == 2)
    second(g, base);
}

/* &703AC-&70614: the rest of player 1's text. */
static void first(struct sr *g, uint32_t scr, uint32_t car, uint32_t base)
{
  flash(g, R_LAP_FLASH, scr + 0x66, (uint32_t)rd32(g, R_BEST_TEXT), 8);
  flash(g, R_GATE_FLASH, scr + 0x50, R_GATE_TEXT, 2);
  if (rd32(g, R_SHOW_LAPS) != 0 && rd32(g, car + CAR_VIEW) == 0)
  {
    wr32(g, NUMBER, rd32(g, R_TRACK_LAPS) - rd32(g, R_LAPS) + 0x10);
    small(g, scr + (rd32(g, R_TWO_DASH) == 0 ? (225 * ARC_ROW + 128) : (119 * ARC_ROW + 120)), NUMBER, 0, 0);
    if (rd32(g, R_RANKED) != 0)
    {
      wr32(g, NUMBER, rd32(g, car + CAR_RANK) + 0x10);
      small(g, scr + (rd32(g, R_TWO_DASH) == 0 ? (237 * ARC_ROW + 128) : (119 * ARC_ROW + 128)), NUMBER, 0, 0);
    }
  }
  flash(g, R_LAPS_FLASH, base + 0x50, R_LAPS_TEXT, 2);
}

/* ----- the start sign (&71388) ----- */

/* Pixel x, y of the screen at scr in colour c (mode 9: two a byte, the even
 * one in the low nibble).
 */
static void dot(struct sr *g, uint32_t scr, int x, int y, int c)
{
  uint8_t *p;

  if (x < 0 || x >= 320 || y < 0 || y >= 256)
    return;
  p = screen_at(g, scr + (uint32_t)y * ARC_ROW + (uint32_t)(x / 2));
  *p = (uint8_t)(x & 1 ? (*p & 0x0F) | c << 4 : (*p & 0xF0) | c);
}

/* PLOT 85: the triangle with corners in OS units (y up), origin oy. */
static void triangle(struct sr *g, uint32_t scr, const int *v, int oy, int c)
{
  int pt[6];
  int i;
  int top;
  int bottom;
  int y;
  int lo;
  int hi;
  int a;
  int b;
  int x;

  for (i = 0; i < 3; i++)
  {
    pt[2 * i] = v[2 * i] >> 2;
    pt[2 * i + 1] = (1023 - v[2 * i + 1] - oy) >> 2;
  }
  top = pt[1] < pt[3] ? pt[1] : pt[3];
  top = top < pt[5] ? top : pt[5];
  bottom = pt[1] > pt[3] ? pt[1] : pt[3];
  bottom = bottom > pt[5] ? bottom : pt[5];
  for (y = top; y <= bottom; y++)
  {
    lo = 320;
    hi = -1;
    for (i = 0; i < 3; i++)
    {
      a = 2 * i;
      b = 2 * ((i + 1) % 3);
      if ((y < pt[a + 1] && y < pt[b + 1]) || (y > pt[a + 1] && y > pt[b + 1]))
        continue;
      x = pt[a + 1] == pt[b + 1] ? pt[b] : pt[a] + (y - pt[a + 1]) * (pt[b] - pt[a]) / (pt[b + 1] - pt[a + 1]);
      lo = x < lo ? x : lo;
      hi = x > hi ? x : hi;
    }
    for (x = lo; x <= hi; x++)
      dot(g, scr, x, y, c);
  }
}

/* VDU 5 with VDU 23,17,7 (50 by 40 pixels): SRText's character ch with its
 * top left at x, y (OS units), origin oy.
 */
static void big(struct sr *g,
                uint32_t   scr,
                int        x,
                int        y,
                int        oy,
                int        ch,
                int        c)
{
  int i;
  int j;

  x >>= 2;
  y = (1023 - y - oy) >> 2;
  for (j = 0; j < 40; j++)
    for (i = 0; i < 50; i++)
      if (g->text[ch][j / 5] << (i * 8 / 50) & 0x80)
        dot(g, scr, x + i, y + j, c);
}

void hud_start(struct sr *g, int n)
{
  static const int half[4][6] =
  {
    { 640, 970, 404, 812, 640, 654 }, { 640, 970, 876, 812, 640, 654 },
    { 640, 940, 434, 812, 640, 684 }, { 640, 940, 846, 812, 640, 684 }
  };
  static const int colour[4] = { 11, 10, 0, 0 };
  static const int shadow[4][2] = { { 554, 848 }, { 566, 880 }, { 548, 880 }, { 548, 880 } };
  static const int face[4][2] = { { 546, 858 }, { 558, 890 }, { 540, 890 }, { 540, 890 } };
  uint32_t scr;
  int      oy;
  int      inner;
  int      i;
  int      ch;

  scr = ARC_SCREEN + ARC_BANK;  /* the VDU's bank, where race_step drew */
  /* VDU 29: two players (not the tag game) take the sign down 226 */
  oy = rd32(g, R_PLAYERS) == 2 && rd32(g, R_TAG) == 0 ? -226 : 0;
  inner = n == 3 ? 0 : n == 0 ? 3 : 7;
  for (i = 0; i < 4; i++)
    triangle(g, scr, half[i], oy, i < 2 ? colour[i] : inner);
  ch = n == 0 ? 0xB2 : '0' + n;
  big(g, scr, shadow[n][0], shadow[n][1], oy, ch, 9);
  big(g, scr, face[n][0], face[n][1], oy, ch, n == 0 ? 12 : 15);
}
