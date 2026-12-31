#include <eadk.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

const char eadk_app_name[]
  __attribute__((section(".rodata.eadk_app_name"))) = "Fourfold";
const uint32_t eadk_api_level
  __attribute__((section(".rodata.eadk_api_level"))) = 0;

/* ---------- Constants: 1 px = 256 units, 1 tile = 16 px ---------- */
#define N 12
#define H 13
#define PX 256
#define T (16 * PX)
#define L (N * T)
#define CELL(v) ((v) >> 12)
#define HALF_W (5 * PX)
#define BODY_H (14 * PX)
#define WALK (2 * PX)
#define JUMP 1920
#define GRAV 192
#define MAXFALL (7 * PX)
#define COLS 320
#define RAY0 9.0f
#define FRAME_MS 33
#define NCELLS (H * N * N)

enum { AIR, STONE, MOSS, GATE, GRASS };        /* GRASS: drawing only */
enum { GEM, SWITCH, EXIT };
enum { TITLE, PLAY, PAUSE, END };
enum { DAWN, DUSK, NIGHT, FROST, EMBER, ORCHID };

typedef struct { uint8_t type, x, y, z, w, h, d; } Box;
typedef struct { uint8_t kind, x, y, z; } Item;
typedef struct {
  const char *name, *hint;
  const Box *boxes;  uint8_t nbox;
  const Item *items; uint8_t nitem;
  uint8_t sx, sy, sz, theme;
} Room;

/* ---------- Themes ---------- */
#define RGB(r, g, b) ((uint16_t)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3)))
typedef struct { uint16_t top, bottom, stone, earth, grass; bool stars; } Theme;
static const Theme themes[6] = {
  {RGB(70,150,230), RGB(190,235,245), RGB(214,200,176), RGB(168,104,60),  RGB(112,190,60),  false},
  {RGB(70,50,120),  RGB(250,150,110), RGB(176,120,130), RGB(120,70,80),   RGB(220,170,60),  false},
  {RGB(12,14,40),   RGB(50,70,140),   RGB(110,100,170), RGB(74,62,120),   RGB(70,170,120),  true},
  {RGB(100,150,220),RGB(220,238,250), RGB(170,190,215), RGB(110,130,170), RGB(236,244,252), false},
  {RGB(40,12,24),   RGB(220,90,40),   RGB(120,90,90),   RGB(90,50,50),    RGB(240,130,50),  true},
  {RGB(40,110,130), RGB(250,190,210), RGB(190,160,200), RGB(130,90,130),  RGB(230,110,170), false},
};

/* ---------- Handmade rooms ---------- */
#define M MOSS
#define S STONE
#define G GATE

/* 1. First Turn */
static const Box b1[] = {
  {S,1,0,2,4,4,2}, {M,1,4,2,4,1,2}, {S,9,0,4,2,4,3}, {M,9,4,4,2,1,3} };
static const Item i1[] = { {GEM,4,5,2}, {EXIT,10,5,6} };

/* 2. The Winding Tower (also the title screen) */
static const Box b2[] = {
  {M,2,0,2,8,1,8}, {S,4,1,4,4,8,4}, {M,4,9,4,4,1,4}, {M,6,2,3,2,1,1},
  {M,9,4,3,1,1,1}, {M,9,6,5,1,1,2}, {M,9,8,8,1,1,1} };
static const Item i2[] = { {GEM,8,1,8}, {GEM,9,5,3}, {EXIT,4,10,7} };

/* 3. Gatehouse */
static const Box b3[] = {
  {M,1,0,5,9,1,1}, {S,6,0,2,1,5,3}, {G,6,1,5,1,4,1},
  {M,3,0,8,1,1,2}, {M,8,2,3,1,1,1} };
static const Item i3[] = {
  {SWITCH,3,1,9}, {GEM,7,1,5}, {GEM,8,3,3}, {EXIT,9,1,5} };

/* 4. Depth Is a Rumour */
static const Box b4[] = {
  {M,0,0,5,3,1,1}, {M,4,1,9,2,1,1}, {M,7,3,1,1,1,1}, {M,9,4,6,2,1,1} };
static const Item i4[] = { {GEM,7,4,1}, {EXIT,10,5,6} };

/* 5. The Broken Bridge */
static const Box b5[] = {
  {M,0,3,5,2,1,1}, {S,2,3,9,1,1,1}, {S,3,3,1,1,1,1}, {S,4,3,7,1,1,1},
  {M,5,3,11,1,1,1}, {S,6,3,3,1,1,1}, {S,7,3,8,1,1,1}, {M,8,3,0,1,1,1},
  {S,9,3,6,1,1,1}, {M,10,3,4,2,1,1} };
static const Item i5[] = { {GEM,5,4,11}, {GEM,8,4,0}, {EXIT,11,4,4} };

/* 6. Corner Stone */
static const Box b6[] = {
  {M,0,1,1,4,1,1}, {M,9,2,3,1,1,4}, {M,5,4,10,3,1,1} };
static const Item i6[] = { {GEM,9,3,6}, {EXIT,5,5,10} };

/* 7. Behind the Curtain */
static const Box b7[] = {
  {M,1,0,4,10,1,4}, {S,3,1,4,7,5,1}, {S,10,1,6,1,2,1}, {M,11,4,6,1,1,1} };
static const Item i7[] = { {GEM,5,1,6}, {EXIT,4,6,4} };

/* 8. Zigzag */
static const Box b8[] = {
  {M,1,0,1,2,1,2}, {M,10,1,4,1,1,2}, {M,7,3,11,2,1,1},
  {M,1,5,8,1,1,2}, {M,3,7,1,3,1,1} };
static const Item i8[] = { {GEM,7,4,11}, {GEM,1,6,8}, {EXIT,5,8,1} };

/* 9. The Quiet Gate */
static const Box b9[] = {
  {M,0,0,5,12,1,1}, {G,7,1,5,1,3,1}, {M,3,1,7,1,1,2} };
static const Item i9[] = { {SWITCH,3,2,8}, {GEM,9,1,5}, {EXIT,11,1,5} };

/* 10. The Low Road */
static const Box b10[] = {
  {M,1,0,2,10,1,1}, {S,3,2,2,7,1,1}, {M,11,4,4,1,1,3} };
static const Item i10[] = { {GEM,6,1,2}, {GEM,3,3,2}, {EXIT,11,5,6} };

/* 11. Four Pillars */
static const Box b11[] = {
  {S,1,0,1,2,2,2}, {S,9,0,3,2,4,2}, {S,6,0,9,2,6,2},
  {S,1,0,6,2,8,2}, {M,4,9,1,4,1,2} };
