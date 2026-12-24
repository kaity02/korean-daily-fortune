// Paints the still parts of the 일월오봉도 scene (peaks, pines, one wave) into src/art.h.
// Colour is not stored: each pixel holds a material and a shade, so the display can relight it.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <random>
#include <vector>
using namespace std;
const int S = 4, W = 320, H = 240, Y0 = 36, Y1 = 196;
struct Px { int m = -1; float s = 0; };
static vector<Px> cv(W * S * H * S);
static mt19937 rng(5);
static float rnd(float a, float b) { return uniform_real_distribution<float>(a, b)(rng); }
static float h2(int x, int y) { uint32_t n = x * 374761393u + y * 668265263u; n = (n ^ (n >> 13)) * 1274126177u; return ((n ^ (n >> 16)) & 0xffff) / 65535.f; }
static float noise(float x, float y) {
  int i = floor(x), j = floor(y); float u = x - i, v = y - j; u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v);
  return (h2(i, j) * (1 - u) + h2(i + 1, j) * u) * (1 - v) + (h2(i, j + 1) * (1 - u) + h2(i + 1, j + 1) * u) * v;
}
template <class F> static void each(float x0, float y0, float x1, float y1, F f) {
  for (int y = max(0, (int)(y0 * S)); y < min(H * S, (int)(y1 * S) + 1); y++)
    for (int x = max(0, (int)(x0 * S)); x < min(W * S, (int)(x1 * S) + 1); x++) f(cv[y * W * S + x], (x + .5f) / S, (y + .5f) / S);
}
// One rounded fold of rock: ink edge, bright mineral rim, dark hollow, brushed strokes.
static void fold(int m, float cx, float top, float hw, float base, float pw, int seed) {
  each(cx - hw, top - 4, cx + hw, base, [&](Px& p, float x, float y) {
    float u = (x - cx) / hw, a = fabs(u); if (a >= 1) return;
    float wob = (noise(x * .35f + seed, seed) - .5f) * 3.f, yt = top + wob + (base - top) * pow(a, pw);
    if (y < yt) return;
    float slope = (base - top) / hw * pw * pow(a, pw - 1), e = (y - yt) / sqrt(1 + slope * slope);
    float s = .20f + .74f * exp(-e / (4.f + hw * .20f));
    s += (noise(x * 1.1f + seed * 7, y * .16f) - .5f) * .26f * min(1.f, e / 3);
    s -= .13f * exp(-pow((fmod(e, 6.5f) - 3.2f) / .7f, 2)) * (e < 20 ? 1 : 0);
    s -= .10f * max(0.f, u);                       // light from the left
    if (e < .8f) s = .04f;                         // ink outline
    p.m = m; p.s = min(1.f, max(0.f, s));
  });
}
static void peak(int m, float cx, float top, float hw, float base, int n) {
  fold(m, cx, top, hw, base, 1.9f, m * 31 + 5);
  struct L { float x, t, w; }; vector<L> v;
  for (int i = 0; i < n; i++) {
    float t = (i + .8f) / n, y = top + 13 + (base - top - 22) * t, half = hw * pow((y - top) / (base - top), 1 / 1.9f);
    float side = (i % 3 == 0) ? 0 : (i % 3 == 1 ? -1 : 1);
    float w = rnd(.30f, .44f) * hw * (.55f + .55f * t);
    v.push_back({cx + side * max(0.f, half - w * .92f) * rnd(.55f, .95f) + (side ? 0 : rnd(-.2f, .2f) * hw), y, w});
  }
  sort(v.begin(), v.end(), [](const L& a, const L& b) { return a.t < b.t; });
  int k = 0; for (auto& l : v) fold(m, l.x, l.t, l.w, min(base, l.t + l.w * 2.6f + 16), 2.3f, m * 100 + k++);
}
static void limb(float ax, float ay, float bx, float by, float cx, float cy, float r0, float r1) {
  for (int i = 0; i <= 160; i++) {
    float t = i / 160.f, x = (1 - t) * (1 - t) * ax + 2 * t * (1 - t) * bx + t * t * cx, y = (1 - t) * (1 - t) * ay + 2 * t * (1 - t) * by + t * t * cy, r = r0 + (r1 - r0) * t;
    each(x - r, y - r, x + r, y + r, [&](Px& p, float px, float py) {
      float dx = (px - x) / r, dy = (py - y) / r, d = dx * dx + dy * dy; if (d > 1) return;
      float s = .62f - .42f * dx + .3f * (noise(px * .8f, py * .5f) - .5f);
      s -= .22f * (noise(px * 1.6f, py * .9f) > .62f); if (d > .80f) s = .05f;
      p.m = 5; p.s = min(1.f, max(0.f, s));
    });
  }
}
// A pine pad is a heap of small needle fans.
static void pad(float cx, float cy, float rx, float ry) {
  struct F { float x, y, r; }; vector<F> v;
  for (int i = 0; i < rx * ry * .24f; i++) { float a = rnd(0, 6.283f), q = sqrt(rnd(0, 1)); v.push_back({cx + cos(a) * q * rx, cy + sin(a) * q * ry, rnd(4.2f, 5.8f)}); }
  sort(v.begin(), v.end(), [](const F& a, const F& b) { return a.y < b.y; });
  for (auto& f : v) each(f.x - f.r, f.y - f.r, f.x + f.r, f.y + 1, [&](Px& p, float x, float y) {
    float dx = x - f.x, dy = y - f.y, d = sqrt(dx * dx + dy * dy) / f.r, an = atan2(-dy, dx);
    if (d > .86f + .14f * cos(an * 14) || an < -.15f) return;
    float s = .16f + .5f * d + .24f * cos(an * 14) * d + .16f * (cy - f.y) / ry; if (d > .97f) s += .1f;
    p.m = 6; p.s = min(1.f, max(0.f, s));
  });
}
static const int BAY[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
static void put(FILE* f, const char* n, const vector<uint8_t>& v) {
  fprintf(f, "static const uint8_t %s[%zu] = {", n, v.size()); for (auto b : v) fprintf(f, "%d,", b); fprintf(f, "};\n");
}
int main(int, char** a) {
  peak(2, 160, 47, 50, 186, 15);
  peak(1, 101, 74, 36, 188, 12); peak(3, 219, 74, 36, 188, 12);
  peak(0, 48, 95, 40, 190, 11); peak(4, 272, 95, 40, 190, 11);
  for (int k = 0; k < 2; k++) {            // a red pine frames each side
    auto X = [&](float x) { return k ? 320 - x : x; };
    limb(X(2), 200, X(26), 160, X(10), 122, 5.f, 3.8f); limb(X(10), 122, X(0), 96, X(14), 66, 3.8f, 2.2f);
    limb(X(14), 142, X(28), 134, X(36), 126, 2.2f, 1.2f); limb(X(6), 104, X(20), 100, X(28), 94, 1.9f, 1.f);
    pad(X(36), 125, 14, 5); pad(X(27), 94, 15, 5.5f); pad(X(4), 113, 11, 4.5f); pad(X(12), 67, 20, 7); pad(X(4), 84, 11, 4.5f);
    fold(k ? 4 : 0, X(8), 168, 26, 200, 2.2f, 900 + k); fold(k ? 4 : 0, X(34), 178, 18, 200, 2.2f, 910 + k);
  }
  vector<uint8_t> px, al;
  for (int y = Y0; y < Y1; y++) for (int x = 0; x < W; x++) {
    int n[8] = {}, tot = 0; float s[8] = {};
    for (int j = 0; j < S; j++) for (int i = 0; i < S; i++) { auto& p = cv[(y * S + j) * W * S + x * S + i]; if (p.m >= 0) { n[p.m]++; s[p.m] += p.s; tot++; } }
    int m = max_element(n, n + 8) - n; float v = tot ? s[m] / n[m] : 0;
    int q = min(31, max(0, (int)(v * 31 + (BAY[y & 3][x & 3] + .5f) / 16)));
    px.push_back(m << 5 | q); int A = min(15, tot * 15 / 16 + (tot == 16 ? 0 : 0)); if (x & 1) al.back() |= A; else al.push_back(A << 4);
  }
  // One wave crest, 64 x 30, tiles sideways: ringed scallop with a curling foam edge.
  vector<uint8_t> ws, wa;
  for (int y = 0; y < 30; y++) for (int x = 0; x < 64; x++) {
    float s = 0; int c = 0;
    for (int j = 0; j < S; j++) for (int i = 0; i < S; i++) {
      float X = x + (i + .5f) / S - 32, Y = 30 - (y + (j + .5f) / S), d = sqrt(X * X / (31.f * 31) + Y * Y / (26.f * 26)), an = atan2(Y, X);
      float edge = .955f + .045f * fabs(sin(an * 9)); if (d > edge) continue; c++;
      float q = .10f + .30f * d, ring = fmod(d * 5.2f, 1.f);
      q += .30f * exp(-pow((ring - .5f) / .13f, 2)) * d;
      if (d > .87f) q = .80f + .2f * fabs(sin(an * 9)); if (d > .84f && d < .87f) q = .02f; if (d > edge - .012f) q = .35f;
      s += q;
    }
    ws.push_back(c ? min(31, max(0, (int)(s / c * 31 + (BAY[y & 3][x & 3] + .5f) / 16))) : 0); wa.push_back(c * 255 / 16);
  }
  FILE* f = fopen(a[1], "w");
  fprintf(f, "// Generated by tools/paint.cpp. Original artwork.\n#pragma once\n#include <cstdint>\n#define ART_Y0 %d\n#define ART_Y1 %d\n", Y0, Y1);
  put(f, "ART_PX", px); put(f, "ART_A", al); put(f, "WAVE_S", ws); put(f, "WAVE_A", wa); fclose(f);
  printf("art %zu bytes\n", px.size() + al.size() + ws.size() + wa.size());
}
