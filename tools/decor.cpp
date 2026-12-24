// Paints the ornaments for the reading pages into src/decor_art.h. Original artwork, painted at 4x and reduced.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <random>
#include <string>
#include <vector>
using namespace std;
const int S = 4;
enum { PEARL, INK, RED, BLOOM, GOLD, GREEN, BLUE, BARK };
struct Px { int m = -1; float s = 0; };
static mt19937 rng(3);
static float rnd(float a, float b) { return uniform_real_distribution<float>(a, b)(rng); }
static float cl(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
static float h2(int x, int y) { uint32_t n = x * 374761393u + y * 668265263u; n = (n ^ (n >> 13)) * 1274126177u; return ((n ^ (n >> 16)) & 0xffff) / 65535.f; }
static float noise(float x, float y) {
  int i = floor(x), j = floor(y); float u = x - i, v = y - j; u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v);
  return (h2(i, j) * (1 - u) + h2(i + 1, j) * u) * (1 - v) + (h2(i, j + 1) * (1 - u) + h2(i + 1, j + 1) * u) * v;
}
struct Cv {
  int w, h; vector<Px> p;
  Cv(int w, int h) : w(w), h(h), p(w * h * S * S) {}
  template <class F> void each(float x0, float y0, float x1, float y1, F f) {
    for (int y = max(0, (int)(y0 * S)); y < min(h * S, (int)(y1 * S) + 1); y++) for (int x = max(0, (int)(x0 * S)); x < min(w * S, (int)(x1 * S) + 1); x++) f(p[y * w * S + x], (x + .5f) / S, (y + .5f) / S);
  }
  // Ellipse; shade gets position (-1..1) and normalised distance.
  void oval(int m, float cx, float cy, float rx, float ry, float rot, function<float(float, float, float)> sh) {
    float R = max(rx, ry), c = cos(rot), s = sin(rot);
    each(cx - R, cy - R, cx + R, cy + R, [&](Px& q, float x, float y) {
      float X = ((x - cx) * c + (y - cy) * s) / rx, Y = (-(x - cx) * s + (y - cy) * c) / ry, d = sqrt(X * X + Y * Y);
      if (d <= 1) { q.m = m; q.s = cl(sh(X, Y, d)); }
    });
  }
  void curve(int m, float ax, float ay, float bx, float by, float cx, float cy, float r0, float r1, function<float(float, float)> sh) {
    int n = 40 + (int)(hypot(cx - ax, cy - ay) * 6);
    for (int i = 0; i <= n; i++) {
      float t = (float)i / n, x = (1 - t) * (1 - t) * ax + 2 * t * (1 - t) * bx + t * t * cx, y = (1 - t) * (1 - t) * ay + 2 * t * (1 - t) * by + t * t * cy, r = r0 + (r1 - r0) * t;
      each(x - r, y - r, x + r, y + r, [&](Px& q, float px, float py) { float dx = (px - x) / r, dy = (py - y) / r; if (dx * dx + dy * dy <= 1) { q.m = m; q.s = cl(sh(t, dy * .7f + dx * .3f)); } });
    }
  }
};
static const int BAY[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
static FILE* out; static size_t total = 0;
static void bytes(const string& n, const vector<uint8_t>& v) { fprintf(out, "static const uint8_t %s[%zu] = {", n.c_str(), v.size()); for (auto b : v) fprintf(out, "%d,", b); fprintf(out, "};\n"); total += v.size(); }
static void save(const string& n, Cv& c) {
  vector<uint8_t> px, al; vector<int> rows;
  for (int y = 0; y < c.h; y++) {
    vector<uint8_t> P(c.w), A(c.w); int lo = c.w, hi = 0;
    for (int x = 0; x < c.w; x++) {
      int k[8] = {}, tot = 0; float s[8] = {};
      for (int j = 0; j < S; j++) for (int i = 0; i < S; i++) { auto& q = c.p[(y * S + j) * c.w * S + x * S + i]; if (q.m >= 0) { k[q.m]++; s[q.m] += q.s; tot++; } }
      int m = max_element(k, k + 8) - k; float v = tot ? s[m] / k[m] : 0;
      P[x] = m << 5 | min(31, max(0, (int)(v * 31 + (BAY[y & 3][x & 3] + .5f) / 16))); A[x] = tot * 15 / 16;
      if (A[x]) { lo = min(lo, x); hi = max(hi, x + 1); }
    }
    if (hi <= lo) lo = hi = 0; lo &= ~1; hi = (hi + 1) & ~1;
    rows.push_back(lo); rows.push_back(hi); rows.push_back(px.size());
    for (int x = lo; x < hi; x++) { px.push_back(P[x]); if (x & 1) al.back() |= A[x]; else al.push_back(A[x] << 4); }
  }
  bytes(n + "_PX", px); bytes(n + "_A", al);
  fprintf(out, "static const uint16_t %s_R[%zu] = {", n.c_str(), rows.size()); for (int r : rows) fprintf(out, "%d,", r); fprintf(out, "};\n"); total += rows.size() * 2;
  fprintf(out, "static const Art %s = {%d, %d, %s_PX, %s_A, %s_R};\n", n.c_str(), c.w, c.h, n.c_str(), n.c_str(), n.c_str());
}
// ---------------------------------------------------------------- plum blossom branches
static float bark(float t, float d, float x) { return .42f - .38f * d + .3f * (noise(x * 3, d * 2) - .5f); }
static void bloom(Cv& c, float x, float y, float r, float rot) {
  for (int i = 0; i < 5; i++) {
    float a = rot + i * 1.2566f, px = x + cos(a) * r * .56f, py = y + sin(a) * r * .56f;
    c.oval(BLOOM, px, py, r * .52f, r * .47f, a, [&](float X, float Y, float d) { return d > .86f ? .16f : .52f + .5f * (X * .5f + .5f) - .1f * Y; });
  }
  c.oval(RED, x, y, r * .20f, r * .20f, 0, [](float, float, float) { return .55f; });
  for (int i = 0; i < 7; i++) { float a = rot + .3f + i * .8976f, q = r * .42f; c.curve(RED, x, y, x + cos(a) * q * .5f, y + sin(a) * q * .5f, x + cos(a) * q, y + sin(a) * q, .16f, .13f, [](float, float) { return .7f; }); c.oval(GOLD, x + cos(a) * q, y + sin(a) * q, .55f, .55f, 0, [](float, float, float) { return .95f; }); }
}
static void bud(Cv& c, float x, float y, float r) { c.oval(BLOOM, x, y, r, r * .92f, 0, [](float X, float Y, float d) { return d > .84f ? .16f : .62f - .3f * Y - .15f * X; }); c.oval(BARK, x + r * .5f, y + r * .6f, r * .5f, r * .4f, .6f, [](float, float, float) { return .3f; }); }
static void twig(Cv& c, float ax, float ay, float bx, float by, float cx, float cy, float r0, float r1) { c.curve(BARK, ax, ay, bx, by, cx, cy, r0, r1, [&](float t, float d) { return bark(t, d, t * 9 + ax); }); }
static void plum() {
  Cv c(136, 104);
  twig(c, 138, 8, 116, 14, 104, 30, 4.6f, 3.6f); twig(c, 104, 30, 96, 42, 78, 40, 3.6f, 2.5f); twig(c, 78, 40, 60, 37, 44, 48, 2.5f, 1.5f); twig(c, 44, 48, 30, 56, 14, 52, 1.5f, .7f);
  twig(c, 104, 30, 108, 52, 98, 70, 2.6f, 1.5f); twig(c, 98, 70, 94, 84, 99, 96, 1.5f, .6f);
  twig(c, 78, 40, 74, 24, 60, 16, 1.7f, .7f); twig(c, 122, 16, 104, 6, 88, 9, 1.8f, .7f); twig(c, 60, 39, 58, 54, 66, 66, 1.3f, .6f); twig(c, 106, 50, 118, 60, 124, 74, 1.4f, .6f);
  bloom(c, 107, 33, 11.5f, .4f); bloom(c, 78, 45, 10.5f, 1.1f); bloom(c, 122, 21, 9.5f, .1f); bloom(c, 59, 20, 8.5f, 2.f); bloom(c, 100, 66, 10, .8f); bloom(c, 45, 48, 8.5f, 0); bloom(c, 125, 70, 8, 1.6f); bloom(c, 91, 25, 7, .6f);
  bud(c, 86, 9, 3.4f); bud(c, 14, 51, 3.2f); bud(c, 28, 52, 3.8f); bud(c, 66, 67, 3.6f); bud(c, 99, 92, 3.4f); bud(c, 70, 28, 3); bud(c, 113, 52, 3.4f);
  save("PLUM", c);
}
static void jar() {                                  // moon jar with a branch standing in it
  Cv c(112, 172);
  twig(c, 58, 82, 64, 56, 48, 38, 2.8f, 2.f); twig(c, 48, 38, 36, 26, 36, 10, 2.f, .7f); twig(c, 57, 62, 76, 50, 84, 30, 1.9f, .8f); twig(c, 46, 36, 28, 36, 14, 26, 1.5f, .6f); twig(c, 80, 40, 94, 40, 102, 32, 1.2f, .5f); twig(c, 60, 72, 40, 62, 24, 62, 1.4f, .6f);
  bloom(c, 48, 38, 10.5f, .3f); bloom(c, 80, 40, 10, 1.f); bloom(c, 24, 32, 9, .7f); bloom(c, 60, 60, 9.5f, 2.f); bloom(c, 36, 15, 8, .2f); bloom(c, 28, 62, 8, 1.4f);
  bud(c, 85, 26, 3.6f); bud(c, 102, 31, 3.4f); bud(c, 13, 25, 3.2f); bud(c, 40, 5, 3); bud(c, 66, 52, 3);
  c.oval(INK, 57, 83, 19, 3.2f, 0, [](float, float, float) { return .05f; });
  c.each(0, 80, 112, 172, [&](Px& q, float x, float y) {
    float cx = 57, hw;
    if (y < 89) hw = 20 - (y - 80) * .12f; else if (y < 162) { float t = (y - 125) / 38.5f; hw = 46.5f * sqrt(max(0.f, 1 - t * t * .93f)) + (y > 125 ? -.8f : 0); if (y < 93) hw = max(hw, 19.f); } else if (y < 169) hw = 17.5f; else return;
    float u = (x - cx - .8f * sin(y * .05f)) / hw; if (fabs(u) > 1) return;
    if (y < 83.2f && pow((x - 57) / 19, 2) + pow((y - 83) / 3.2f, 2) < 1) return;      // open mouth
    float v = (y - 125) / 46, l = .88f - .62f * pow(max(0.f, u * .72f + v * .48f + .18f), 1.5f) - .10f * max(0.f, -u - .75f) * 4;
    l += .05f * (noise(x * .13f, y * .13f) - .5f) + .22f * exp(-(pow((u + .42f) / .2f, 2) + pow((v + .42f) / .22f, 2)));
    if (fabs(y - 124) < .5f) l -= .05f; if (y < 89 && y > 87.6f) l -= .22f; if (y >= 162) l -= .28f;
    q.m = PEARL; q.s = cl(l);
  });
  save("JAR", c);
}
static void pouch() {
  Cv c(34, 36);
  c.curve(GOLD, 17, 13, 5, 16, 6, 28, .8f, .7f, [](float, float d) { return .7f - .3f * d; });
  c.oval(RED, 17, 22.5f, 13, 11.5f, 0, [](float X, float Y, float d) { return d > .93f ? .12f : .72f - .32f * X - .22f * Y + .10f * cos(X * 13) * max(0.f, -Y); });
  c.each(6, 1, 28, 13, [&](Px& q, float x, float y) { float hw = 5.2f + pow((12 - y) / 10, 2) * 6, u = (x - 17) / hw; if (fabs(u) > 1 || y < 3 + 1.3f * fabs(sin(x * .9f))) return; q.m = RED; q.s = cl(.5f + .35f * cos(u * 9) - .2f * u); });
  c.curve(GOLD, 11, 12.4f, 17, 14.5f, 23, 12.4f, 1.1f, 1.1f, [](float, float d) { return .85f - .4f * d; });
  c.oval(GOLD, 17, 14, 2, 2, 0, [](float, float Y, float) { return .8f - .3f * Y; });
  for (int i = 0; i < 5; i++) { float a = -1.57f + i * 1.2566f; c.oval(GOLD, 17 + cos(a) * 3.2f, 24 + sin(a) * 3.2f, 1.9f, 1.9f, 0, [](float, float, float d) { return d > .8f ? .3f : .95f; }); }
  c.oval(RED, 17, 24, 1.2f, 1.2f, 0, [](float, float, float) { return .2f; });
  for (int i = -2; i < 3; i++) c.curve(GOLD, 6, 28, 6 + i * .5f, 31, 6 + i, 35, .5f, .4f, [](float t, float) { return .85f - .4f * t; });
  save("POUCH", c);
}
static void lantern() {                              // 청사초롱: red silk above, blue below
  Cv c(38, 66);
  c.curve(INK, 19, 0, 19, 4, 19, 8, .5f, .5f, [](float, float) { return .6f; });
  c.each(0, 8, 38, 50, [&](Px& q, float x, float y) {
    float t = (y - 29) / 19, hw = 11.5f + 4.8f * sqrt(max(0.f, 1 - t * t)), u = (x - 19) / hw; if (fabs(t) > 1 || fabs(u) > 1) return;
    float rib = pow(fabs(cos(asin(max(-1.f, min(1.f, u))) * 3)), 14), l = .98f - .62f * pow(fabs(u), 2.2f) - .22f * fabs(t) - .28f * rib; bool top = y < 28.5f;
    if (fabs(y - 28.5f) < 1) { q.m = GOLD; q.s = cl(.9f - .5f * fabs(u)); return; }
    q.m = top ? RED : BLUE; q.s = cl(l);
  });
  for (float y : {8.5f, 47.5f}) c.each(5, y, 33, y + 3.6f, [&](Px& q, float x, float yy) { float u = fabs(x - 19) / 13; if (u < 1) { q.m = GOLD; q.s = cl(.85f - .5f * u - .12f * (yy - y)); } });
  c.oval(RED, 19, 53, 2, 2, 0, [](float, float Y, float) { return .7f - .3f * Y; });
  for (int i = -3; i < 4; i++) c.curve(RED, 19, 54, 19 + i * .5f, 58, 19 + i * .85f, 65, .55f, .4f, [&](float t, float) { return .75f - .35f * t - (i & 1) * .18f; });
  save("LANTERN", c);
}
static void eave() {                                 // roof tile end over a painted dancheong band; repeats sideways
  Cv c(32, 30);
  c.each(0, 0, 32, 9, [&](Px& q, float x, float y) { float u = fmod(x + 16, 32) - 16; q.m = INK; q.s = cl(.62f - .035f * fabs(u) * 1.2f - .02f * y); if (fabs(fabs(u) - 9) < .6f) q.s = .1f; });
  c.each(0, 8, 32, 17, [&](Px& q, float x, float y) { float v = 9 + 7 * sin(x / 32 * 3.1416f); if (y < v) { q.m = INK; q.s = cl(.34f + .03f * (v - y)); if (v - y < .8f) q.s = .85f; } });
  for (float X : {0.f, 32.f}) {
    c.oval(INK, X, 11, 9.6f, 9.6f, 0, [](float x, float y, float d) { return d > .92f ? .08f : d > .72f ? .9f - .25f * y : .3f; });
    for (int i = 0; i < 8; i++) { float a = i * .7854f; c.oval(INK, X + cos(a) * 4.2f, 11 + sin(a) * 4.2f, 2.3f, 1.2f, a, [](float, float, float d) { return .95f - .3f * d; }); }
    c.oval(GOLD, X, 11, 1.7f, 1.7f, 0, [](float, float, float) { return .8f; });
  }
  save("EAVE", c);
}
static void cloud() {                                // curled auspicious cloud
  Cv c(108, 42);
  auto curl = [&](float x, float y, float r, int dir) {
    c.oval(PEARL, x, y, r, r, 0, [&](float X, float Y, float d) { float a = atan2(Y, X * dir), k = fmod(d * 2.6f + a / 6.2832f + 2, 1.f); return d > .93f ? .16f : k < .14f ? .22f : .95f - .30f * d - .15f * Y; });
  };
  auto tail = [&](float x0, float y0, float x1, float r) { c.curve(PEARL, x0, y0, (x0 + x1) / 2, y0 + 3, x1, y0 - 1, r, .5f, [](float t, float d) { return fabs(d) > .62f ? .2f : .9f - .25f * d; }); };
  tail(40, 33, 1, 5); tail(66, 34, 107, 5); tail(50, 27, 14, 3); tail(62, 26, 98, 3);
  curl(33, 25, 10, -1); curl(77, 26, 10, 1); curl(44, 17, 11.5f, -1); curl(65, 18, 11, 1); curl(55, 13, 12, 1); curl(54, 30, 9.5f, -1);
  save("CLOUD", c);
}
static void crane() {                                // red-crowned crane in flight, heading left
  Cv c(116, 76);
  auto wing = [&](float ox, float oy, float tx, float ty, float drop, bool far) {   // feathers hang from the arm of the wing
    int n = 26;
    for (int i = n; i >= 0; i--) {
      float t = (float)i / n, ax = ox + (tx - ox) * t, ay = oy + (ty - oy) * t - 7 * sin(t * 3.1416f), len = drop * (t < .75f ? .75f + .35f * t : 1.02f - (t - .75f) * 1.1f), dir = 1.15f - .62f * t;
      float ex = ax + cos(dir) * len, ey = ay + sin(dir) * len * (ty > oy ? .55f : 1); bool tip = t > .42f;
      c.curve(PEARL, ax, ay, (ax + ex) / 2 + 1, (ay + ey) / 2, ex, ey, 1.9f, 1.3f, [&](float q, float d) { return (far ? .52f : .92f) - .34f * fabs(d) - .16f * q; });
      if (tip || t < .16f) c.curve(INK, ax + (ex - ax) * .6f, ay + (ey - ay) * .6f, ax + (ex - ax) * .8f, ay + (ey - ay) * .8f, ex, ey, 1.6f, .9f, [&](float q, float d) { return .28f - .2f * q + .18f * (d < -.3f); });
    }
    c.curve(PEARL, ox, oy, (ox + tx) / 2, (oy + ty) / 2 - 13, tx, ty, 3.4f, 1.f, [&](float, float d) { return (far ? .6f : 1.f) - .3f * d; });
  };
  wing(60, 42, 88, 6, 24, true);
  c.curve(INK, 74, 48, 92, 54, 112, 55, 1.1f, .6f, [](float, float d) { return .4f - .3f * d; }); c.curve(INK, 74, 50, 92, 57, 111, 59, 1.1f, .6f, [](float, float d) { return .3f - .3f * d; });
  c.curve(PEARL, 46, 46, 62, 40, 80, 50, 5.4f, 3.f, [](float, float d) { return .82f - .42f * d; });
  c.curve(PEARL, 48, 45, 36, 42, 26, 42, 3.8f, 1.7f, [](float, float d) { return .9f - .4f * d; }); c.curve(INK, 34, 43.4f, 25, 43, 14, 39.6f, 1.7f, 1.4f, [](float, float d) { return .3f - .25f * d; });
  c.oval(PEARL, 12.4f, 39, 3, 2.3f, .2f, [](float, float Y, float) { return .9f - .3f * Y; }); c.oval(RED, 11.8f, 37.2f, 2.1f, 1.1f, .2f, [](float, float, float) { return .85f; });
  c.curve(GOLD, 10, 39.5f, 6, 40, 1, 41, .9f, .25f, [](float, float) { return .55f; }); c.oval(INK, 10.8f, 38.8f, .5f, .5f, 0, [](float, float, float) { return 0; });
  wing(54, 43, 40, 4, 27, false);
  save("CRANE", c);
}
static void chart() {                                // after the Joseon star chart: rings, 28 mansions, constellations
  const int W = 320, H = 240; vector<float> a(W * H * S * S);
  float cx = 232, cy = 116;
  auto mark = [&](float x, float y, float r, float v) { for (int j = max(0, (int)((y - r) * S)); j <= min(H * S - 1, (int)((y + r) * S)); j++) for (int i = max(0, (int)((x - r) * S)); i <= min(W * S - 1, (int)((x + r) * S)); i++) { float dx = (i + .5f) / S - x, dy = (j + .5f) / S - y; if (dx * dx + dy * dy < r * r) a[j * W * S + i] = max(a[j * W * S + i], v); } };
  auto line = [&](float x0, float y0, float x1, float y1, float r, float v) { int n = hypot(x1 - x0, y1 - y0) * S + 1; for (int i = 0; i <= n; i++) mark(x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n, r, v); };
  auto ring = [&](float x, float y, float R, float r, float v) { int n = R * 26; for (int i = 0; i < n; i++) mark(x + cos(i * 6.28318f / n) * R, y + sin(i * 6.28318f / n) * R, r, v); };
  ring(cx, cy, 34, .5f, .50f); ring(cx, cy, 84, .5f, .5f); ring(cx + 11, cy - 7, 84, .4f, .32f); ring(cx, cy, 132, .5f, .5f); ring(cx, cy, 137, .9f, .5f); ring(cx, cy, 150, .5f, .4f);
  for (int i = 0; i < 28; i++) { float t = (i + .35f * sin(i * 2.4f)) * 6.28318f / 28, c = cos(t), s = sin(t); line(cx + c * 34, cy + s * 34, cx + c * 132, cy + s * 132, .32f, .24f); line(cx + c * 137, cy + s * 137, cx + c * 150, cy + s * 150, .4f, .4f); }
  for (int g = 0; g < 46; g++) { float t = rnd(0, 6.283f), R = 20 + 112 * sqrt(rnd(0, 1)), x = cx + cos(t) * R, y = cy + sin(t) * R; int n = 2 + (int)rnd(0, 4.9f); float d = rnd(0, 6.283f); for (int i = 0; i < n; i++) { mark(x, y, rnd(.7f, 1.35f), .8f); d += rnd(-1.1f, 1.1f); float L = rnd(5, 10), X = x + cos(d) * L, Y = y + sin(d) * L; if (i < n - 1) line(x, y, X, Y, .3f, .45f); x = X; y = Y; } }
  float dip[7][2] = {{-20, 13}, {-13, 5}, {-6, 1}, {2, -3}, {5, 6}, {16, 5}, {17, -6}};   // 북두칠성 near the pole
  for (int i = 0; i < 7; i++) { if (i) line(cx + dip[i - 1][0], cy + dip[i - 1][1], cx + dip[i][0], cy + dip[i][1], .5f, .8f); } line(cx + dip[6][0], cy + dip[6][1], cx + dip[3][0], cy + dip[3][1], .5f, .8f); for (auto& d : dip) mark(cx + d[0], cy + d[1], 1.8f, 1);
  vector<uint8_t> v; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { float s = 0; for (int j = 0; j < S; j++) for (int i = 0; i < S; i++) s += a[(y * S + j) * W * S + x * S + i]; int q = min(15, (int)(s / 16 * 15 * 1.25f + .5f)); if (x & 1) v.back() |= q; else v.push_back(q << 4); }
  bytes("CHART", v);
}
static void paper() {                                // hanji: soft pulp clouds and long mulberry fibres, tiles both ways
  const int N = 64; vector<float> a(N * N);
  for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) a[y * N + x] = .60f + .10f * sin(x * .0982f * 2 + 2 * sin(y * .0982f)) + .10f * sin(y * .0982f * 3 + x * .0982f) + .12f * (h2(x, y) - .5f);
  for (int f = 0; f < 34; f++) { float x = rnd(0, 64), y = rnd(0, 64), d = rnd(-.5f, .5f) + (f % 4 == 0 ? 1.3f : 0), v = f % 3 ? .26f : -.30f; for (int i = 0; i < 60; i++) { a[((int)y & 63) * N + ((int)x & 63)] += v * .55f; x += cos(d) * .6f + 64; y += sin(d) * .6f + 64; x = fmod(x, 64); y = fmod(y, 64); d += rnd(-.09f, .09f); } }
  vector<uint8_t> v; for (float q : a) v.push_back((uint8_t)(cl(q) * 255)); bytes("PAPER", v);
}
// ---------------------------------------------------------------- folk-painting symbols, each 112 x 88
// Petal or leaf from its base outwards. tip 0: rounded fan, 1: pointed.
static void petal(Cv& c, int m, float x, float y, float a, float len, float w, int tip, float lo = .45f, float hi = .95f) {
  float ca = cos(a), sa = sin(a), R = len + w;
  c.each(x - R, y - R, x + R, y + R, [&](Px& q, float X, float Y) {
    float t = ((X - x) * ca + (Y - y) * sa) / len, u = -(X - x) * sa + (Y - y) * ca; if (t <= 0 || t >= 1) return;
    float hw = w * (tip ? 3.1f * pow(t, .85f) * (1 - t) * .82f : pow(t, .6f) * sqrt(1 - pow(t, 5)) * (1 + .05f * cos(u * 2.2f))), v = fabs(u) / hw; if (v > 1) return;
    float edge = min(hw - fabs(u), (1 - t) * len); q.m = m; q.s = cl(edge < .75f ? .10f : lo + (hi - lo) * t - .10f * v * v + .07f * cos(u * 2.6f));
  });
}
static void leaf(Cv& c, float x, float y, float a, float len, float w) {
  petal(c, GREEN, x, y, a, len, w, 1, .35f, .62f);
  float ex = x + cos(a) * len * .85f, ey = y + sin(a) * len * .85f; c.curve(GREEN, x, y, (x + ex) / 2, (y + ey) / 2, ex, ey, .45f, .3f, [](float, float) { return .98f; });
}
// A body along a curve with changing thickness; f gets t (0..1 along) and v (-1..1 across).
static void tube(Cv& c, float ax, float ay, float bx, float by, float cx, float cy, function<float(float)> r, function<void(Px&, float, float)> f) {
  c.each(0, 0, c.w, c.h, [&](Px& q, float x, float y) {
    float best = 1e9, bt = 0;
    for (int i = 0; i <= 90; i++) { float t = i / 90.f, X = (1 - t) * (1 - t) * ax + 2 * t * (1 - t) * bx + t * t * cx, Y = (1 - t) * (1 - t) * ay + 2 * t * (1 - t) * by + t * t * cy, d = (x - X) * (x - X) + (y - Y) * (y - Y); if (d < best) { best = d; bt = t; } }
    float R = r(bt); if (best > R * R) return;
    float tx = 2 * (1 - bt) * (bx - ax) + 2 * bt * (cx - bx), ty = 2 * (1 - bt) * (by - ay) + 2 * bt * (cy - by), X = (1 - bt) * (1 - bt) * ax + 2 * bt * (1 - bt) * bx + bt * bt * cx, Y = (1 - bt) * (1 - bt) * ay + 2 * bt * (1 - bt) * by + bt * bt * cy;
    f(q, bt, (tx * (y - Y) - ty * (x - X)) / (hypot(tx, ty) * R + 1e-6f));
  });
}
static void line(Cv& c, int m, float ax, float ay, float bx, float by, float cx, float cy, float r, float s) { c.curve(m, ax, ay, bx, by, cx, cy, r, r * .6f, [=](float, float) { return s; }); }
static void needles(Cv& c, float x, float y, float r) {
  c.oval(GREEN, x, y, r, r * .78f, 0, [](float X, float Y, float d) { float a = atan2(Y - .35f, X); return d > .93f ? .06f : .34f + .42f * pow(fabs(cos(a * 9)), 3) - .22f * Y; });
}
static void wave(Cv& c, float x, float y, float r) {
  c.oval(BLUE, x, y, r, r * .62f, 0, [](float, float Y, float d) { return .5f - .2f * Y + .2f * (fmod(d * 4, 1.f) > .7f); });
  c.oval(PEARL, x, y, r, r * .62f, 0, [](float, float, float) { return .9f; });
  c.oval(BLUE, x, y + .9f, r * .93f, r * .56f, 0, [](float, float Y, float d) { return fmod(d * 3.4f, 1.f) > .74f ? .92f : .50f - .22f * Y; });
}
static void magpie() {                               // good news
  Cv c(112, 88);
  twig(c, 112, 66, 84, 58, 58, 68, 4.4f, 3.2f); twig(c, 58, 68, 38, 76, 12, 70, 3.2f, 1.f); twig(c, 92, 61, 100, 44, 96, 30, 2.4f, 1.f); twig(c, 40, 73, 30, 82, 20, 84, 1.6f, .7f);
  needles(c, 97, 24, 13); needles(c, 106, 40, 11); needles(c, 86, 36, 10); needles(c, 104, 78, 12); needles(c, 84, 74, 11); needles(c, 13, 66, 11); needles(c, 25, 80, 10);
  tube(c, 60, 48, 76, 58, 92, 82, [](float t) { return 4.2f - 1.8f * t; }, [](Px& q, float t, float v) { q.m = v < -.1f ? BLUE : INK; q.s = cl(.35f - .3f * fabs(v)); });
  line(c, INK, 47, 58, 46, 63, 46, 68, .8f, .3f); line(c, INK, 53, 58, 53, 63, 54, 68, .8f, .3f);
  c.oval(PEARL, 49, 47, 16, 11.5f, .5f, [](float X, float Y, float d) { return d > .93f ? .1f : .95f - .3f * max(0.f, Y) - .1f * d; });
  tube(c, 32, 30, 42, 30, 62, 48, [](float t) { return 7.4f - 1.5f * t; }, [](Px& q, float t, float v) { q.m = INK; q.s = cl(.42f - .35f * fabs(v + .3f)); });
  c.oval(PEARL, 50, 41, 7, 3.6f, .6f, [](float, float, float d) { return d > .85f ? .3f : 1.f; });
  petal(c, BLUE, 47, 41, .62f, 28, 8, 1, .3f, .7f); for (int i = 0; i < 4; i++) line(c, INK, 53 + i * 3, 46 + i * 1.2f, 60 + i * 2, 50 + i * 2, 66 + i * 1.5f, 56 + i, .45f, .1f);
  c.oval(INK, 31, 29, 8.2f, 7.4f, 0, [](float X, float Y, float) { return .34f - .2f * Y - .1f * X; });
  tube(c, 25, 28, 20, 27.5f, 13, 30, [](float t) { return 2.4f * (1 - t) + .3f; }, [](Px& q, float, float v) { q.m = INK; q.s = cl(.5f - .4f * v); });
  c.oval(PEARL, 28.5f, 27.5f, 1.8f, 1.8f, 0, [](float, float, float) { return 1.f; }); c.oval(INK, 28.2f, 27.5f, .95f, .95f, 0, [](float, float, float) { return 0.f; });
  save("MAGPIE", c);
}
static void carp() {                                 // effort that succeeds: the carp leaping the falls
  Cv c(112, 88);
  wave(c, 16, 70, 15); wave(c, 96, 70, 15); wave(c, 42, 68, 16); wave(c, 70, 68, 16);
  petal(c, RED, 34, 56, 1.75f, 20, 8, 1, .3f, .85f); petal(c, RED, 34, 56, 2.75f, 21, 8, 1, .3f, .85f);
  petal(c, RED, 52, 25, -2.0f, 17, 9, 0, .3f, .8f); petal(c, RED, 60, 23, -1.6f, 14, 8, 0, .3f, .8f);
  petal(c, RED, 70, 27, 2.0f, 20, 9, 0, .3f, .85f); petal(c, RED, 50, 38, 1.5f, 17, 7, 0, .3f, .85f);
  tube(c, 33, 58, 38, 24, 88, 24, [](float t) { return 2.6f + 9.6f * pow(sin(3.1416f * pow(min(t, .93f), .75f)), .8f) + 4 * max(0.f, t - .75f); }, [](Px& q, float t, float v) {
    if (fabs(v) > .92f) { q.m = INK; q.s = .15f; return; }
    if (t > .84f) { q.m = v > .3f ? PEARL : RED; q.s = cl(t < .865f ? .12f : .78f - .25f * fabs(v)); return; }
    float a = t * 19, b = v * 3.4f; int row = floor(b); a += (row & 1) * .5f; float fx = a - floor(a) - .1f, fy = b - row - .5f, d = sqrt(fx * fx + fy * fy);
    if (v > .55f) { q.m = PEARL; q.s = .88f; } else { q.m = v > .15f ? GOLD : RED; q.s = cl((d > .52f && d < .68f ? .18f : .62f + .3f * fx) - .12f * v); } });
  c.oval(PEARL, 85, 21, 2.9f, 2.9f, 0, [](float, float, float) { return 1.f; }); c.oval(INK, 85.6f, 21, 1.6f, 1.6f, 0, [](float, float, float) { return 0.f; });
  line(c, INK, 95, 27, 91, 29, 88, 28, .6f, .1f); line(c, GOLD, 94, 28, 101, 30, 102, 37, .7f, .5f); line(c, GOLD, 92, 30, 96, 34, 94, 40, .7f, .5f);
  wave(c, 28, 78, 14); wave(c, 56, 79, 15); wave(c, 84, 78, 14);
  for (auto& p : vector<array<float, 3>>{{18, 46, 2}, {24, 38, 1.4f}, {12, 54, 1.5f}, {48, 60, 1.8f}, {76, 54, 1.6f}, {100, 52, 1.8f}, {92, 46, 1.2f}}) c.oval(BLUE, p[0], p[1], p[2], p[2], 0, [](float, float, float d) { return d > .6f ? .5f : .98f; });
  save("CARP", c);
}
static void peonyAt(Cv& c, float x, float y, float r) {
  for (int i = 0; i < 9; i++) petal(c, RED, x, y, i * .698f + .2f, r, r * .42f, 0, .28f, .95f);
  for (int i = 0; i < 8; i++) petal(c, BLOOM, x, y - r * .05f, i * .785f, r * .76f, r * .34f, 0, .2f, .72f);
  for (int i = 0; i < 6; i++) petal(c, BLOOM, x, y - r * .1f, i * 1.047f + .4f, r * .5f, r * .28f, 0, .3f, 1.f);
  for (int i = 0; i < 9; i++) c.oval(GOLD, x + cos(i * 2.4f) * r * .05f * sqrt(i), y - r * .1f + sin(i * 2.4f) * r * .05f * sqrt(i), r * .055f, r * .055f, 0, [](float, float, float d) { return d > .7f ? .4f : 1.f; });
}
static void peony() {                                // prosperity
  Cv c(112, 88);
  twig(c, 60, 87, 62, 66, 56, 44, 1.8f, 1.4f); twig(c, 61, 74, 78, 66, 92, 64, 1.4f, 1.f); twig(c, 60, 70, 38, 74, 22, 62, 1.3f, .8f);
  for (auto& l : vector<array<float, 4>>{{58, 62, 2.6f, 30}, {60, 70, 3.0f, 28}, {62, 60, .45f, 32}, {60, 74, 2.5f, 22}, {64, 78, .1f, 26}, {48, 40, -2.75f, 32}, {64, 30, -.6f, 30}, {60, 26, -1.2f, 24}, {46, 28, -2.2f, 25}}) leaf(c, l[0], l[1], l[2], l[3], l[3] * .30f);
  peonyAt(c, 54, 40, 27); peonyAt(c, 92, 62, 15);
  petal(c, RED, 20, 64, -2.f, 13, 5, 1, .4f, .8f); petal(c, RED, 21, 64, -1.2f, 13, 5, 1, .4f, .8f); petal(c, BLOOM, 20.5f, 64, -1.6f, 14, 4, 1, .4f, .9f); leaf(c, 21, 65, 2.8f, 12, 4); leaf(c, 21, 65, -.2f, 12, 4);
  save("PEONY", c);
}
static void lotus() {                                // calm and rest
  Cv c(112, 88);
  auto pad = [&](float x, float y, float rx, float ry) { c.oval(GREEN, x, y, rx, ry, -.05f, [](float X, float Y, float d) { float a = atan2(Y + .15f, X); return d > .95f ? .08f : .34f + .3f * d + (pow(fabs(cos(a * 5.5f)), 40) > .5f ? .3f : 0) - .15f * X; }); };
  for (float y : {74.f, 80.f, 85.f}) { line(c, BLUE, 14 + (y - 74), y, 50, y - 3, 104 - (y - 74) * 2, y, .55f, .6f); }
  line(c, GREEN, 90, 78, 94, 50, 88, 26, 1.1f, .45f); line(c, GREEN, 56, 80, 62, 66, 54, 50, 1.4f, .45f); line(c, GREEN, 20, 78, 14, 56, 20, 40, 1.1f, .45f);
  pad(84, 24, 25, 11); pad(92, 70, 20, 7.5f); pad(28, 74, 25, 8);
  for (int i : {-4, 4, -3, 3}) petal(c, BLOOM, 54, 53, -1.571f + i * .33f, 31 - abs(i), 9, 1, .85f, .12f);
  for (int i : {-2, 2, -1, 1, 0}) petal(c, BLOOM, 54, 54, -1.571f + i * .34f, 35 - abs(i) * 2, 10.5f, 1, .98f, .22f);
  petal(c, BLOOM, 54, 56, -2.5f, 22, 8, 1, .98f, .3f); petal(c, BLOOM, 54, 56, -.64f, 22, 8, 1, .98f, .3f);
  petal(c, BLOOM, 20, 42, -1.75f, 21, 6, 1, .95f, .15f); petal(c, BLOOM, 20, 42, -1.35f, 20, 5.5f, 1, .95f, .15f);
  save("LOTUS", c);
}
static void ducks() {                                // a pair of mandarin ducks: family and good company
  Cv c(112, 88);
  auto duck = [&](float x, float y, float k, bool drake) {
    auto X = [&](float v) { return x + v * k; }; auto Y = [&](float v) { return y + v * k; };
    petal(c, drake ? BLUE : BARK, X(18), Y(2), -.35f, 18 * k, 5 * k, 1, .4f, .7f); petal(c, drake ? INK : BARK, X(18), Y(4), -.05f, 16 * k, 4 * k, 1, .3f, .5f);
    c.oval(drake ? GOLD : BARK, X(6), Y(6), 23 * k, 11.5f * k, 0, [&](float A, float B, float d) { return d > .94f ? .05f : (drake ? .86f : .95f) - .35f * B - (fmod(A * 7 + fabs(B) * 2 + 9, 1.f) > .8f ? .25f : 0); });
    c.oval(drake ? RED : PEARL, X(-9), Y(5), 9 * k, 9 * k, 0, [&](float, float B, float d) { return d > .92f ? .1f : .72f - .3f * B; });
    if (drake) { for (int i : {0, 1}) line(c, PEARL, X(-3 + i * 3), Y(-2), X(1 + i * 3), Y(4), X(-2 + i * 3), Y(13), .9f * k, 1.f); }
    tube(c, X(-11), Y(3), X(-15), Y(-5), X(-13), Y(-12), [&](float) { return 5 * k; }, [&](Px& q, float t, float v) { q.m = drake ? (t > .35f ? GOLD : RED) : BARK; q.s = cl(.75f - .4f * fabs(v)); });
    c.oval(drake ? GREEN : BARK, X(-14), Y(-14), 8.4f * k, 7.2f * k, 0, [&](float, float B, float d) { return d > .92f ? .05f : .62f - .3f * B; });
    if (drake) { petal(c, GREEN, X(-14), Y(-18), .25f, 19 * k, 5 * k, 1, .4f, .7f); petal(c, RED, X(-17), Y(-20), .3f, 16 * k, 3.4f * k, 1, .4f, .8f); }
    petal(c, PEARL, X(-20), Y(-14), .12f, 18 * k, (drake ? 5 : 2.6f) * k, 1, .9f, 1.f);
    tube(c, X(-20), Y(-12.5f), X(-24), Y(-12), X(-28), Y(-10), [&](float t) { return (2.8f - 1.6f * t) * k; }, [&](Px& q, float, float v) { q.m = drake ? RED : INK; q.s = cl(.7f - .4f * v); });
    c.oval(INK, X(-16.5f), Y(-14.5f), 1.5f * k, 1.5f * k, 0, [](float, float, float) { return 0.f; }); c.oval(PEARL, X(-17), Y(-15), .5f * k, .5f * k, 0, [](float, float, float) { return 1.f; });
    petal(c, drake ? BLUE : INK, X(0), Y(5), .02f, 22 * k, 6 * k, 1, .45f, .75f); for (int i = 0; i < 3; i++) line(c, PEARL, X(5 + i * 4), Y(6 + i * .4f), X(9 + i * 4), Y(7), X(13 + i * 3), Y(6), .4f * k, .9f);
    if (drake) { petal(c, GOLD, X(12), Y(3), -1.25f, 19 * k, 9 * k, 0, .55f, 1.f); line(c, RED, X(13), Y(0), X(15), Y(-7), X(18), Y(-13), .7f * k, .5f); }
  };
  for (auto& p : vector<array<float, 3>>{{14, 40, 66}, {56, 110, 60}}) line(c, BLUE, p[0], p[2], (p[0] + p[1]) / 2, p[2] - 3, p[1], p[2], .6f, .55f);
  duck(78, 38, .82f, false); duck(40, 58, 1.02f, true);
  for (auto& p : vector<array<float, 3>>{{8, 88, 73}, {20, 100, 78}, {36, 78, 83}}) { line(c, BLUE, p[0], p[2], (p[0] + p[1]) / 2, p[2] - 4, p[1], p[2], .8f, .45f); line(c, BLUE, p[0] + 9, p[2] + 2, (p[0] + p[1]) / 2, p[2] - 1, p[1] - 12, p[2] + 2, .5f, .8f); }
  save("DUCKS", c);
}
static void books() {                                // 책거리: learning
  Cv c(112, 88);
  auto book = [&](float x0, float x1, float y, float h, int m) {
    c.each(x0, y, x1, y + h, [&](Px& q, float x, float yy) { float v = (yy - y) / h, u = (x - x0) / (x1 - x0); if (v < 0 || v > 1 || u < 0 || u > 1) return;
      if (v < .16f || v > .84f || u < .045f) { q.m = m; q.s = cl(.72f - .3f * v); } else { q.m = PEARL; q.s = fmod(yy * 1.0f, 1.f) < .3f ? .62f : .95f - .25f * u; } if (u > .985f || v > .97f || v < .03f) { q.m = INK; q.s = .2f; } });
    c.each(x0 + 13, y, x0 + 16, y + h, [&](Px& q, float x, float yy) { if (yy < y + h && yy > y) { q.m = m; q.s = .9f; } });
  };
  c.each(4, 79, 108, 86, [](Px& q, float x, float y) { float e = fabs(x - 56); if (e > 51 || y < 79.5f || y > 85.5f) return; if (y > 82 && e < 44) return; q.m = BARK; q.s = cl(.95f - .10f * (y - 79) + .1f * sin(x * .7f)); });
  book(10, 66, 68, 11.5f, BLUE); book(14, 62, 57, 11, RED); book(9, 60, 46, 11, GREEN); book(16, 64, 36, 10, GOLD);
  for (auto& b : vector<array<float, 4>>{{82, 6, 0, 0}, {90, 2, 1, 0}, {97, 12, 2, 0}, {76, 16, 3, 0}}) {
    float tx = b[0], ty = b[1], bx = 87 + (tx - 87) * .15f; line(c, BARK, bx, 56, (bx + tx) / 2, 34, tx, ty + 11, 1.2f, .95f); petal(c, INK, tx - (tx - bx) * .02f, ty + 13, -1.571f + (tx - bx) * .02f, 14, 3, 1, .55f, .05f); }
  c.each(74, 46, 101, 80, [](Px& q, float x, float y) { float u = (x - 87) / 12.5f; if (fabs(u) > 1) return; q.m = PEARL; q.s = cl(.95f - .45f * pow(max(0.f, u * .8f + .25f), 1.4f)); if (y < 47 || y > 78.5f || fabs(u) > .96f) q.s = .12f; if (fabs(y - 50) < .7f || fabs(y - 75) < .7f) { q.m = BLUE; q.s = .45f; } });
  for (int i = 0; i < 5; i++) petal(c, BLUE, 86, 63, i * 1.2566f - 1.571f, 9, 3.6f, 0, .3f, .75f); c.oval(GOLD, 86, 63, 1.8f, 1.8f, 0, [](float, float, float) { return .9f; });
  c.oval(BLOOM, 38, 25, 12, 11, 0, [](float X, float Y, float d) { return d > .94f ? .02f : .72f - .4f * X + .15f * Y - (fabs(X + .15f - .12f * Y) < .05f ? .25f : 0); }); petal(c, BLOOM, 34, 18, -1.2f, 7, 3.4f, 1, .3f, .1f); leaf(c, 40, 34, .05f, 22, 6); leaf(c, 36, 34, 3.0f, 20, 5.5f);
  save("BOOKS", c);
}
static void tiger() {                                // courage, and a guardian
  Cv c(112, 88);
  auto fur = [](Px& q, float t, float v) { q.m = fabs(v) > .93f ? INK : GOLD; q.s = fabs(v) > .93f ? .15f : cl(.84f - .28f * fabs(v)); };
  tube(c, 84, 74, 108, 72, 98, 40, [](float) { return 4.2f; }, [](Px& q, float t, float v) { bool b = fmod(t * 6, 1.f) > .6f || t > .93f; q.m = b || fabs(v) > .9f ? INK : GOLD; q.s = b ? .2f : cl(.82f - .3f * fabs(v)); });
  tube(c, 52, 42, 86, 34, 82, 72, [](float t) { return 15 + 4 * t; }, fur);
  c.oval(GOLD, 82, 72, 17, 13, 0, [](float X, float Y, float d) { return d > .95f ? .05f : .84f - .2f * Y - .15f * d; });
  for (auto& p : vector<array<float, 6>>{{62, 26, 66, 32, 64, 40}, {72, 29, 74, 36, 70, 44}, {82, 36, 81, 42, 75, 48}, {91, 46, 87, 50, 80, 52}, {97, 58, 91, 60, 84, 59}, {98, 70, 92, 69, 86, 66}}) line(c, INK, p[0], p[1], p[2], p[3], p[4], p[5], 1.9f, .15f);
  tube(c, 56, 54, 58, 68, 55, 80, [](float) { return 7.2f; }, fur); tube(c, 34, 54, 34, 68, 32, 80, [](float) { return 7.2f; }, fur);
  for (float x : {30.f, 54.f}) { c.oval(GOLD, x, 81, 9.5f, 5.5f, 0, [](float, float Y, float d) { return d > .9f ? .05f : .95f - .2f * Y; }); for (int i : {-1, 1}) line(c, INK, x + i * 3, 80, x + i * 3, 82, x + i * 3, 85, .5f, .1f); for (int i : {0, 1}) line(c, INK, x - 3, 62 + i * 7, x + 3, 64 + i * 7, x + 9, 62 + i * 7, 1.1f, .15f); }
  c.oval(PEARL, 43, 60, 8, 12, 0, [](float, float Y, float) { return .92f - .25f * Y; });
  for (float x : {22.f, 60.f}) { c.oval(GOLD, x, 15, 7, 7, 0, [](float, float, float d) { return d > .86f ? .02f : .7f; }); c.oval(BLOOM, x, 16, 3.6f, 3.8f, 0, [](float, float, float) { return .35f; }); }
  c.oval(GOLD, 41, 32, 27, 23, 0, [](float X, float Y, float d) { return d > .955f ? .02f : .92f - .22f * d - .1f * Y; });
  for (float s : {-1.f, 1.f}) {
    c.oval(PEARL, 41 + s * 7.5f, 43, 9.5f, 7.5f, 0, [](float, float Y, float) { return .97f - .22f * Y; });
    c.oval(PEARL, 41 + s * 11, 27, 7.6f, 7, 0, [](float, float, float d) { return d > .87f ? .02f : 1.f; }); c.oval(GREEN, 41 + s * 10.4f, 27.6f, 4.8f, 4.8f, 0, [](float, float, float d) { return .75f + .2f * d; }); c.oval(INK, 41 + s * 10, 27.8f, 2.7f, 2.9f, 0, [](float, float, float) { return 0.f; }); c.oval(PEARL, 40 + s * 10, 26.6f, .9f, .9f, 0, [](float, float, float) { return 1.f; });
    line(c, INK, 41 + s * 4, 17, 41 + s * 10, 13.5f, 41 + s * 17, 18, 1.5f, .12f); line(c, INK, 41 + s * 24.5f, 31, 41 + s * 20, 32, 41 + s * 17.5f, 36, 1.5f, .12f); line(c, INK, 41 + s * 23, 39, 41 + s * 20, 39, 41 + s * 17, 42, 1.4f, .12f);
    for (int i : {0, 1, 2}) { c.oval(INK, 41 + s * (6 + i * 2.6f), 42 + (i & 1) * 2.4f, .6f, .6f, 0, [](float, float, float) { return .2f; }); line(c, INK, 41 + s * 14, 43 + i * 2, 41 + s * 22, 42 + i * 3.4f, 41 + s * 31, 41 + i * 5.5f, .4f, .3f); }
    line(c, INK, 41, 45, 41 + s * 3, 50, 41 + s * 9, 47, .85f, .1f);
  }
  line(c, INK, 41, 10, 41, 14, 41, 19, 1.5f, .12f); line(c, INK, 36, 13, 41, 16, 46, 13, 1.2f, .12f);
  petal(c, RED, 41, 45, -1.571f, 9, 6.5f, 0, .5f, .65f); c.oval(RED, 41, 50.5f, 3.2f, 2.4f, 0, [](float, float, float) { return .75f; });
  save("TIGER", c);
}
static void butterflies() {                          // joy, play and pleasant change
  Cv c(112, 88);
  line(c, GREEN, 52, 87, 46, 74, 34, 68, 1.1f, .5f); line(c, GREEN, 56, 87, 64, 76, 78, 72, 1.1f, .5f); line(c, GREEN, 54, 87, 54, 78, 56, 66, 1.1f, .5f);
  leaf(c, 50, 82, 2.9f, 24, 6); leaf(c, 58, 82, .15f, 26, 6); leaf(c, 54, 76, -2.6f, 14, 4); leaf(c, 56, 78, -.5f, 14, 4);
  bloom(c, 31, 69, 12, .4f); bloom(c, 81, 71, 11, 1.1f); bloom(c, 56, 62, 9, .1f); bud(c, 98, 78, 4);
  auto fly = [&](float x, float y, float k, float rot, int m, int n) {
    for (float s : {-1.f, 1.f}) {
      auto at = [&](float a) { return rot + s * a; };
      petal(c, INK, x, y, at(1.95f), 24 * k, 12.5f * k, 0, .1f, .25f); petal(c, n, x, y, at(1.95f), 20 * k, 9.5f * k, 0, .45f, .9f);
      petal(c, INK, x, y, at(.95f), 33 * k, 15 * k, 0, .1f, .25f); petal(c, m, x, y, at(.95f), 27.5f * k, 11.5f * k, 0, .35f, .95f);
      for (auto& p : vector<array<float, 3>>{{.8f, 18, 2.8f}, {1.15f, 17, 2.2f}, {1.95f, 14, 2.8f}}) c.oval(PEARL, x + cos(at(p[0])) * p[1] * k, y + sin(at(p[0])) * p[1] * k, p[2] * k, p[2] * k, 0, [](float, float, float d) { return d > .65f ? .1f : 1.f; });
      for (float a : {.6f, .8f, 1.f, 1.2f}) c.oval(PEARL, x + cos(at(a)) * 30 * k, y + sin(at(a)) * 30 * k, .9f * k, .9f * k, 0, [](float, float, float) { return .95f; });
      float fx = x + cos(rot) * 9 * k, fy = y + sin(rot) * 9 * k; line(c, INK, fx, fy, x + cos(at(.1f)) * 14 * k, y + sin(at(.1f)) * 14 * k, x + cos(at(.3f)) * 18 * k, y + sin(at(.3f)) * 18 * k, .55f, .1f);
    }
    line(c, INK, x + cos(rot) * 10 * k, y + sin(rot) * 10 * k, x, y, x - cos(rot) * 14 * k, y - sin(rot) * 14 * k, 2.1f * k, .3f);
  };
  fly(37, 28, .95f, -1.1f, GOLD, RED); fly(86, 30, .72f, -2.1f, BLUE, BLOOM);
  save("BUTTERFLY", c);
}
static void tea() {                                  // rest and a warm table: celadon on a small wooden table
  Cv c(112, 88);
  tube(c, 24, 74, 20, 80, 24, 87, [](float) { return 2.4f; }, [](Px& q, float, float v) { q.m = BARK; q.s = cl(.6f - .4f * v); }); tube(c, 90, 74, 94, 80, 90, 87, [](float) { return 2.4f; }, [](Px& q, float, float v) { q.m = BARK; q.s = cl(.6f - .4f * v); });
  c.oval(BARK, 57, 70, 51, 9.5f, 0, [](float, float, float) { return .25f; }); c.oval(BARK, 57, 67.5f, 51, 9.5f, 0, [](float X, float Y, float d) { return d > .95f ? 1.f : .72f + .12f * sin(Y * 14 + X * 3) - .1f * d; });
  tube(c, 82, 34, 106, 32, 86, 58, [](float) { return 2.5f; }, [](Px& q, float, float v) { q.m = GREEN; q.s = cl(.78f - .5f * fabs(v)); });
  tube(c, 50, 56, 40, 50, 37, 34, [](float t) { return 4.6f - 2.3f * t; }, [](Px& q, float, float v) { q.m = GREEN; q.s = cl(.85f - .5f * fabs(v + .2f)); });
  c.oval(GREEN, 68, 48, 22, 20.5f, 0, [](float X, float Y, float d) { float hl = exp(-(pow((X + .4f) / .2f, 2) + pow((Y + .42f) / .2f, 2))); return d > .965f ? .1f : .92f - .42f * pow(max(0.f, X * .6f + Y * .55f + .3f), 1.4f) + .3f * hl; });
  c.each(56, 64, 80, 70, [](Px& q, float x, float y) { if (fabs(x - 68) < 11 && y < 69.5f && y > 65) { q.m = GREEN; q.s = .4f; } });
  c.oval(GREEN, 68, 29.5f, 12, 4, 0, [](float, float Y, float d) { return d > .88f ? .12f : .85f - .25f * Y; }); c.oval(GREEN, 68, 24.5f, 3.4f, 3.2f, 0, [](float X, float, float d) { return d > .85f ? .15f : .85f - .3f * X; });
  for (int i = 0; i < 5; i++) petal(c, PEARL, 67, 49, i * 1.2566f - 1.571f, 8, 3.6f, 0, .85f, 1.f); c.oval(GOLD, 67, 49, 1.6f, 1.6f, 0, [](float, float, float) { return .8f; });   // inlaid blossom
  c.oval(PEARL, 24, 60, 12, 10.5f, 0, [](float X, float Y, float d) { return d > .95f ? .1f : .92f - .35f * max(0.f, X * .8f + Y * .3f); }); c.each(10, 48, 38, 54.5f, [](Px& q, float, float) { q.m = -1; });
  c.oval(PEARL, 24, 54.5f, 11.4f, 3.3f, 0, [](float, float, float d) { return d > .85f ? .3f : 1.f; }); c.oval(GOLD, 24, 55, 9.2f, 2.2f, 0, [](float, float Y, float) { return .6f + .2f * Y; });
  for (int i : {0, 1}) { float x = 20 + i * 8; line(c, INK, x, 49, x - 5, 42, x, 36, .5f, .95f); line(c, INK, x, 36, x + 5, 30, x + 1, 23, .4f, 1.f); }
  save("TEA", c);
}
// ---------------------------------------------------------------- money and relationships
static void coinAt(Cv& c, float x, float y, float r, float sq = 1) {   // 엽전: round, with a square hole
  c.oval(GOLD, x, y, r, r * sq, 0, [&](float X, float Y, float d) {
    if (d > .93f) return .02f; if (d > .76f) return .95f - .3f * (X + Y) * .5f; if (d > .70f) return .2f;
    float a = fabs(X), b = fabs(Y); if (a < .25f && b < .25f) return a > .17f || b > .17f ? .95f : 0.f;
    if ((a < .10f && b > .34f && b < .62f) || (b < .10f && a > .34f && a < .62f) || (fabs(b - .48f) < .05f && a < .17f) || (fabs(a - .48f) < .05f && b < .17f)) return .15f;
    return .66f - .16f * (X + Y); });
}
static void coins() {
  Cv c(112, 88);
  c.curve(RED, 60, 2, 34, 12, 20, 30, 1.5f, 1.5f, [](float, float d) { return .8f - .4f * d; }); c.curve(RED, 62, 2, 84, 10, 96, 26, 1.5f, 1.5f, [](float, float d) { return .8f - .4f * d; });
  for (float s : {-1.f, 1.f}) { petal(c, RED, 61, 6, 1.571f - s * 1.9f, 15, 5, 1, .4f, .8f); }
  c.oval(RED, 61, 6, 3.6f, 3.4f, 0, [](float X, float Y, float d) { return d > .85f ? .15f : .8f - .3f * Y; });
  for (auto& p : vector<array<float, 2>>{{16, 34}, {20, 45}, {27, 55}, {98, 31}, {97, 43}, {91, 54}}) coinAt(c, p[0], p[1], 11.5f);
  for (auto& p : vector<array<float, 2>>{{61, 22}}) { line(c, RED, 61, 8, 61, 12, 61, 14, 1.2f, .7f); coinAt(c, p[0], p[1] + 6, 15); }
  for (int i = 0; i < 7; i++) line(c, RED, 57 + i * 1.3f, 43, 57 + i * 1.3f, 48, 55 + i * 2, 57, .6f, .85f - (i & 1) * .25f);
  for (auto& p : vector<array<float, 2>>{{26, 78}, {48, 80}, {72, 80}, {94, 77}, {37, 68}, {60, 69}, {83, 67}}) coinAt(c, p[0], p[1], 13, .56f);
  save("COINS", c);
}
static void pig() {                                  // 복돼지
  Cv c(112, 88);
  tube(c, 92, 40, 106, 36, 100, 26, [](float t) { return 2.2f - .8f * t; }, [](Px& q, float, float v) { q.m = BLOOM; q.s = cl(.5f - .35f * fabs(v)); });
  for (float x : {38.f, 78.f}) tube(c, x + 7, 60, x + 7, 70, x + 6, 78, [](float) { return 6; }, [](Px& q, float t, float v) { q.m = t > .88f ? BARK : BLOOM; q.s = cl(.35f - .3f * fabs(v)); });
  c.oval(BLOOM, 62, 47, 34, 25, 0, [](float X, float Y, float d) { return d > .965f ? .02f : .78f - .36f * Y - .12f * X; });
  for (float x : {38.f, 78.f}) tube(c, x, 62, x, 72, x - 1, 80, [](float) { return 6.6f; }, [](Px& q, float t, float v) { q.m = t > .88f ? BARK : BLOOM; q.s = cl(t > .88f ? .4f : .66f - .55f * pow(fabs(v), 3)); });
  petal(c, BLOOM, 22, 26, -2.1f, 17, 9, 1, .5f, .3f); petal(c, BLOOM, 46, 24, -1.0f, 17, 9, 1, .5f, .3f);
  c.oval(BLOOM, 33, 41, 21, 19.5f, 0, [](float X, float Y, float d) { return d > .955f ? .02f : .84f - .28f * Y - .1f * X; });
  for (float x : {19.f, 48.f}) c.oval(RED, x, 47, 4, 2.8f, 0, [](float, float, float) { return .95f; });
  c.oval(BLOOM, 32, 47, 9.5f, 7, 0, [](float, float Y, float d) { return d > .9f ? .05f : .55f - .2f * Y; }); for (float x : {28.8f, 35.2f}) c.oval(BLOOM, x, 47, 1.5f, 2.5f, 0, [](float, float, float) { return 0.f; });
  line(c, BLOOM, 26, 56, 32, 60, 39, 56, .8f, .02f);
  for (float x : {24.f, 41.f}) { line(c, INK, x - 3, 38, x, 34.5f, x + 3, 38, .95f, .05f); }
  tube(c, 46, 60, 58, 68, 70, 24, [](float) { return 1.5f; }, [](Px& q, float, float v) { q.m = GOLD; q.s = cl(.9f - .4f * fabs(v)); });
  c.oval(RED, 66, 50, 11.5f, 10.5f, 0, [](float X, float Y, float d) { return d > .94f ? .08f : .72f - .3f * X - .2f * Y; }); petal(c, RED, 61, 42, -2.0f, 9, 5, 0, .4f, .8f); petal(c, RED, 66, 41, -1.571f, 10, 5, 0, .4f, .8f); petal(c, RED, 71, 42, -1.14f, 9, 5, 0, .4f, .8f); line(c, GOLD, 58, 41, 66, 44, 74, 41, 1.2f, .9f);
  for (int i = 0; i < 5; i++) petal(c, GOLD, 66, 52, i * 1.2566f - 1.571f, 6.5f, 2.8f, 0, .7f, 1.f); c.oval(RED, 66, 52, 1.4f, 1.4f, 0, [](float, float, float) { return .2f; });
  coinAt(c, 12, 79, 9, .6f); coinAt(c, 100, 79, 10, .6f); coinAt(c, 58, 82, 9, .5f);
  save("PIG", c);
}
static void toad() {                                 // 금두꺼비
  Cv c(112, 88);
  for (auto& p : vector<array<float, 2>>{{22, 76}, {42, 80}, {66, 80}, {90, 76}, {104, 80}, {10, 81}}) coinAt(c, p[0], p[1], 12, .52f);
  auto skin = [](float X, float Y, float d) { float w = fmod(fabs(sin(X * 7.3f + Y * 3.1f) * cos(Y * 8.7f - X * 2.3f)) * 3, 1.f); return d > .955f ? .02f : .82f - .34f * Y - .12f * X + (w > .86f ? .2f : 0); };
  c.oval(GOLD, 26, 60, 17, 13, .5f, skin); c.oval(GOLD, 88, 60, 17, 13, -.5f, skin);
  c.oval(GOLD, 57, 50, 32, 25, 0, skin);
  c.oval(PEARL, 57, 60, 19, 14, 0, [](float, float Y, float d) { return .92f - .3f * d - .12f * Y; });
  c.oval(GOLD, 57, 36, 28, 17, 0, skin);
  for (float s : {-1.f, 1.f}) {
    c.oval(GOLD, 57 + s * 17, 22, 9.5f, 9, 0, [](float X, float Y, float d) { return d > .93f ? .02f : .9f - .3f * Y; }); c.oval(PEARL, 57 + s * 17.5f, 21.5f, 6, 6, 0, [](float, float, float d) { return d > .88f ? .02f : 1.f; }); c.oval(INK, 57 + s * 17, 22, 3.6f, 3.9f, 0, [](float, float, float) { return 0.f; }); c.oval(PEARL, 56 + s * 17, 20.5f, 1.2f, 1.2f, 0, [](float, float, float) { return 1.f; });
    tube(c, 57 + s * 22, 56, 57 + s * 30, 66, 57 + s * 22, 75, [](float t) { return 6.2f - 1.4f * t; }, [](Px& q, float, float v) { q.m = GOLD; q.s = fabs(v) > .9f ? .02f : cl(.85f - .4f * fabs(v)); });
    for (int i : {-1, 0, 1}) petal(c, GOLD, 57 + s * 22, 73, 1.571f - s * .3f + i * .55f, 9, 2.6f, 0, .5f, .9f);
    c.oval(RED, 57 + s * 20, 38, 4.4f, 2.8f, 0, [](float, float, float) { return .9f; });
  }
  line(c, INK, 36, 38, 57, 52, 78, 38, 1.2f, .05f); c.oval(INK, 54, 32, .9f, .9f, 0, [](float, float, float) { return .1f; }); c.oval(INK, 60, 32, .9f, .9f, 0, [](float, float, float) { return .1f; });
  coinAt(c, 57, 53, 9.5f);
  save("TOAD", c);
}
static void persimmon() {                            // harvest
  Cv c(112, 88);
  twig(c, 112, 10, 80, 6, 56, 18, 3.6f, 2.4f); twig(c, 56, 18, 34, 26, 8, 20, 2.4f, .9f); twig(c, 84, 9, 92, 24, 90, 34, 1.8f, 1.f); twig(c, 54, 18, 54, 28, 52, 36, 1.6f, 1.f); twig(c, 28, 23, 24, 32, 22, 38, 1.4f, .9f);
  leaf(c, 74, 9, 2.0f, 26, 8); leaf(c, 38, 22, -2.4f, 22, 7); leaf(c, 98, 14, .9f, 20, 6.5f); leaf(c, 12, 20, 2.6f, 14, 5); leaf(c, 62, 14, -.7f, 17, 5.5f);
  for (auto& p : vector<array<float, 3>>{{52, 54, 19}, {89, 50, 17}, {21, 53, 15}}) {
    float x = p[0], y = p[1], r = p[2];
    c.oval(RED, x, y, r, r * .86f, 0, [](float X, float Y, float d) { return d > .955f ? .05f : .84f - .34f * X * .7f - .3f * Y + .28f * exp(-(pow((X + .4f) / .2f, 2) + pow((Y + .3f) / .2f, 2))) - (fabs(X) < .03f && Y > .1f ? .12f : 0); });
    for (int i = 0; i < 4; i++) petal(c, GREEN, x, y - r * .72f, .35f + i * .82f, r * .62f, r * .26f, 1, .35f, .7f); line(c, BARK, x, y - r * .7f, x, y - r * .9f, x, y - r * 1.05f, 1.3f, .4f);
  }
  leaf(c, 60, 76, .2f, 20, 6); leaf(c, 36, 78, 2.9f, 18, 5.5f);
  save("PERSIMMON", c);
}
static void treasure() {                             // a rice jar brimming with coins
  Cv c(112, 88);
  for (auto& p : vector<array<float, 2>>{{56, 10}, {42, 17}, {70, 17}, {56, 21}, {32, 24}, {80, 24}, {46, 27}, {66, 27}}) coinAt(c, p[0], p[1], 11, .8f);
  c.each(8, 26, 104, 86, [](Px& q, float x, float y) {
    float hw; if (y < 33) hw = 34; else { float t = (y - 52) / 36; hw = 43 * sqrt(max(0.f, 1 - t * t * .62f)); if (y < 37) hw = min(hw, 36.f); } if (y > 84.5f || y < 27.5f) return;
    float u = (x - 56) / hw; if (fabs(u) > 1) return; q.m = BARK; float l = .82f - .55f * pow(max(0.f, u * .8f + .25f), 1.4f) - .25f * max(0.f, -u - .6f) + .3f * exp(-(pow((u + .45f) / .13f, 2) + pow((y - 46) / 11, 2)));
    if (y < 33) l += .12f; if (fabs(y - 33.4f) < .8f || y > 83.6f || fabs(u) > .975f) l = .02f; if (fabs(y - 44) < .5f || fabs(y - 71) < .5f) l -= .2f; q.s = cl(l); });
  c.each(38, 46, 74, 76, [](Px& q, float x, float y) { float X = fabs(x - 56), Y = fabs(y - 59); if (X + Y > 15) return; q.m = X + Y > 13.6f ? GOLD : RED; q.s = X + Y > 13.6f ? .95f : .66f; });
  for (int i = 0; i < 5; i++) petal(c, GOLD, 56, 59, i * 1.2566f - 1.571f, 8, 3.4f, 0, .6f, 1.f); c.oval(RED, 56, 59, 1.8f, 1.8f, 0, [](float, float, float) { return .25f; });
  coinAt(c, 13, 80, 10, .6f); coinAt(c, 100, 81, 10, .55f);
  save("TREASURE", c);
}
static void knot() {                                 // 노리개: ties that hold
  Cv c(112, 88);
  auto cord = [&](int m, float ax, float ay, float bx, float by, float cx, float cy) { c.curve(m, ax, ay, bx, by, cx, cy, 2.1f, 2.1f, [](float, float d) { return fabs(d) > .62f ? .12f : .85f - .4f * d; }); };
  c.curve(GOLD, 46, 3, 56, -3, 66, 3, 1.3f, 1.3f, [](float, float) { return .85f; }); cord(RED, 56, 0, 56, 6, 56, 12);
  for (float s : {-1.f, 1.f}) {
    cord(RED, 56, 14, 56 + s * 30, -4, 56 + s * 30, 16); cord(RED, 56 + s * 30, 16, 56 + s * 28, 28, 56, 20);
    cord(BLUE, 56, 22, 56 + s * 44, 12, 56 + s * 40, 30); cord(BLUE, 56 + s * 40, 30, 56 + s * 34, 42, 56, 26);
    cord(RED, 56, 30, 56 + s * 26, 28, 56 + s * 22, 40); cord(RED, 56 + s * 22, 40, 56 + s * 14, 48, 56, 36);
  }
  for (int j = 0; j < 4; j++) for (int i = 0; i < 4; i++) { float x = 56 + (i - j) * 4.4f, y = 11 + (i + j) * 4.4f; c.oval((i + j) & 1 ? BLUE : RED, x, y, 3.3f, 3.3f, 0, [](float X, float Y, float d) { return d > .84f ? .08f : .85f - .3f * (X + Y) * .5f; }); }
  cord(RED, 56, 40, 56, 44, 56, 47);
  c.oval(GREEN, 56, 53, 10, 7.5f, 0, [](float X, float Y, float d) { return d > .92f ? .1f : d < .34f ? .12f : 1.f - .25f * (X + Y) * .6f; });
  for (auto& t : vector<array<float, 2>>{{34, BLUE}, {56, RED}, {78, GOLD}}) {
    float x = t[0]; int m = t[1]; c.curve(m, 56, 59, (56 + x) / 2, 59, x, 64, 1, 1, [](float, float) { return .6f; });
    c.oval(GOLD, x, 65, 4.6f, 2.6f, 0, [](float, float Y, float d) { return d > .85f ? .1f : .95f - .3f * Y; }); for (int i = -6; i < 7; i++) c.curve(m, x + i * .5f, 67, x + i * .65f, 76, x + i * .8f, 87, .62f, .5f, [&](float q, float) { return .85f - .3f * q - (i & 1) * .22f; });
  }
  save("KNOT", c);
}
static void geese() {                                // wooden wedding geese wrapped in red and blue
  Cv c(112, 88);
  auto goose = [&](float x, float s, int cloth, int trim) {
    auto X = [&](float v) { return x + v * s; };
    petal(c, BARK, X(-20), 56, s > 0 ? 3.5f : -.36f, 17, 5, 1, .5f, .9f);
    c.oval(BARK, x, 62, 25, 16, 0, [&](float A, float B, float d) { return d > .955f ? .02f : .98f - .4f * B + .05f * sin(B * 22 + A * 4); });
    tube(c, X(16), 58, X(27), 46, X(15), 29, [](float t) { return 7.5f - 2.6f * t; }, [](Px& q, float t, float v) { q.m = BARK; q.s = fabs(v) > .9f ? .02f : cl(1.f - .4f * fabs(v)); });
    c.oval(BARK, X(16), 25, 8, 7, 0, [](float, float B, float d) { return d > .93f ? .02f : 1.f - .3f * B; });
    tube(c, X(22), 25, X(27), 25, X(32), 28, [](float t) { return 3 - 1.8f * t; }, [](Px& q, float, float v) { q.m = GOLD; q.s = cl(.7f - .4f * v); });
    c.oval(INK, X(18.5f), 23.5f, 1.5f, 1.6f, 0, [](float, float, float) { return 0.f; }); line(c, RED, X(24), 27.5f, X(27), 28, X(30), 28.6f, .5f, .6f);
    c.oval(cloth, X(-3), 65, 21.5f, 16.5f, 0, [&](float A, float B, float d) { return d > .95f ? .04f : .74f - .28f * B - .12f * pow(fabs(sin(A * 7 + B * 3)), 6); });
    c.each(x - 25, 66, x + 25, 72, [&](Px& q, float px, float py) { float yy = 69 + 1.6f * sin((px - x) * .16f); if (q.m == cloth && fabs(py - yy) < 1.5f) { q.m = GOLD; q.s = .95f; } });
    petal(c, trim, X(6), 50, s > 0 ? -.5f : 3.64f, 13, 5.5f, 1, .4f, .85f); petal(c, trim, X(6), 50, s > 0 ? -2.3f : -.84f, 13, 5.5f, 1, .4f, .85f); c.oval(trim, X(6), 50, 3.4f, 3.2f, 0, [](float, float B, float d) { return d > .85f ? .1f : .8f - .3f * B; });
    for (int i = 0; i < 5; i++) petal(c, GOLD, X(-7), 60, i * 1.2566f - 1.571f, 4.6f, 2, 0, .7f, 1.f);
  };
  goose(27, 1, RED, BLUE); goose(85, -1, BLUE, RED);
  save("GEESE", c);
}
static void shoes() {                                // 꽃신: two that belong side by side
  Cv c(112, 88);
  auto shoe = [&](float x, float y, int m, int trim) {
    auto top = [&](float u) { return u < .60f ? 5 + 7.f * sin(u / .60f * 3.1416f) : u < .86f ? 5 + 5 * sin((u - .60f) / .26f * 1.571f) : 10 - 12 * pow((u - .86f) / .14f, 1.5f); };   // curls up at the toe
    c.each(x, y - 8, x + 74, y + 34, [&](Px& q, float px, float py) {
      float u = (px - x) / 64; if (u < 0 || u > 1) return; float t = y + top(u), b = y + 31 - 1.5f * sin(u * 3.1416f) - (u > .74f ? 27 * pow((u - .74f) / .26f, 2.6f) : 0) - (u < .12f ? 110 * pow(.12f - u, 1.4f) : 0); if (py < t || py > b) return;
      float v = (py - t) / max(1.f, b - t); if (b - py < 3.4f) { q.m = PEARL; q.s = cl(b - py < .8f ? .05f : .95f - .2f * u); } else { q.m = m; q.s = cl(.88f - .4f * v); } if (py - t < 2.2f) { q.m = trim; q.s = .85f; } if (u > .82f && py - t > 2.2f && b - py > 3.4f) { q.m = trim; q.s = cl(.75f - .3f * v); } });
    c.oval(INK, x + 20, y + 8.5f, 17, 4.2f, 0, [](float, float Y, float) { return Y < 0 ? .12f : .28f; }); c.curve(trim, x + 2, y + 8, x + 20, y + 19.5f, x + 38, y + 8, 1.2f, 1.2f, [](float, float) { return .9f; });
    for (int i = 0; i < 5; i++) petal(c, BLOOM, x + 45, y + 22.5f, i * 1.2566f - 1.571f, 5.2f, 2.4f, 0, .6f, 1.f); c.oval(GOLD, x + 45, y + 22.5f, 1.2f, 1.2f, 0, [](float, float, float) { return .95f; });
    petal(c, GREEN, x + 39, y + 24, 2.9f, 9, 2.6f, 1, .5f, .9f); petal(c, GREEN, x + 50, y + 21, -.35f, 7, 2.2f, 1, .5f, .9f);
  };
  shoe(40, 8, BLUE, GOLD); shoe(8, 46, RED, GOLD);
  bloom(c, 14, 20, 9.5f, .3f); bud(c, 27, 34, 3.4f); bloom(c, 97, 73, 9, 1.f); bud(c, 84, 81, 3);
  save("SHOES", c);
}
static void trees() {                                // 연리지: two trees grown into one
  Cv c(112, 88);
  c.oval(GREEN, 56, 83, 46, 5, 0, [](float X, float Y, float d) { return .55f - .25f * Y; });
  twig(c, 26, 84, 34, 66, 54, 54, 5.4f, 4.2f); twig(c, 86, 84, 78, 66, 57, 54, 5.4f, 4.2f); twig(c, 55, 58, 58, 48, 55, 34, 6.4f, 4.f);
  twig(c, 55, 44, 40, 36, 24, 34, 3.2f, 1.2f); twig(c, 56, 42, 72, 36, 88, 34, 3.2f, 1.2f); twig(c, 55, 36, 48, 24, 38, 16, 2.6f, 1); twig(c, 55, 36, 64, 24, 76, 15, 2.6f, 1);
  for (auto& p : vector<array<float, 3>>{{22, 34, 14}, {90, 34, 14}, {36, 17, 15}, {76, 16, 15}, {56, 12, 13}, {42, 34, 11}, {70, 34, 11}}) needles(c, p[0], p[1], p[2]);
  for (auto& p : vector<array<float, 3>>{{18, 30, 6}, {36, 14, 6.5f}, {58, 10, 6}, {78, 13, 6.5f}, {94, 33, 6}, {48, 26, 5.5f}, {68, 28, 5.5f}, {30, 38, 5}, {82, 40, 5}}) bloom(c, p[0], p[1], p[2], p[0] * .1f);
  auto bird = [&](float x, float s, int m) { petal(c, m, x - s * 4, 72, s > 0 ? 3.5f : -.36f, 12, 2.6f, 1, .3f, .5f); c.oval(m, x, 70, 7, 5.4f, 0, [](float, float Y, float d) { return d > .92f ? .04f : .8f - .3f * Y; }); c.oval(PEARL, x + s * 1.5f, 72, 4.4f, 3.2f, 0, [](float, float, float) { return .95f; }); c.oval(m, x + s * 5.5f, 65.5f, 4, 3.8f, 0, [](float, float Y, float d) { return d > .9f ? .04f : .8f - .3f * Y; }); c.oval(INK, x + s * 6.5f, 65, .8f, .8f, 0, [](float, float, float) { return 0.f; }); petal(c, GOLD, x + s * 8.8f, 66, s > 0 ? .1f : 3.04f, 4.4f, 1.5f, 1, .7f, .7f); };
  bird(45, 1, BLUE); bird(67, -1, RED);
  save("TREES", c);
}
static void moonpair() {                             // full moon over a stone bridge, two lanterns side by side
  Cv c(112, 88);
  c.oval(GOLD, 76, 25, 21, 21, 0, [](float X, float Y, float d) { return d > .96f ? .6f : .98f - .07f * noise(X * 3 + 5, Y * 3 + 5); });
  twig(c, 0, 4, 18, 12, 40, 10, 3, 1); twig(c, 14, 10, 26, 22, 28, 34, 1.7f, .7f); bloom(c, 20, 12, 8, .4f); bloom(c, 38, 11, 7, 1); bloom(c, 27, 28, 7, 2); bud(c, 48, 9, 2.8f); bud(c, 8, 16, 3);
  c.each(4, 50, 110, 86, [](Px& q, float x, float y) { float u = (x - 57) / 52; if (fabs(u) > 1) return; float t = 70 - 13 * (1 - u * u), b = 86, a = pow((x - 57) / 26, 2) + pow((y - 88) / 22, 2); if (y < t || y > b - .5f || a < 1) return; q.m = PEARL; float jx = fmod(x + (int)((y - t) / 6) * 5, 11.f), jy = fmod(y - t, 6.f); q.s = cl(y - t < 1 ? 1.f : (jx < .7f || jy < .7f || a < 1.09f) ? .15f : .58f - .010f * (y - t) + .1f * h2((int)(x / 11), (int)((y - t) / 6))); });
  for (float y : {80.f, 85.f}) line(c, BLUE, 36, y, 57, y - 3, 78, y, .8f, .6f);
  auto lamp = [&](float x, int m) { line(c, BARK, x, 58, x, 50, x, 36, .8f, .5f); c.oval(m, x, 45, 6.6f, 8, 0, [](float X, float Y, float d) { return d > .92f ? .05f : 1.f - .4f * fabs(X) - .2f * (fabs(sin(X * 7)) > .93f); }); for (float y : {37.f, 53.f}) c.oval(GOLD, x, y, 3.8f, 1.5f, 0, [](float, float, float) { return .85f; }); line(c, m, x, 54, x, 57, x, 61, 1, .5f); };
  lamp(47, RED); lamp(65, BLUE);
  save("BRIDGE", c);
}
int main(int, char** a) {
  out = fopen(a[1], "w");
  fprintf(out, "// Generated by tools/decor.cpp. Original artwork.\n#pragma once\n#include <cstdint>\nstruct Art { int w, h; const uint8_t *px, *a; const uint16_t* r; };\n");
  plum(); jar(); pouch(); lantern(); eave(); cloud(); crane(); magpie(); carp(); peony(); lotus(); ducks(); books(); tiger(); butterflies(); tea(); coins(); pig(); toad(); persimmon(); treasure(); knot(); geese(); shoes(); trees(); moonpair(); chart(); paper(); fclose(out);
  printf("ornaments %zu bytes\n", total);
}