static const Item i11[] = { {GEM,9,4,4}, {GEM,6,6,9}, {EXIT,7,10,1} };

/* 12. Crossroads */
static const Box b12[] = {
  {M,0,2,0,2,1,1}, {S,2,2,6,1,1,1}, {S,3,2,2,1,1,1}, {M,4,2,9,1,1,1},
  {S,5,2,3,2,1,1}, {M,10,2,4,1,1,1}, {S,8,2,5,1,1,1}, {S,11,2,6,1,1,1},
  {S,9,2,7,1,1,1}, {S,7,2,8,1,1,1}, {S,10,2,9,1,1,1}, {M,7,2,10,1,1,2} };
static const Item i12[] = { {GEM,4,3,9}, {GEM,10,3,4}, {EXIT,7,3,11} };

/* 13. Hopscotch */
static const Box b13[] = {
  {M,1,1,1,2,1,2}, {S,4,1,8,1,1,1}, {S,7,1,2,1,1,1},
  {S,10,1,10,1,1,1}, {S,2,1,10,1,1,1}, {M,6,3,5,1,1,1} };
static const Item i13[] = {
  {GEM,4,2,8}, {GEM,7,2,2}, {GEM,10,2,10}, {GEM,2,2,10}, {EXIT,6,4,5} };

/* 14. The Caged Door */
static const Box b14[] = {
  {M,1,0,8,4,1,1}, {M,8,0,8,3,1,3}, {G,8,1,8,3,2,3},
  {M,10,1,5,1,1,2}, {M,8,3,2,1,1,1} };
static const Item i14[] = { {SWITCH,10,2,5}, {GEM,8,4,2}, {EXIT,9,1,9} };

/* 15. The Long Way Down */
static const Box b15[] = {
  {M,0,9,0,3,1,1}, {M,11,7,2,1,1,2}, {M,8,5,11,2,1,1},
  {M,0,3,8,1,1,2}, {M,2,1,3,3,1,1} };
static const Item i15[] = {
  {GEM,11,8,3}, {GEM,8,6,11}, {GEM,0,4,8}, {EXIT,4,2,3} };

/* 16. The Lighthouse */
static const Box b16[] = {
  {M,3,0,3,6,1,1}, {S,5,0,5,2,9,2}, {M,9,2,5,1,1,1},
  {M,8,4,7,1,1,1}, {M,6,6,8,1,1,1} };
static const Item i16[] = { {GEM,9,3,5}, {GEM,6,7,8}, {EXIT,5,9,5} };

/* 17. Two Faces */
static const Box b17[] = {
  {M,0,2,5,3,1,1}, {S,4,2,0,1,1,1}, {S,4,2,11,1,1,1},
  {M,9,3,1,1,1,1}, {M,9,3,9,1,1,1}, {M,1,5,7,2,1,1} };
static const Item i17[] = { {GEM,9,4,1}, {EXIT,1,6,7} };

/* 18. Hollow House */
static const Box b18[] = {
  {M,2,0,2,8,1,8}, {S,4,1,4,5,3,1}, {S,4,1,8,5,3,1}, {S,4,1,5,1,3,3},
  {S,8,1,5,1,3,1}, {S,8,1,7,1,3,1}, {S,9,1,9,1,2,1} };
static const Item i18[] = { {GEM,5,1,7}, {GEM,7,1,5}, {EXIT,4,4,4} };

/* 19. Switchback */
static const Box b19[] = {
  {M,1,0,1,1,1,10}, {G,1,1,7,1,3,1}, {S,3,2,2,1,1,1}, {S,5,4,1,1,1,1} };
static const Item i19[] = {
  {SWITCH,5,5,1}, {GEM,3,3,2}, {GEM,1,1,9}, {EXIT,1,1,10} };

/* 20. Impossible Stairs */
static const Box b20[] = {
  {M,0,0,5,2,1,1}, {S,2,1,10,1,1,1}, {S,3,2,1,1,1,1}, {M,4,3,8,1,1,1},
  {S,5,4,3,1,1,1}, {S,6,5,11,1,1,1}, {S,10,6,10,1,1,1}, {M,1,7,9,1,1,1},
  {S,8,8,8,1,1,1}, {M,3,9,7,1,1,1} };
static const Item i20[] = { {GEM,4,4,8}, {GEM,1,8,9}, {EXIT,3,10,7} };

/* 21. The Moat */
static const Box b21[] = {
  {M,0,0,0,12,1,1}, {M,0,0,11,12,1,1}, {M,0,0,1,1,1,10},
  {M,11,0,1,1,1,10}, {S,8,1,0,1,2,1}, {S,5,1,5,2,4,2} };
static const Item i21[] = { {GEM,11,1,11}, {GEM,0,1,11}, {EXIT,5,5,5} };

/* 22. The Shut Eye */
static const Box b22[] = {
  {M,0,3,0,2,1,1}, {S,3,4,6,1,1,1}, {M,10,5,8,1,1,1},
  {M,5,5,9,3,1,1}, {G,5,6,9,3,2,1}, {S,2,7,10,1,1,1} };
static const Item i22[] = {
  {SWITCH,10,6,8}, {GEM,3,5,6}, {GEM,2,8,10}, {EXIT,7,6,9} };

/* 23. Skyline */
static const Box b23[] = {
  {S,0,0,0,2,2,2}, {S,3,0,9,2,4,2}, {S,9,0,6,2,6,2}, {S,6,0,2,2,8,2},
  {G,6,8,2,2,2,2}, {M,5,7,9,1,1,1}, {S,1,0,5,2,10,2} };
static const Item i23[] = {
  {GEM,4,4,10}, {GEM,10,6,6}, {SWITCH,5,8,9}, {EXIT,1,10,5} };

/* 24. Needle's Eye */
static const Box b24[] = {
  {S,6,0,0,1,9,7}, {S,6,0,8,1,9,4}, {S,6,0,7,1,4,1}, {S,6,5,7,1,4,1},
  {M,1,0,2,4,1,1}, {M,3,2,4,1,1,1}, {M,2,3,6,4,1,2},
  {M,7,3,7,2,1,1}, {M,10,5,9,1,1,3} };
static const Item i24[] = { {GEM,5,4,6}, {GEM,10,6,9}, {EXIT,10,6,11} };

/* 25. Eight Winds */
static const Box b25[] = {
  {M,5,0,5,2,1,2}, {S,8,1,2,1,1,1}, {S,3,2,4,1,1,1}, {M,1,3,10,1,1,1},
  {S,8,4,8,1,1,1}, {S,10,5,0,1,1,1}, {M,2,6,2,1,1,1}, {S,4,7,9,1,1,1},
  {M,9,8,7,1,1,1}, {M,6,9,1,2,1,1} };
