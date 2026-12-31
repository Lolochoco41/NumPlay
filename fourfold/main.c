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
#define COLS 160
#define RAY0 9.0f
#define FRAME_MS 33

enum { AIR, STONE, MOSS, GATE };
enum { GEM, SWITCH, EXIT };
enum { TITLE, PLAY, PAUSE, END };

typedef struct { uint8_t type, x, y, z, w, h, d; } Box;
typedef struct { uint8_t kind, x, y, z; } Item;
typedef struct {
  const char *name, *hint;
  const Box *boxes;  uint8_t nbox;
  const Item *items; uint8_t nitem;
  uint8_t sx, sy, sz;
  uint16_t sky, stone, moss;
} Room;

/* ---------- Rooms ---------- */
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

/* 27. Fourfold (final) */
static const Box b27[] = {
  {M,4,0,2,4,1,1}, {S,4,0,4,4,9,4}, {G,4,9,4,4,2,4}, {M,9,2,4,1,1,1},
  {M,10,4,6,1,1,1}, {M,9,6,8,1,1,1}, {M,7,8,9,1,1,1}, {M,5,8,10,1,1,1},
  {M,3,8,8,1,1,1}, {M,2,8,6,1,1,1}, {M,1,8,4,1,1,1} };
static const Item i27[] = {
  {GEM,9,3,4}, {GEM,9,7,8}, {GEM,5,9,10}, {GEM,2,9,6},
  {SWITCH,1,9,4}, {EXIT,5,9,5} };

/* Themes: sky, stone, moss */
#define DAWN   0x3A6F, 0x9CD3, 0x5DEB
#define DUSK   0x4150, 0xB48D, 0xE5A8
#define NIGHT  0x2947, 0x7BD1, 0x4D99
#define FROST  0x5D1A, 0xAD9A, 0xE77E
#define EMBER  0x5104, 0x8B2C, 0xF4A7
#define ORCHID 0x4A10, 0x9C16, 0xDC98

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
  ROOM(27, "Fourfold", "All four sides, one last time.", 4,1,2, EMBER),
};
#define NROOMS ((int)LEN(rooms))
static int pick;                         /* room chosen on the title */

/* ---------- State ---------- */
static uint8_t world[H][N][N];                 /* [y][z][x] */
static struct { int32_t x, y, z, vy; bool ground, left; } p;
static const Room *room;
static int roomId, view, angle, rotDir, mode, jumpBuf, tick;
static uint32_t got;                           /* one bit per item */
static bool moving;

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

/* The centre cell is always free, so turning can't embed the player. */
static void start_rotation(int dir) {
  int32_t u, d;
  to_view(p.x, p.z, &u, &d);
  int dc = CELL(d), row = CELL(p.y) - 1, c = CELL(u);
  if (!solid(c, row, dc)) {
    int a = CELL(u - HALF_W), b = CELL(u + HALF_W - 1);
    c = solid(a, row, dc) ? a : b;
  }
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

/* ---------- Rendering: cached orthographic raycaster ---------- */
static uint8_t hType[H][COLS], hShade[H][COLS], hTex[H][COLS], hZ[H][COLS];
static eadk_color_t strip[320 * 16];
static uint16_t pal[4][8][3];
static int cachedAngle = -1;
static float ca, sa;

static float sin32(int a) {
  static const int16_t s[9] = {0,799,1567,2276,2896,3406,3784,4017,4096};
  a &= 31;
  int r = a & 7, q = a >> 3;
  int v = (q & 1) ? s[8 - r] : s[r];
  return (q & 2 ? -v : v) / 4096.0f;
}

static uint16_t scale(uint16_t c, int k) {     /* k / 16 */
  int r = ((c >> 11) * k) >> 4;
  int g = (((c >> 5) & 63) * k) >> 4;
  int b = ((c & 31) * k) >> 4;
  if (r > 31) r = 31;
  if (g > 63) g = 63;
  if (b > 31) b = 31;
  return (r << 11) | (g << 5) | b;
}

static void build_hits(int a) {
  sa = sin32(a);
  ca = sin32(a + 8);
  float dx = -sa, dz = ca;
  float adx = dx < 0 ? -dx : dx, adz = dz < 0 ? -dz : dz;
  float tdx = adx > 0 ? 1 / adx : 1e9f, tdz = adz > 0 ? 1 / adz : 1e9f;
  memset(hType, 0, sizeof hType);

  for (int col = 0; col < COLS; col++) {
    float uo = (col * 2 + 1 - 160) / 16.0f;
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
        for (int y = 0; y < H; y++)
          if (!hType[y][col] && world[y][iz][ix]) {
            hType[y][col] = world[y][iz][ix];
            hShade[y][col] = sh;
            hTex[y][col] = texx;
            hZ[y][col] = (uint8_t)(t * 8);
            left--;
          }
      }
      if (tx < tz) { t = tx; tx += tdx; ix += dx > 0 ? 1 : -1; xface = true; }
      else         { t = tz; tz += tdz; iz += dz > 0 ? 1 : -1; xface = false; }
    }
  }
  cachedAngle = a;
}

