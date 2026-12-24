#ifdef __GNUC__
#pragma GCC optimize("O3")
#endif
#include "decor.h"
#include <cmath>
#include "decor_art.h"
typedef lgfx::LGFX_Sprite G;
static const Art* const ARTS[] = {&PLUM, &JAR, &POUCH, &LANTERN, &EAVE, &CLOUD, &CRANE, &MAGPIE, &CARP, &PEONY, &LOTUS, &DUCKS, &BOOKS, &TIGER, &BUTTERFLY, &TEA,
                                  &COINS, &PIG, &TOAD, &PERSIMMON, &TREASURE, &KNOT, &GEESE, &SHOES, &TREES, &BRIDGE};
static const uint32_t MAT[8][2] = {{0x5E7480, 0xFFFDF6}, {0x0E0B10, 0x7E7A82}, {0x7A1A1A, 0xF0624A}, {0xC25A74, 0xFFEDEE}, {0x7A5216, 0xFFDC86}, {0x0E3B38, 0x74C4A2}, {0x142C66, 0x6FA2EA}, {0x24120E, 0x8E5C42}};
static const uint32_t BLOOMS[4][2] = {{0xC25A74, 0xFFEDEE}, {0xB23A78, 0xFFB8D4}, {0x7A4FA8, 0xE9D2FF}, {0xA8431C, 0xFFC064}};   // plum, azalea, rose of Sharon, autumn
static const uint8_t BAY[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
static inline int bl(int a, int b, int t) { return a + ((b - a) * t >> 8); }
static inline void rd(uint16_t w, int& r, int& g, int& b) { uint16_t v = w << 8 | w >> 8; r = v >> 8 & 0xF8; g = v >> 3 & 0xFC; b = v << 3 & 0xF8; r |= r >> 5; g |= g >> 6; b |= b >> 5; }
static inline uint16_t wr(int r, int g, int b, int x, int y) {
  int d = BAY[y & 3][x & 3]; r += d >> 1; g += d >> 2; b += d >> 1; if (r > 255) r = 255; if (g > 255) g = 255; if (b > 255) b = 255;
  uint16_t v = (r >> 3) << 11 | (g >> 2) << 5 | b >> 3; return v << 8 | v >> 8;
}
static inline uint16_t wr0(int r, int g, int b) { uint16_t v = (r >> 3) << 11 | (g >> 2) << 5 | b >> 3; return v << 8 | v >> 8; }
// Calls f(pixel, x, screenY) for the part of a box inside this strip and its clip.
template <class F> static void box(G& g, int y0, int x, int y, int w, int h, F f) {
  int32_t cx, cy, cw, ch; g.getClipRect(&cx, &cy, &cw, &ch);
  int xa = x > cx ? x : cx, xb = x + w < cx + cw ? x + w : cx + cw, ya = y - y0 > cy ? y - y0 : cy, yb = y + h - y0 < cy + ch ? y + h - y0 : cy + ch;
  uint16_t* buf = (uint16_t*)g.getBuffer(); int stride = g.width();
  for (int j = ya; j < yb; j++) { uint16_t* o = buf + j * stride; for (int i = xa; i < xb; i++) f(o[i], i, j + y0); }
}
void decorArt(G& g, int y0, Orn o, int x, int y, const Tint& t) {
  const Art& a = *ARTS[o];
  if (y >= y0 + g.height() || y + a.h <= y0) return;
  uint8_t lut[256][3];
  int s = t.month == 12 || t.month <= 2 ? 0 : t.month <= 5 ? 1 : t.month <= 8 ? 2 : 3;
  for (int m = 0; m < 8; m++) {
    uint32_t A = m == 3 ? BLOOMS[s][0] : MAT[m][0], B = m == 3 ? BLOOMS[s][1] : MAT[m][1];
    if (m == 2 && t.red) { B = t.red; A = (B >> 1 & 0x7F7F7F) - (B >> 3 & 0x1F1F1F); }
    for (int i = 0; i < 32; i++) for (int c = 0; c < 3; c++) { int p = A >> (16 - 8 * c) & 255, q = B >> (16 - 8 * c) & 255; lut[m << 5 | i][c] = (uint8_t)((p + (q - p) * i / 31) * t.light); }
  }
  auto get = [&](int i, int j, int& r, int& gg, int& b) -> int {   // opacity 0..15 and colour of one stored pixel
    const uint16_t* w = a.r + j * 3;
    if (i < w[0] || i >= w[1]) return 0;
    int k = w[2] + i - w[0], al = a.a[k >> 1]; al = k & 1 ? al & 15 : al >> 4;
    const uint8_t* c = lut[a.px[k]]; r = c[0]; gg = c[1]; b = c[2];
    return al;
  };
  int half = t.half ? 1 : 0;
  box(g, y0, x, y, a.w >> half, a.h >> half, [&](uint16_t& d, int px, int py) {
    int i = px - x, j = py - y, R = 0, Gr = 0, B = 0, al;
    if (t.flip) i = (a.w >> half) - 1 - i;
    if (!half) { al = get(i, j, R, Gr, B) * 17; if (!al) return; }
    else {
      int s = 0, r, gg, b;
      for (int q = 0; q < 4; q++) { int k = get(i * 2 + (q & 1), j * 2 + (q >> 1), r, gg, b); if (k) { s += k; R += r * k; Gr += gg * k; B += b * k; } }
      if (!s) return;
      R /= s; Gr /= s; B /= s; al = s * 17 / 4;
    }
    al = al * t.alpha >> 8; al += al >> 7;
    int r, gg, b; rd(d, r, gg, b); d = wr0(bl(r, R, al), bl(gg, Gr, al), bl(b, B, al));
  });
}
void decorPaper(G& g, int y0) {
  box(g, y0, 0, 0, 320, 240, [&](uint16_t& d, int x, int y) {
    int v = PAPER[(y & 63) << 6 | (x & 63)], ex = x < 160 ? x : 319 - x, ey = y < 120 ? y : 239 - y, e = ex < ey ? ex : ey, k = 226 + (v * 30 >> 8); if (e < 24) k -= (24 - e) * (24 - e) >> 5;
    d = wr(247 * k >> 8, 236 * k >> 8, 212 * k >> 8, x, y);
  });
}
void decorSky(G& g, int y0, uint32_t a, uint32_t c) {
  box(g, y0, 0, 0, 320, 240, [&](uint16_t& d, int x, int y) { int t = y * 256 / 239; d = wr(bl(a >> 16, c >> 16, t), bl(a >> 8 & 255, c >> 8 & 255, t), bl(a & 255, c & 255, t), x, y); });
}
void decorChart(G& g, int y0) {
  box(g, y0, 0, 0, 320, 240, [&](uint16_t& d, int x, int y) {
    int a = CHART[y * 160 + (x >> 1)]; a = x & 1 ? a & 15 : a >> 4; if (!a) return;
    a = a * (x < 70 ? 4 : 5);                         // quiet enough to read over
    int r, gg, b; rd(d, r, gg, b); d = wr0(bl(r, 0xF2, a), bl(gg, 0xC4, a), bl(b, 0x6A, a));
  });
}
void decorGlow(G& g, int y0, int cx, int cy, int R, uint32_t c, float k) {
  int K = (int)(k * 256), R2 = R * R;
  box(g, y0, cx - R, cy - R, 2 * R, 2 * R, [&](uint16_t& d, int x, int y) {
    int q = (x - cx) * (x - cx) + (y - cy) * (y - cy); if (q >= R2) return;
    int t = 256 - q * 256 / R2; t = (t * t >> 8) * K >> 8; int r, gg, b; rd(d, r, gg, b); d = wr(bl(r, c >> 16, t), bl(gg, c >> 8 & 255, t), bl(b, c & 255, t), x, y);
  });
}
void decorDisc(G& g, int y0, int cx, int cy, float R, uint32_t c, float k, float elong) {
  int n = (int)R + 2; float ce = cosf(elong * .0174533f);
  box(g, y0, cx - n, cy - n, 2 * n, 2 * n, [&](uint16_t& d, int x, int y) {
    float dx = x - cx, dy = y - cy, e = R + .5f - sqrtf(dx * dx + dy * dy); if (e <= 0) return; if (e > 1) e = 1;
    float h = R * R - dy * dy, xt = ce * sqrtf(h > 0 ? h : 0), l = elong < 180 ? dx - xt : -xt - dx; l = l * .6f + .5f; l = l < 0 ? 0 : l > 1 ? 1 : l;
    int t = (int)(e * k * 256 * (.16f + .84f * l)), r, gg, b; rd(d, r, gg, b); d = wr0(bl(r, c >> 16, t), bl(gg, c >> 8 & 255, t), bl(b, c & 255, t));
  });
}
void decorRidges(G& g, int y0, uint32_t ink) {                      // ink-wash hills: dark at the crest, dissolving into mist below
  static uint8_t top[4][320]; static bool ready = false;
  if (!ready) { ready = true;
    for (int k = 0; k < 4; k++) for (int x = 0; x < 320; x++) {
      float f = x * (.011f + .003f * k) + k * 2.1f, h = sinf(f) * .5f + sinf(f * 2.3f + k) * .28f + fabsf(sinf(f * 4.1f + k * 3)) * .22f + sinf(x * .31f + k) * .02f + sinf(x * .73f) * .015f;
      top[k][x] = (uint8_t)(152 + k * 19 - h * (30 - k * 4)); } }
  box(g, y0, 0, 110, 320, 130, [&](uint16_t& d, int x, int y) {
    int r, gg, b; rd(d, r, gg, b); bool any = false;
    for (int k = 0; k < 4; k++) { int e = y - top[k][x]; if (e < 0) continue; any = true; int len = 44 + k * 6, t = e > len ? 0 : (len - e) * (34 + k * 16) / len; if (e < 2) t += 12 + k * 8;
      r = bl(r, 236, 60); gg = bl(gg, 226, 60); b = bl(b, 206, 60); r = bl(r, ink >> 16, t); gg = bl(gg, ink >> 8 & 255, t); b = bl(b, ink & 255, t); }
    if (any) d = wr(r, gg, b, x, y);
  });
}
// Black-cherry lacquer with specks of shell inlay and a double gold line.
void decorLacquer(G& g, int y0) {
  box(g, y0, 0, 0, 320, 240, [&](uint16_t& d, int x, int y) {
    int e = x < 319 - x ? x : 319 - x, f = y < 239 - y ? y : 239 - y; if (f < e) e = f;
    if ((e == 3 || e == 6) && !(y > 200 && x > 102 && x < 218)) {   // open at the page dots
      d = wr0(e == 3 ? 0xB8 : 0x7A, e == 3 ? 0x84 : 0x52, e == 3 ? 0x3A : 0x2A); return; }
    int t = y * 256 / 239, r = bl(0x5E, 0x2C, t), gg = bl(0x18, 0x0C, t), b = bl(0x1C, 0x14, t);
    uint32_t n = x * 374761393u + y * 668265263u; n = (n ^ (n >> 13)) * 1274126177u; n ^= n >> 16;
    if (e > 8 && (n & 1023) < (y < 96 ? 3 : 1)) { static const uint8_t P[4][3] = {{0x9A, 0xC8, 0xC0}, {0xC8, 0xA8, 0xC8}, {0xD8, 0xB8, 0x78}, {0x88, 0xA8, 0xD0}}; const uint8_t* p = P[n & 3]; r = bl(r, p[0], 130); gg = bl(gg, p[1], 130); b = bl(b, p[2], 130); }
    d = wr(r, gg, b, x, y);
  });
}
// 조각보: a wrapping cloth pieced from pale silks, with fine seams.
void decorPatchwork(G& g, int y0) {
  static const uint8_t C[6][3] = {{0xF8, 0xDC, 0xD6}, {0xFB, 0xE8, 0xD2}, {0xF3, 0xD0, 0xD2}, {0xE9, 0xDC, 0xEA}, {0xDF, 0xE9, 0xDF}, {0xFB, 0xEF, 0xDF}};
  static const int16_t X[8] = {0, 58, 96, 152, 190, 246, 284, 320}, Y[6] = {0, 46, 92, 130, 188, 240};
  static const int8_t K[5][7] = {{0, 1, 3, 5, 0, 4, 2}, {5, 2, 2, 1, 3, 0, 0}, {4, 5, 0, 0, 5, 1, 3}, {1, 1, 4, 2, 0, 5, 5}, {2, 3, 5, 5, 1, 1, 4}};
  box(g, y0, 0, 0, 320, 240, [&](uint16_t& d, int x, int y) {
    int i = 0, j = 0; while (x >= X[i + 1]) i++; while (y >= Y[j + 1]) j++;
    int c = K[j][i], k = 252 - ((x ^ y) & 1) * 3 - (y & 3 ? 0 : 3), sx = x - X[i], sy = y - Y[j];
    if ((sx == 0 && i && K[j][i - 1] != c) || (sy == 0 && j && K[j - 1][i] != c)) k = 234;
    else if ((sx == 2 && i && K[j][i - 1] != c && (y & 3) < 2) || (sy == 2 && j && K[j - 1][i] != c && (x & 3) < 2)) k = 242;
    d = wr0(bl(C[c][0], 0xFA, 110) * k >> 8, bl(C[c][1], 0xE8, 110) * k >> 8, bl(C[c][2], 0xDC, 110) * k >> 8);
  });
}