static const Item i25[] = {
  {GEM,1,4,10}, {GEM,2,7,2}, {GEM,9,9,7}, {EXIT,6,10,1} };

/* 26. The Far Side */
static const Box b26[] = {
  {S,0,0,6,2,10,1}, {S,3,0,6,9,10,1}, {S,2,0,6,1,1,1}, {G,2,1,6,1,1,1},
  {S,2,2,6,1,8,1}, {M,1,0,2,4,1,4}, {M,1,0,7,3,1,3}, {M,6,2,4,1,1,1},
  {M,8,4,1,1,1,1}, {M,10,6,3,1,1,1}, {M,5,2,8,1,1,1}, {M,7,4,10,1,1,1},
  {M,9,6,9,2,1,1} };
static const Item i26[] = {
  {SWITCH,8,5,1}, {GEM,10,7,3}, {GEM,7,5,10}, {EXIT,10,7,9} };

/* 27. Fourfold */
static const Box b27[] = {
  {M,4,0,2,4,1,1}, {S,4,0,4,4,9,4}, {G,4,9,4,4,2,4}, {M,9,2,4,1,1,1},
  {M,10,4,6,1,1,1}, {M,9,6,8,1,1,1}, {M,7,8,9,1,1,1}, {M,5,8,10,1,1,1},
  {M,3,8,8,1,1,1}, {M,2,8,6,1,1,1}, {M,1,8,4,1,1,1} };
static const Item i27[] = {
  {GEM,9,3,4}, {GEM,9,7,8}, {GEM,5,9,10}, {GEM,2,9,6},
  {SWITCH,1,9,4}, {EXIT,5,9,5} };

#undef M
#undef S
#undef G