static int texel(int type, int x, int y) {     /* 0 dark, 1 base, 2 light */
  x >>= 1;
  if (type == GATE) return (x & 1) ? 0 : (y == 7 ? 2 : 1);
  if (type == MOSS && y < 4 + ((x * 5) & 3)) return y < 2 ? 2 : 1;
  if (y == 15 || y == 7) return 0;
  if (x == (y < 7 ? 2 : 6)) return 0;
  return (y == 0 || y == 8) ? 2 : 1;
}

/* ---------- Sprites ---------- */
static const char *const sprBody[12] = {
  "...oooo...", "..oyyyyo..", ".oyyyyyyo.", ".oyyeyeyo.",
  ".oyyeyeyo.", ".oyyyyyyo.", "..osssso..", ".ossssssso",
  "..occcco..", ".occcccco.", ".occcccco.", ".occcccco."
};
static const char *const legs[4][2] = {
  {"..oo..oo..", "..oo..oo.."}, {".oo....oo.", ".oo....oo."},
  {"...oooo...", "...oooo..."}, {"..oo..oo..", ".........."}
};
static const char *const sprGem[8] = {
  "...oo...", "..ollo..", ".ollggo.", "ollggggo",
  "oggggggo", ".oggggo.", "..oggo..", "...oo..."
};
static const char *const sprSwitch[4] =
  {"...rr...", "...rr...", "..oooo..", ".oooooo."};
static const char *const sprExit[14] = {
  "..oooooo..", ".oxxxxxxo.", "oxxxxxxxxo", "oxxxxxxxxo", "oxxxxxxxxo",
  "oxxxxxxxxo", "oxxxxxxxxo", "oxxxxxxxxo", "oxxxxxxxxo", "oxxxxxxxxo",
  "oxxxxxxxxo", "oxxxxxxxxo", "oxxxxxxxxo", "oooooooooo"
};
static bool lit;   /* switch on, or exit open, for the sprite being drawn */