#define LEN(a) (sizeof(a) / sizeof((a)[0]))
#define ROOM(id, name, hint, x, y, z, theme) \
  {name, hint, b##id, LEN(b##id), i##id, LEN(i##id), x, y, z, theme}

static const Room rooms[] = {
  ROOM(1, "First Turn", "SHIFT/ALPHA: turn. Far can become near.", 1,5,2, DAWN),
  ROOM(2, "The Winding Tower", "Climb, turn, climb again.", 2,1,3, DUSK),
  ROOM(3, "Gatehouse", "Something hides behind the path. OK: use", 1,1,5, NIGHT),
  ROOM(4, "Depth Is a Rumour", "If it lines up, you can land on it.", 0,1,5, DAWN),
  ROOM(5, "The Broken Bridge", "Broken from every side but one.", 0,4,5, DAWN),
  ROOM(6, "Corner Stone", "Too far? Look from another side.", 0,2,1, DAWN),
  ROOM(7, "Behind the Curtain", "Walls have a back, too.", 1,1,4, DAWN),
  ROOM(8, "Zigzag", "One turn for every jump.", 1,1,1, DUSK),
  ROOM(9, "The Quiet Gate", "The switch sits off the path.", 0,1,5, DUSK),
  ROOM(10, "The Low Road", "Under first, then over.", 1,1,2, DUSK),
  ROOM(11, "Four Pillars", "Each pillar has one close neighbour.", 1,2,1, DUSK),
  ROOM(12, "Crossroads", "Two bridges share these stones.", 0,3,0, FROST),
  ROOM(13, "Hopscotch", "Take them in any order.", 1,2,1, FROST),
  ROOM(14, "The Caged Door", "The way out is inside the cage.", 1,1,8, FROST),
  ROOM(15, "The Long Way Down", "Turn before you drop.", 0,10,0, FROST),
  ROOM(16, "The Lighthouse", "Go around the light to reach it.", 3,1,3, FROST),
  ROOM(17, "Two Faces", "The nearest stone wins. Which is nearest?", 0,3,5, NIGHT),
  ROOM(18, "Hollow House", "Every house has a door.", 2,1,2, NIGHT),
  ROOM(19, "Switchback", "Up for the switch, back for the gate.", 1,1,1, NIGHT),
  ROOM(20, "Impossible Stairs", "Two flights, one corner.", 0,1,5, NIGHT),
  ROOM(21, "The Moat", "The island is not as far as it looks.", 0,1,0, ORCHID),
  ROOM(22, "The Shut Eye", "Open it, then find the way back.", 0,4,0, ORCHID),
  ROOM(23, "Skyline", "One rooftop is locked.", 0,2,0, ORCHID),
  ROOM(24, "Needle's Eye", "Keep the wall behind the stones.", 1,1,2, ORCHID),
  ROOM(25, "Eight Winds", "Do not look down.", 5,1,5, EMBER),
  ROOM(26, "The Far Side", "The other half is behind the wall.", 1,1,2, EMBER),
  ROOM(27, "Fourfold", "All four sides, all at once.", 4,1,2, EMBER),
};
#define NHAND ((int)LEN(rooms))
#define NGEN 120
#define NROOMS (NHAND + NGEN)

/* ---------- State ---------- */
static uint8_t world[H][N][N];                 /* [y][z][x] */
static struct { int32_t x, y, z, vy; bool ground, left; } p;
static const Room *room;
static int roomId, view, angle, rotDir, mode, jumpBuf, tick, pick;
static uint32_t got;                           /* one bit per item */
static bool moving;
static int fxTime;                             /* pickup sparkle */
static int32_t fxX, fxY, fxZ;

/* ---------- View <-> world ---------- */
static void to_view(int32_t x, int32_t z, int32_t *u, int32_t *d) {
  switch (view) {
    case 0:  *u = x;     *d = z;     break;
    case 1:  *u = z;     *d = L - x; break;
    case 2:  *u = L - x; *d = L - z; break;
    default: *u = L - z; *d = x;     break;
  }
}

static void from_view(int32_t u, int32_t d) {
  switch (view) {
    case 0:  p.x = u;     p.z = d;     break;
    case 1:  p.x = L - d; p.z = u;     break;
    case 2:  p.x = L - u; p.z = L - d; break;
    default: p.x = d;     p.z = L - u; break;
  }
}

static bool solid(int u, int y, int d) {
  if (u < 0 || u >= N || d < 0 || d >= N || y < 0 || y >= H) return false;
  switch (view) {
    case 0:  return world[y][d][u] != AIR;
    case 1:  return world[y][u][N-1-d] != AIR;
    case 2:  return world[y][N-1-d][N-1-u] != AIR;
    default: return world[y][N-1-u][d] != AIR;
  }
}

/* ---------- Collision ---------- */
static bool body_free(int32_t u, int32_t y, int dc) {
  for (int r = CELL(y); r <= CELL(y + BODY_H - 1); r++)
    for (int c = CELL(u - HALF_W); c <= CELL(u + HALF_W - 1); c++)
      if (solid(c, r, dc)) return false;
  return true;
}

/* Depth of the frontmost aligned block, or -1 if it can't be reached. */
static int align_depth(int32_t u, int row, int dc) {
  int c = CELL(u);
  for (int k = 0; k < N; k++) {
    if (!solid(c, row, k)) continue;
    int s = k < dc ? -1 : 1;
    for (int i = dc; i != k; i += s)
      if (solid(c, row + 1, i)) return -1;
    return body_free(u, (row + 1) * T, k) ? k : -1;
  }
  return -1;
}

static void spawn(void) {
  p.x = room->sx * T + T / 2;
  p.y = room->sy * T;
  p.z = room->sz * T + T / 2;
  p.vy = 0;
  p.ground = false;
}

static void step_player(int dir, bool jump) {
  int32_t u, d;
  to_view(p.x, p.z, &u, &d);
  int dc = CELL(d);

  moving = dir != 0;
  if (dir) {
    p.left = dir < 0;
    int32_t nu = u + dir * WALK;
    if (nu < HALF_W) nu = HALF_W;
    if (nu > L - HALF_W) nu = L - HALF_W;
    if (body_free(nu, p.y, dc)) u = nu;
  }

  if (jump && p.ground) { p.vy = JUMP; jumpBuf = 0; }
  p.vy -= GRAV;
  if (p.vy < -MAXFALL) p.vy = -MAXFALL;
  p.ground = false;
  int32_t ny = p.y + p.vy;

  if (p.vy > 0) {
    if (body_free(u, ny, dc)) p.y = ny; else p.vy = 0;
  } else {
    int row = CELL(ny);
    bool land = false;
    if (row < CELL(p.y)) {
      for (int c = CELL(u - HALF_W); c <= CELL(u + HALF_W - 1); c++)
        if (solid(c, row, dc)) land = true;
      if (!land) {
        int k = align_depth(u, row, dc);
        if (k >= 0) { dc = k; land = true; }
      }
    }
    if (land) { p.y = (row + 1) * T; p.vy = 0; p.ground = true; }
    else p.y = ny;
  }
  from_view(u, dc * T + T / 2);
  if (p.y < -2 * T) spawn();
}

/* Column of the block that really carries the player. */
static int support_col(int32_t u, int row, int dc) {
  int c = CELL(u);
  if (solid(c, row, dc)) return c;
  int a = CELL(u - HALF_W);
  return solid(a, row, dc) ? a : CELL(u + HALF_W - 1);
}

/* The centre cell is always free, so turning can't embed the player. */
static void start_rotation(int dir) {
  int32_t u, d;
  to_view(p.x, p.z, &u, &d);
  int c = support_col(u, CELL(p.y) - 1, CELL(d));
  if (u < c * T + 1) u = c * T + 1;
  if (u > c * T + T - 1) u = c * T + T - 1;
  from_view(u, d);
  rotDir = dir;
}

static void step_rotation(void) {
  angle = (angle + rotDir) & 31;
  if (angle & 7) return;
  view = angle >> 3;
  rotDir = 0;
  int32_t u, d;
  to_view(p.x, p.z, &u, &d);
  from_view(u, CELL(d) * T + T / 2);
}

/* ---------- Room solver: a bot using the real physics ---------- */
static uint8_t seen[NCELLS], dist[NCELLS];
static uint16_t queue[NCELLS];
typedef struct { uint8_t run, jump, hold; } Move;
static const Move moves[] = {
  {0,1,0}, {0,0,8}, {0,0,60}, {0,1,4}, {0,1,8}, {5,1,8}, {5,1,14}, {5,1,60}
};

/* Plays one move; returns the cell where the bot settles, or -1. */
static int try_move(const Move *m, int dir) {
  bool air = false;
  int end = m->run + m->hold;
  for (int f = 0; f < 100; f++) {
    step_player(f < end ? dir : 0, m->jump && f == m->run);
    if (p.y < 0) return -1;
    if (!p.ground) { air = true; continue; }
    if (!air && f + 1 < end) continue;
    int32_t u, d;
    to_view(p.x, p.z, &u, &d);
    int y = CELL(p.y);
    if (y >= H) return -1;
    from_view(support_col(u, y - 1, CELL(d)) * T + T / 2, d);
    return (y * N + CELL(p.z)) * N + CELL(p.x);
  }
  return -1;
}

/* Breadth-first search from a cell, using the views in the mask. */
static int solve(int start, int views) {
  int count = 1;
  memset(seen, 0, sizeof seen);
  queue[0] = start;
  dist[0] = 0;
  seen[start] = 1;
  for (int q = 0; q < count; q++) {
    int at = queue[q];
    for (int v = 0; v < 4; v++) {
      if (!(views >> v & 1)) continue;
      for (int k = 0; k < (int)LEN(moves) * 2; k++) {
        const Move *m = &moves[k >> 1];
        if (!m->hold && (k & 1)) continue;
        view = v;
        p.x = (at % N) * T + T / 2;
        p.z = (at / N % N) * T + T / 2;
        p.y = (at / (N * N)) * T;
        p.vy = 0;
        p.ground = true;
        int to = try_move(m, (k & 1) ? 1 : -1);
        if (to < 0 || seen[to]) continue;
        seen[to] = 1;
        queue[count] = to;
        dist[count++] = dist[q] + 1;
      }
    }
  }
  return count;
}

/* ---------- Room generator ---------- */
static uint32_t rng;
static Item genItems[8];
static char genName[28];
static Room genRoom;

static int rnd(int n) {
  rng ^= rng << 13;
  rng ^= rng >> 17;
  rng ^= rng << 5;
  return (int)((rng >> 8) % (uint32_t)n);
}

static bool open_at(int x, int y, int z) {
  if (x < 0 || x >= N || z < 0 || z >= N || y >= H) return false;
  return y < 0 || world[y][z][x] == AIR;
}

static bool has_room(int x, int y, int z) {
  return open_at(x, y, z) && open_at(x, y + 1, z) && open_at(x, y + 2, z);
}

static void build(int lv) {
  static const int8_t rise[8] = {2, 1, 2, 1, 0, -1, 1, 2};
  memset(world, 0, sizeof world);
  int cx = 1 + rnd(N - 2), cy = rnd(3), cz = rnd(N), last = 0;
  for (int i = -1; i <= 1; i++) world[cy][cz][cx + i] = MOSS;
  genRoom.sx = cx;
  genRoom.sy = cy + 1;
  genRoom.sz = cz;

  int count = 7 + lv / 12;
  for (int i = 0; i < count; i++) {
    for (int t = 0; t < 16; t++) {
      int32_t u, d;
      view = (last + 1 + rnd(3)) & 3;
      to_view(cx * T + T / 2, cz * T + T / 2, &u, &d);
      int dy = rise[rnd(8)], gap = 1 + rnd(2);
      if (lv >= 40 && dy <= 0 && rnd(2)) gap = 3;
      int nu = CELL(u) + (rnd(2) ? gap : -gap), ny = cy + dy;
      if (nu < 0 || nu >= N || ny < 0 || ny > 10) continue;
      from_view(nu * T + T / 2, rnd(N) * T + T / 2);
      int nx = CELL(p.x), nz = CELL(p.z);
      if ((nx == cx && nz == cz) || !has_room(nx, ny, nz)) continue;

      int type = rnd(4) ? MOSS : STONE;
      world[ny][nz][nx] = type;
      if (rnd(2)) {
        int ex = nx, ez = nz;
        if (rnd(2)) ex++; else ez++;
        if (has_room(ex, ny, ez)) world[ny][ez][ex] = type;
      }
      for (int k = 1, deep = rnd(4); k <= deep; k++) {
        int y = ny - k;
        if (y < 0 || !open_at(nx, y, nz) || !open_at(nx, y - 1, nz) ||
            !open_at(nx, y - 2, nz)) break;
        world[y][nz][nx] = STONE;
      }
      last = view;
      cx = nx; cy = ny; cz = nz;
      break;
    }
  }
}

static void set_item(int i, int kind, int at) {
  genItems[i] = (Item){kind, at % N, at / (N * N), at / N % N};
}

static void generate(int lv) {
  static const char *const adj[12] = {
    "Amber", "Silent", "Drifting", "Crooked", "Hidden", "Pale",
    "Broken", "Distant", "Sunken", "Twisted", "Burning", "Last"};
  static const char *const noun[10] = {
    "Steps", "Garden", "Arches", "Ledge", "Terrace",
    "Spire", "Reef", "Passage", "Court", "Crown"};
  strcpy(genName, adj[lv / 10 % 12]);
  strcat(genName, " ");
  strcat(genName, noun[lv % 10]);
  genRoom.name = genName;
  genRoom.hint = "Bring every gem to the door.";
  genRoom.items = genItems;
  genRoom.nbox = 0;
  genRoom.theme = lv / 20 % 6;
  rng = ((uint32_t)lv * 2654435761u + 12345u) | 1u;

  for (int attempt = 0; attempt < 30; attempt++) {
    bool final = attempt == 29;
    int gems = final ? 1 : lv < 20 ? 2 : lv < 70 ? 3 : 4;
    int need = 4 + lv / 20 - attempt / 4;
    if (need < 2) need = 2;

    build(lv);
    int start = (genRoom.sy * N + genRoom.sz) * N + genRoom.sx;
    int count = solve(start, 15);
    if (!final && (dist[count - 1] < need || count < gems + 3)) continue;

    int door = queue[count - 1], n = 0;
    for (int g = 1; g <= gems; g++)
      set_item(n++, GEM, queue[count * g / (gems + 1)]);
    set_item(n++, EXIT, door);

    /* The door should need at least one turn. */
    solve(start, 1);
    if (seen[door] && attempt < 24) continue;

    if (lv % 3 == 2 && door != start) {
      uint8_t *cell = &world[0][0][0] + door;
      *cell = GATE;
      count = solve(start, 15);
      int sw = 0;
      for (int j = count * 2 / 3; j > 0 && !sw; j--) {
        bool used = false;
        for (int g = 0; g < gems; g++) {
          const Item *it = &genItems[g];
          if ((it->y * N + it->z) * N + it->x == queue[j]) used = true;
        }
        if (!used) sw = queue[j];
      }
      if (sw) {
        set_item(n++, SWITCH, sw);
        genRoom.hint = "The door is sealed. Find the switch.";
      } else {
        *cell = AIR;
      }
    }
    genRoom.nitem = n;
    return;
  }
}

/* ---------- Colours and textures ---------- */
static uint8_t hType[H][COLS], hShade[H][COLS], hTex[H][COLS], hZ[H][COLS];
static eadk_color_t strip[320 * 16];
static uint16_t pal[5][8][7];
static uint16_t skyLine[208], cloudLine[208], farLine[208];
static uint8_t tex[5][16][16];
static int cachedAngle = -1;
static float ca, sa;

static uint16_t mix(uint16_t a, uint16_t b, int k) {      /* k / 64 */
  int r = ((a >> 11) * (64 - k) + (b >> 11) * k) >> 6;
  int g = (((a >> 5) & 63) * (64 - k) + ((b >> 5) & 63) * k) >> 6;
  int l = ((a & 31) * (64 - k) + (b & 31) * k) >> 6;
  return (r << 11) | (g << 5) | l;
}

static void load_theme(const Theme *th) {
  for (int y = 0; y < 208; y++) {
    skyLine[y] = mix(th->top, th->bottom, y * 64 / 208);
    cloudLine[y] = mix(skyLine[y], 0xFFFF, th->stars ? 7 : 26);
    farLine[y] = mix(skyLine[y], th->stone, 20);
  }
  const uint16_t body[5] = {0, th->stone, th->earth, RGB(200,70,90), th->earth};
  uint16_t shadow = mix(th->top, 0, 24);
  for (int t = 1; t < 5; t++) {
    const uint16_t c[7] = {
      mix(body[t], 0, 34), mix(body[t], 0, 16), body[t],
      mix(body[t], 0xFFFF, 18), mix(th->grass, 0, 22), th->grass,
      mix(th->grass, 0xFFFF, 22)};
    for (int s = 0; s < 8; s++)
      for (int i = 0; i < 7; i++) pal[t][s][i] = mix(c[i], shadow, s * 6);
  }
}

static void make_textures(void) {
  static const uint8_t fringe[16] = {4,5,5,3,3,4,6,6,5,3,4,4,5,7,5,3};
  static const uint8_t wave[16] = {0,0,1,1,2,2,2,1,1,0,0,0,1,1,1,0};
  for (int y = 0; y < 16; y++)
    for (int x = 0; x < 16; x++) {
      int s = 2;
      if (y == 7 || y == 15 || x == (y < 7 ? 15 : 7)) s = 1;
      else if (y == 0 || y == 8 || x == (y < 7 ? 0 : 8)) s = 3;
      if ((y == 3 && (x == 4 || x == 5)) || (y == 11 && x == 12) ||
          (y == 12 && x == 2)) s = 1;
      int v = (y + wave[x]) % 6;
      int e = v == 0 ? 1 : v == 1 ? 3 : 2;
      if ((x * 7 + y * 11) % 29 == 0) e = 0;
      int bars = (x & 3) == 0 ? 0 : (x & 3) == 1 ? 3 : 2;
      if (y == 3 || y == 12) bars = 1;
      int f = fringe[x];
      tex[STONE][y][x] = s;
      tex[MOSS][y][x] = e;
      tex[GATE][y][x] = bars;
      tex[GRASS][y][x] = y > f ? e : y == f ? 0 : y == 0 ? 6 : y == f-1 ? 4 : 5;
    }
}

/* ---------- Rendering: cached orthographic raycaster ---------- */
static float sin32(int a) {
  static const int16_t s[9] = {0,799,1567,2276,2896,3406,3784,4017,4096};
  a &= 31;
  int r = a & 7, q = a >> 3;
  int v = (q & 1) ? s[8 - r] : s[r];
  return (q & 2 ? -v : v) / 4096.0f;
}

static void build_hits(int a) {
  sa = sin32(a);
  ca = sin32(a + 8);
  float dx = -sa, dz = ca;
  float adx = dx < 0 ? -dx : dx, adz = dz < 0 ? -dz : dz;
  float tdx = adx > 0 ? 1 / adx : 1e9f, tdz = adz > 0 ? 1 / adz : 1e9f;
  memset(hType, 0, sizeof hType);

  for (int col = 0; col < COLS; col++) {
    float uo = (col + 0.5f - 160) / 16.0f;
    float ox = N / 2 + ca * uo - dx * RAY0;
    float oz = N / 2 + sa * uo - dz * RAY0;
    int ix = (int)(ox + 32) - 32, iz = (int)(oz + 32) - 32;
    float tx = dx > 0 ? (ix + 1 - ox) * tdx : dx < 0 ? (ox - ix) * tdx : 1e9f;
    float tz = dz > 0 ? (iz + 1 - oz) * tdz : dz < 0 ? (oz - iz) * tdz : 1e9f;
    float t = 0;
    bool xface = false;
    int left = H;

    while (t < 2 * RAY0 && left) {
      if (ix >= 0 && ix < N && iz >= 0 && iz < N) {
        float f = xface ? oz + dz * t : ox + dx * t;
        int texx = (int)((f + 32) * 16) & 15;
        int sh = (int)((t - 3) * 0.42f + (1 - (xface ? adx : adz)) * 2);
        if (sh < 0) sh = 0;
        if (sh > 7) sh = 7;
        for (int y = 0; y < H; y++) {
          int b = world[y][iz][ix];
          if (!b || hType[y][col]) continue;
          if (b == MOSS && (y == H - 1 || !world[y + 1][iz][ix])) b = GRASS;
          bool under = y == 0 || !world[y - 1][iz][ix];
          hType[y][col] = b;
          hShade[y][col] = sh;
          hTex[y][col] = texx | (under ? 32 : 0);
          hZ[y][col] = (uint8_t)(t * 8);
          left--;
        }
      }
      if (tx < tz) { t = tx; tx += tdx; ix += dx > 0 ? 1 : -1; xface = true; }
      else         { t = tz; tz += tdz; iz += dz > 0 ? 1 : -1; xface = false; }
    }
  }

  /* Darken silhouettes so that separate depths stay readable. */
  for (int y = 0; y < H; y++)
    for (int c = 1; c < COLS - 1; c++) {
      if (!hType[y][c]) continue;
      int z = hZ[y][c] + 6;
      if (!hType[y][c-1] || hZ[y][c-1] > z || !hType[y][c+1] || hZ[y][c+1] > z)
        hShade[y][c] = hShade[y][c] > 5 ? 7 : hShade[y][c] + 2;
    }
  cachedAngle = a;
}

/* ---------- Backdrop ---------- */
typedef struct { int16_t x; uint8_t y, w, h, far; } Patch;
static const Patch patches[] = {
  {20,30,90,14,0}, {50,18,44,12,0}, {200,70,120,12,0}, {226,60,50,10,0},
  {380,24,80,12,0}, {400,36,110,10,0}, {540,88,84,12,0}, {560,78,36,10,0},
  {120,120,60,8,1}, {128,128,44,8,1}, {138,136,22,10,1}, {142,104,14,16,1},
  {330,96,40,8,1}, {338,104,24,8,1}, {344,112,10,8,1},
  {470,140,90,8,1}, {482,148,62,10,1}, {500,158,28,12,1},
  {490,118,12,22,1}, {520,126,20,14,1},
};

static void dot(int x, int y, int size, uint16_t color, int band) {
  y -= band * 16;
  for (int j = y; j < y + size; j++)
    for (int i = x; i < x + size; i++)
      if (i >= 0 && i < 320 && j >= 0 && j < 16) strip[j * 320 + i] = color;
}

static void backdrop(int band) {
  int y0 = band * 16;
  for (int y = 0; y < 16; y++) {
    eadk_color_t *o = &strip[y * 320];
    uint16_t c = skyLine[y0 + y];
    for (int x = 0; x < 320; x++) o[x] = c;
  }
  bool stars = themes[room->theme].stars;
  for (int i = 0; i < 28; i++) {
    if (stars) {
      if (((tick >> 4) + i) % 7)
        dot(i * 97 % 320, i * 53 % 150, 1 + (i % 5 == 0), 0xE73C, band);
    } else {
      dot((i * 97 + (tick >> 1)) % 320, (i * 53 + (tick >> 2)) % 208, 1,
          0xFFFF, band);
    }
  }
  for (int i = 0; i < (int)LEN(patches); i++) {
    const Patch *q = &patches[i];
    int a = q->y > y0 ? q->y - y0 : 0, b = q->y + q->h - y0;
    if (b > 16) b = 16;
    if (a >= b) continue;
    int x = (q->x + angle * 20 + (q->far ? 0 : tick >> 3)) % 640;
    if (x + q->w > 640) x -= 640;
    int x1 = x + q->w;
    if (x < 0) x = 0;
    if (x1 > 320) x1 = 320;
    for (int y = a; y < b; y++) {
      uint16_t c = q->far ? farLine[y0 + y] : cloudLine[y0 + y];
      for (int k = x; k < x1; k++) strip[y * 320 + k] = c;
    }
  }
}

/* ---------- Sprites ---------- */
static const char *const sprBody[12] = {
  "......tt....", "...ooototo..", "..ohhhhhho..", ".ohhyyyyyho.",
  ".ohyyeyyeyo.", ".ohyyeyyeyo.", "..oyyyyyyo..", ".sssssssso..",
  "ssohcccho...", "..occcccco..", "..occcccco..", "..occcccco.."
};
static const char *const legs[4][2] = {
  {"...oo..oo...", "...oo..oo..."}, {"..oo....oo..", "..oo....oo.."},
  {"....oooo....", "....oooo...."}, {"...oo..oo...", "............"}
};
static const char *const sprGem[8] = {
  "...oo...", "..ollo..", ".ollggo.", "ollggggo",
  "oggggggo", ".oggggo.", "..oggo..", "...oo..."
};
static const char *const sprSwitch[4] =
  {"...rr...", "...rr...", "..oooo..", ".oooooo."};
static const char *const sprExit[14] = {
  "..oooooo..", ".okkkkkko.", "okkxxxxkko", "okxxxxxxko", "okxxxxxxko",
  "okxxxxxxko", "okxxxxxxko", "okxxxxxxko", "okxxxxxxko", "okxxxxxxko",
  "okxxxxxxko", "okxxxxxxko", "okxxxxxxko", "oooooooooo"
};
static bool lit;   /* switch on, or exit open, for the sprite being drawn */

static uint16_t ink(char c) {
  switch (c) {
    case 'o': return RGB(24,20,36);
    case 'y': return RGB(255,222,170);
    case 'h': return RGB(40,150,140);
    case 't': return RGB(150,225,90);
    case 's': return RGB(240,96,80);
    case 'c': return RGB(56,104,190);
    case 'k': return RGB(150,130,170);
    case 'l': return 0xFFFF;
    case 'g': return (tick >> 3) & 1 ? RGB(90,235,235) : RGB(120,190,255);
    case 'r': return lit ? RGB(70,240,70) : RGB(250,60,50);
    case 'x': return !lit ? RGB(60,50,76)
                   : (tick >> 3) & 1 ? RGB(255,240,150) : RGB(255,210,110);
    default:  return RGB(24,20,36);
  }
}

static void sprite(const char *const *rows, int h, int cx, int top,
                   int depth, bool flip, bool ghost, int band) {
  int w = (int)strlen(rows[0]), y0 = band * 16, r = H - 1 - band;
  for (int j = 0; j < h; j++) {
    int y = top + j - y0;
    if (y < 0 || y >= 16) continue;
    for (int i = 0; i < w; i++) {
      char c = rows[j][flip ? w - 1 - i : i];
      int x = cx - w / 2 + i;
      if (c == '.' || x < 0 || x >= 320) continue;
      bool hidden = hType[r][x] && hZ[r][x] < depth;
      if (!hidden) strip[y * 320 + x] = ink(c);
      else if (ghost && ((x + y) & 1)) strip[y * 320 + x] = 0xE71C;
    }
  }
}

static void project(int32_t x, int32_t z, int *sx, int *depth) {
  float fx = (x - L / 2) / (float)T, fz = (z - L / 2) / (float)T;
  *sx = (int)(160.5f + (ca * fx + sa * fz) * 16);
  *depth = (int)((RAY0 - sa * fx + ca * fz) * 8);
}

static bool all_gems(void) {
  for (int i = 0; i < room->nitem; i++)
    if (room->items[i].kind == GEM && !(got >> i & 1)) return false;
  return true;
}

static void draw_blocks(int r) {
  static const uint8_t tuft[16] = {0,2,0,0,3,1,0,0,0,4,2,0,0,1,3,0};
  const uint8_t *ht = hType[r], *hs = hShade[r], *hx = hTex[r];
  for (int y = 0; y < 16; y++) {
    eadk_color_t *o = &strip[y * 320];
    for (int c = 0; c < COLS; c++) {
      int t = ht[c];
      if (!t) continue;
      int s = hs[c];
      if (y == 15 && (hx[c] & 32)) s = 7;
      o[c] = pal[t][s][tex[t][y][hx[c] & 15]];
    }
  }
  if (r == 0) return;
  /* Blades of grass standing on the row below. */
  for (int c = 0; c < COLS; c++) {
    if (hType[r-1][c] != GRASS) continue;
    if (ht[c] && hZ[r][c] <= hZ[r-1][c]) continue;
    int n = tuft[hTex[r-1][c] & 15];
    for (int k = 1; k <= n; k++)
      strip[(16 - k) * 320 + c] = pal[GRASS][hShade[r-1][c]][k == n ? 6 : 5];
  }
}

static void draw_world(bool showPlayer) {
  static const int8_t fdx[8] = {0,2,3,2,0,-2,-3,-2};
  static const int8_t fdy[8] = {-3,-2,0,2,3,2,0,-2};
  if (cachedAngle != angle) build_hits(angle);
  bool open = all_gems();

  for (int band = 0; band < H; band++) {
    backdrop(band);
    draw_blocks(H - 1 - band);
    for (int i = 0; i < room->nitem; i++) {
      const Item *it = &room->items[i];
      bool on = got >> i & 1;
      if (it->kind == GEM && on) continue;
      int sx, dep, foot = (H - it->y) * 16;
      project(it->x * T + T / 2, it->z * T + T / 2, &sx, &dep);
      if (it->kind == GEM) {
        int bob = (tick >> 3) & 3;
        if (bob == 3) bob = 1;
        sprite(sprGem, 8, sx, foot - 11 - bob, dep, false, false, band);
      } else if (it->kind == SWITCH) {
        lit = on;
        sprite(sprSwitch, 4, sx, foot - 4, dep, false, false, band);
      } else {
        lit = open;
        sprite(sprExit, 14, sx, foot - 14, dep, false, false, band);
      }
    }
    if (showPlayer) {
      int sx, dep, top = H * 16 - p.y / PX - 14;
      int pose = !p.ground ? 3 : moving ? 1 + ((tick >> 2) & 1) : 0;
      int bob = pose == 0 ? (tick >> 4) & 1 : 0;
      project(p.x, p.z, &sx, &dep);
      sprite(legs[pose], 2, sx, top + 12, dep, p.left, true, band);
      sprite(sprBody, 12, sx, top + bob, dep, p.left, true, band);
      if (fxTime) {
        int age = 16 - fxTime;
        project(fxX, fxZ, &sx, &dep);
        top = H * 16 - fxY / PX - 8;
        for (int i = 0; i < 8; i++)
          dot(sx + fdx[i] * age / 2, top + fdy[i] * age / 2, 2,
              (i & 1) ? 0xFFFF : RGB(120,240,240), band);
      }
    }
    eadk_display_push_rect((eadk_rect_t){0, 16 + band * 16, 320, 16}, strip);
  }
}

/* ---------- Interface ---------- */
static void bar(int y, const char *s) {
  uint16_t back = RGB(24,20,36);
  eadk_display_push_rect_uniform((eadk_rect_t){0, y, 320, 16}, back);
  eadk_display_draw_string(s, (eadk_point_t){4, y + 1}, false, 0xFFFF, back);
}

static int append(char *s, int n, const char *add) {
  while (*add && n < 44) s[n++] = *add++;
  s[n] = 0;
  return n;
}

static int append_number(char *s, int n, int v) {
  char d[4] = {'0' + v / 100 % 10, '0' + v / 10 % 10, '0' + v % 10, 0};
  return append(s, n, d);
}

static void hud(void) {
  char s[48];
  int n = 0;
  if (mode == TITLE) {
    bar(0, "FOURFOLD   Left/right: 1   Up/down: 10");
    n = append(s, n, "OK: play  Room ");
    n = append_number(s, n, pick + 1);
    n = append(s, n, "  ");
    append(s, n, pick < NHAND ? rooms[pick].name : "Shifting Isles");
    bar(224, s);
  } else if (mode == PAUSE) {
    bar(0, "PAUSED   Arrows: move/jump  SHIFT/ALPHA: turn");
    bar(224, "OK: resume  DOWN: room start  BACK: title");
  } else if (mode == END) {
    bar(0, "The four sides are one again. Well done!");
    bar(224, "OK: title   HOME: quit");
  } else {
    int have = 0, total = 0;
    for (int i = 0; i < room->nitem; i++)
      if (room->items[i].kind == GEM) { total++; have += got >> i & 1; }
    n = append_number(s, n, roomId + 1);
    n = append(s, n, " ");
    n = append(s, n, room->name);
    n = append(s, n, "  Gems ");
    char g[4] = {'0' + have, '/', '0' + total, 0};
    append(s, n, g);
    bar(0, s);
    bar(224, room->hint);
  }
}

static void load_room(int id) {
  roomId = id;
  if (id < NHAND) {
    room = &rooms[id];
    memset(world, 0, sizeof world);
    for (int i = 0; i < room->nbox; i++) {
      const Box *b = &room->boxes[i];
      for (int y = b->y; y < b->y + b->h; y++)
        for (int z = b->z; z < b->z + b->d; z++)
          for (int x = b->x; x < b->x + b->w; x++)
            world[y][z][x] = b->type;
    }
  } else {
    bar(224, "Building the room...");
    room = &genRoom;
    generate(id - NHAND);
  }
  load_theme(&themes[room->theme]);
  got = 0;
  view = angle = rotDir = jumpBuf = fxTime = 0;
  cachedAngle = -1;
  p.left = false;
  spawn();
}

static void set_mode(int m) { mode = m; hud(); }

static void touch_items(bool use) {
  int x = CELL(p.x), y = CELL(p.y), z = CELL(p.z);
  for (int i = 0; i < room->nitem; i++) {
    const Item *it = &room->items[i];
    if (it->x != x || it->y != y || it->z != z) continue;
    bool done = got >> i & 1;
    if (it->kind == GEM && !done) {
      got |= 1u << i;
      fxTime = 16; fxX = p.x; fxY = p.y; fxZ = p.z;
      hud();
      if (all_gems()) bar(224, "The exit is glowing!");
    } else if (it->kind == SWITCH && use && !done) {
      got |= 1u << i;
      fxTime = 16; fxX = p.x; fxY = p.y; fxZ = p.z;
      uint8_t *w = &world[0][0][0];
      for (unsigned k = 0; k < sizeof world; k++)
        if (w[k] == GATE) w[k] = AIR;
      cachedAngle = -1;
      bar(224, "A gate opens somewhere...");
    } else if (it->kind == EXIT && all_gems() && p.ground) {
      if (roomId + 1 < NROOMS) { load_room(roomId + 1); hud(); }
      else set_mode(END);
      return;
    }
  }
}

/* ---------- Main loop ---------- */
#define DOWN(s, k) eadk_keyboard_key_down((s), (k))

static void update(eadk_keyboard_state_t held, eadk_keyboard_state_t hit) {
  bool ok = DOWN(hit, eadk_key_ok) || DOWN(hit, eadk_key_exe);
  bool back = DOWN(hit, eadk_key_back);
  tick++;

  if (mode == TITLE) {
    if ((tick & 3) == 0) angle = (angle + 1) & 31;
    int move = DOWN(hit, eadk_key_right) - DOWN(hit, eadk_key_left)
             + 10 * (DOWN(hit, eadk_key_up) - DOWN(hit, eadk_key_down));
    if (move) { pick = (pick + move + NROOMS) % NROOMS; hud(); }
    if (ok) { load_room(pick); set_mode(PLAY); }
    return;
  }
  if (mode == PAUSE) {
    if (ok) set_mode(PLAY);
    else if (DOWN(hit, eadk_key_down)) {
      if (!rotDir) spawn();
      set_mode(PLAY);
    } else if (back) { pick = roomId; load_room(1); set_mode(TITLE); }
    return;
  }
  if (mode == END) {
    if (ok) { pick = 0; load_room(1); set_mode(TITLE); }
    return;
  }
  if (fxTime) fxTime--;
  if (back) { set_mode(PAUSE); return; }
  if (rotDir) { step_rotation(); return; }
  if (p.ground) {
    if (DOWN(hit, eadk_key_shift)) { start_rotation(1);  return; }
    if (DOWN(hit, eadk_key_alpha)) { start_rotation(-1); return; }
  }
  if (DOWN(hit, eadk_key_up)) jumpBuf = 4;
  else if (jumpBuf) jumpBuf--;
  step_player(DOWN(held, eadk_key_right) - DOWN(held, eadk_key_left),
              jumpBuf > 0);
  touch_items(ok);
}

int main(int argc, char *argv[]) {
  (void)argc; (void)argv;
  make_textures();
  load_room(1);
  set_mode(TITLE);
  eadk_keyboard_state_t prev = eadk_keyboard_scan();
  uint64_t next = eadk_timing_millis();

  while (true) {
    eadk_keyboard_state_t now = eadk_keyboard_scan();
    if (DOWN(now, eadk_key_home)) return 0;
    eadk_keyboard_state_t hit = now & ~prev;
    prev = now;

    int steps = 0;
    do {
      update(now, hit);
      hit = 0;
      next += FRAME_MS;
    } while (++steps < 3 && eadk_timing_millis() >= next);

    eadk_display_wait_for_vblank();
    draw_world(mode == PLAY || mode == PAUSE);

    uint64_t t = eadk_timing_millis();
    if (t < next) eadk_timing_msleep((uint32_t)(next - t));
    else if (t > next + 100) next = t;
  }
}