static uint16_t ink(char c) {
  switch (c) {
    case 'o': return 0x1082;
    case 'y': return 0xFF36;
    case 's': return 0xE28A;
    case 'c': return 0x3357;
    case 'l': return 0xFFFF;
    case 'g': return 0x5F5D;
    case 'r': return lit ? 0x47E8 : 0xF9A6;
    case 'x': return lit ? 0xFFEE : 0x4A49;
    default:  return 0x0000;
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
      bool hidden = hType[r][x >> 1] && hZ[r][x >> 1] < depth;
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

static void draw_world(bool showPlayer) {
  if (cachedAngle != angle) build_hits(angle);
  bool open = all_gems();

  for (int band = 0; band < H; band++) {
    int r = H - 1 - band;
    uint16_t sky = scale(room->sky, 16 - band / 2);
    for (int y = 0; y < 16; y++) {
      eadk_color_t *o = &strip[y * 320];
      for (int c = 0; c < COLS; c++) {
        int t = hType[r][c];
        uint16_t k = t ? pal[t][hShade[r][c]][texel(t, hTex[r][c], y)] : sky;
        *o++ = k;
        *o++ = k;
      }
    }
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
    }
    eadk_display_push_rect((eadk_rect_t){0, 16 + band * 16, 320, 16}, strip);
  }
}

/* ---------- Interface ---------- */
static void bar(int y, const char *s) {
  eadk_display_push_rect_uniform((eadk_rect_t){0, y, 320, 16}, 0x0000);
  eadk_display_draw_string(s, (eadk_point_t){4, y + 1}, false, 0xFFFF, 0x0000);
}

static void hud(void) {
  if (mode == TITLE) {
    char s[48] = "OK: start  < > Room 00 ";
    int n = 23;
    s[20] = '0' + (pick + 1) / 10;
    s[21] = '0' + (pick + 1) % 10;
    for (const char *c = rooms[pick].name; *c && n < 44; c++) s[n++] = *c;
    s[n] = 0;
    bar(0, "FOURFOLD - a small world with four sides");
    bar(224, s);
  } else if (mode == PAUSE) {
    bar(0, "PAUSED   Arrows: move/jump  SHIFT/ALPHA: turn");
    bar(224, "OK: resume   BACK: title");
  } else if (mode == END) {
    bar(0, "The four sides are one again. Well done!");
    bar(224, "OK: title   HOME: quit");
  } else {
    char s[48];
    int n = 0, have = 0, total = 0;
    for (int i = 0; i < room->nitem; i++)
      if (room->items[i].kind == GEM) { total++; have += got >> i & 1; }
    for (const char *c = room->name; *c && n < 36; c++) s[n++] = *c;
    memcpy(s + n, "  Gems ", 7);
    n += 7;
    s[n++] = '0' + have;
    s[n++] = '/';
    s[n++] = '0' + total;
    s[n] = 0;
    bar(0, s);
    bar(224, room->hint);
  }
}

static void load_room(int id) {
  roomId = id;
  room = &rooms[id];
  memset(world, 0, sizeof world);
  for (int i = 0; i < room->nbox; i++) {
    const Box *b = &room->boxes[i];
    for (int y = b->y; y < b->y + b->h; y++)
      for (int z = b->z; z < b->z + b->d; z++)
        for (int x = b->x; x < b->x + b->w; x++)
          world[y][z][x] = b->type;
  }
  const uint16_t base[4] = {0, room->stone, room->moss, 0xD9C7};
  for (int t = 1; t < 4; t++)
    for (int s = 0; s < 8; s++) {
      int k = 16 - s;
      pal[t][s][0] = scale(base[t], k * 11 / 16);
      pal[t][s][1] = scale(base[t], k);
      pal[t][s][2] = scale(base[t], k * 20 / 16);
    }
  got = 0;
  view = angle = rotDir = jumpBuf = 0;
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
    if (it->kind == GEM && !(got >> i & 1)) {
      got |= 1u << i;
      hud();
      if (all_gems()) bar(224, "The exit is glowing!");
    } else if (it->kind == SWITCH && use && !(got >> i & 1)) {
      got |= 1u << i;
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
    int move = DOWN(hit, eadk_key_right) - DOWN(hit, eadk_key_left);
    if (move) { pick = (pick + move + NROOMS) % NROOMS; hud(); }
    if (ok) { load_room(pick); set_mode(PLAY); }
    return;
  }
  if (mode == PAUSE) {
    if (ok) set_mode(PLAY);
    else if (back) { pick = roomId; load_room(1); set_mode(TITLE); }
    return;
  }
  if (mode == END) {
    if (ok) { pick = 0; load_room(1); set_mode(TITLE); }
    return;
  }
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
