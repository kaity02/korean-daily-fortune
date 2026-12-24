#ifdef __GNUC__
#pragma GCC optimize("O3")
#endif
#include "scene.h"
#include <cmath>
#include "art.h"
#include "config.h"
struct C { float r, g, b; };
static C hex(uint32_t v) { return {(float)(v >> 16), (float)(v >> 8 & 255), (float)(v & 255)}; }
static C mix(C a, C b, float t) { return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t}; }
static float ss(float a, float b, float x) { x = (x - a) / (b - a); x = x < 0 ? 0 : x > 1 ? 1 : x; return x * x * (3 - 2 * x); }
static uint8_t u8(float v) { return v < 0 ? 0 : v > 255 ? 255 : (uint8_t)v; }

static const uint32_t MAT[8][2] = {   // mineral pigments: shadow, light. Peaks run 목 화 토 금 수
  {0x0C3B38, 0x74C4A2}, {0x4A1F2C, 0xDE8A74}, {0x40371F, 0xE2BE7A}, {0x2F4550, 0xCBD8D4}, {0x12264A, 0x5F8CC2},
  {0x2E0F10, 0xB4573C}, {0x06231F, 0x5AA465}, {0x6E9CAD, 0xFFFFFF}};
struct Light { uint32_t top, hor, mist; C lit; };
static const Light NIGHT = {0x0A0E26, 0x2A3560, 0x46568C, {.40f, .47f, .74f}}, DAWN = {0x54598C, 0xF9B892, 0xF6CDBC, {.98f, .82f, .80f}},
                   DAY = {0x86AEB4, 0xF1E4C2, 0xF3EBD6, {1, 1, .98f}}, DUSK = {0x3C2B5C, 0xF27F4C, 0xE49C82, {.98f, .68f, .58f}};
static SceneState st;
static C skyTop, skyHor, mistC, lit; static float sunA, moonA, starA;
static uint8_t lut[256][3], base[256][3], sea[32][3], sky[240][3], mr, mg, mb;
static uint8_t mA[320], mB[320], rA[240], rB[240];
static int shift[8], bob[8]; static uint32_t now; static int clipA = 0, clipB = 320;
void sceneClip(int x0, int x1) { clipA = x0; clipB = x1; }
struct P { float x, y; uint8_t a, r, g, b, big; }; static P part[34];
static const int SX = 252, MX = 68, DY = 40, DR = 15;
static float cosE;

void sceneSet(const SceneState& s) {
  st = s;
  const float D = 0.0174532925f, lat = LATITUDE * D;
  float alt = asinf(sinf(lat) * sinf(s.decl * D) + cosf(lat) * cosf(s.decl * D) * cosf((s.hour - 12) * 15 * D)) / D;
  const Light& tw = s.hour < 12 ? DAWN : DUSK;
  float a = ss(-13, 0, alt), b = ss(2, 20, alt);
  auto pick = [&](uint32_t n, uint32_t t, uint32_t d) { return mix(mix(hex(n), hex(t), a), hex(d), b); };
  skyTop = pick(NIGHT.top, tw.top, DAY.top); skyHor = pick(NIGHT.hor, tw.hor, DAY.hor); mistC = pick(NIGHT.mist, tw.mist, DAY.mist);
  lit = mix(mix(NIGHT.lit, tw.lit, a), DAY.lit, b);
  sunA = ss(-9, 0, alt); moonA = 1 - .42f * b; starA = 1 - ss(-14, -4, alt);
  cosE = cosf(s.elong * D);
  mr = u8(mistC.r); mg = u8(mistC.g); mb = u8(mistC.b);
  for (int i = 0; i < 256; i++) {
    C c = mix(hex(MAT[i >> 5][0]), hex(MAT[i >> 5][1]), (i & 31) / 31.f);
    base[i][0] = lut[i][0] = u8(c.r * lit.r); base[i][1] = lut[i][1] = u8(c.g * lit.g); base[i][2] = lut[i][2] = u8(c.b * lit.b);
  }
  for (int i = 0; i < 32; i++) {
    float t = i / 31.f; C c = t < .55f ? mix(hex(0x0A2F3E), hex(0x3F9A9C), t / .55f) : mix(hex(0x3F9A9C), hex(0xFFF8E8), (t - .55f) / .45f);
    sea[i][0] = u8(c.r * lit.r); sea[i][1] = u8(c.g * lit.g); sea[i][2] = u8(c.b * lit.b);
  }
  float k = s.level == 0 ? 1.f : s.level == 1 ? .74f : .5f;
  for (int y = 0; y < 240; y++) {
    C c = mix(skyTop, skyHor, powf(y < 170 ? y / 170.f : 1.f, 1.25f)); sky[y][0] = u8(c.r); sky[y][1] = u8(c.g); sky[y][2] = u8(c.b);
    rA[y] = u8(255 * k * expf(-powf((y - 163) / 17.f, 2))); rB[y] = u8(170 * k * expf(-powf((y - 117) / 10.f, 2)));
  }
}
void sceneFrame(uint32_t ms) {
  now = ms; float t = ms * .001f;
  for (int x = 0; x < 320; x++) {
    float a = .62f + .22f * sinf(x * .021f + t * .11f) + .16f * sinf(x * .047f - t * .17f), b = .30f + .42f * sinf(x * .017f - t * .09f) + .28f * sinf(x * .039f + t * .13f);
    mA[x] = u8(a * 255); mB[x] = u8(b * 255);
  }
  for (int k = 0; k < 8; k++) { shift[k] = (int)(k * 32 + 640 + 9 * sinf(t * (.42f + .03f * k) + k * 1.3f)); bob[k] = (int)lroundf(2.2f * sinf(t * .8f + k * .9f)); }
  float glow = .5f + .5f * sinf(t * 1.05f);              // today's element breathes, about six seconds
  C g = mix(hex(MAT[st.el][1]), hex(0xFFE6A0), .55f);
  for (int i = 0; i < 32; i++) {
    int j = st.el << 5 | i; float q = (.16f + .34f * glow) * (i / 31.f);
    lut[j][0] = u8(base[j][0] + (g.r - base[j][0]) * q); lut[j][1] = u8(base[j][1] + (g.g - base[j][1]) * q); lut[j][2] = u8(base[j][2] + (g.b - base[j][2]) * q);
  }
  int season = st.month == 12 || st.month <= 2 ? 0 : st.month <= 5 ? 1 : st.month <= 8 ? 2 : 3;
  static const uint32_t PC[4] = {0xFFFFFF, 0xFFC2D2, 0xFFE27A, 0xE8843C};
  int n = season == 0 ? 34 : season == 2 ? 16 : 20; float night = 1 - .75f * sunA;
  C pc = hex(PC[season]); if (season != 2) pc = {pc.r * (.45f + .55f * lit.r), pc.g * (.45f + .55f * lit.g), pc.b * (.45f + .55f * lit.b)};
  for (int i = 0; i < 34; i++) {
    P& p = part[i]; if (i >= n) { p.a = 0; continue; }
    float s1 = fmodf(i * 97.31f, 1.f * 320), s2 = fmodf(i * 57.17f, 240), v = 7 + i % 5 * 2.2f;
    if (season == 2) { p.x = s1 + 14 * sinf(t * .31f + i); p.y = 112 + fmodf(s2, 74) + 8 * sinf(t * .43f + i * 2); float f = sinf(t * 1.1f + i * 1.7f); p.a = u8(235 * night * (f > 0 ? f : 0)); }
    else { p.x = fmodf(s1 + 11 * sinf(t * .5f + i) + (season ? t * 5 : 0) + 640, 320); p.y = fmodf(s2 + t * v, 240); p.a = i % 3 ? 150 : 225; }
    p.big = i % 3 == 0 || season == 1 || season == 3; p.r = u8(pc.r); p.g = u8(pc.g); p.b = u8(pc.b);
  }
}
static inline int bl(int a, int b, int t) { return a + ((b - a) * t >> 8); }
void sceneBand(uint16_t* out, int y0, int rows) {
  static const uint8_t BAY[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
  static const uint8_t SR = 22, SG = 9, SB = 22;           // wine-dark ground for the words
  int sunI = (int)(sunA * 256), moonI = (int)(moonA * 256);
  float litMoon = (1 - cosE) * .5f; int mGlow = (int)(120 * litMoon * (1 - .8f * sunA)), sGlow = (int)(120 * sunA);
  for (int r0 = 0; r0 < rows; r0++) {
    int y = y0 + r0, dy = y - DY; uint16_t* o = out + r0 * 320;
    bool art = y >= ART_Y0 && y < ART_Y1; const uint8_t* px = art ? ART_PX + (y - ART_Y0) * 320 : nullptr; const uint8_t* al = art ? ART_A + (y - ART_Y0) * 160 : nullptr;
    int scrim = y < 172 ? 0 : y > 206 ? 190 : (y - 172) * 190 / 34;
    for (int x = clipA; x < clipB; x++) {
      int r = sky[y][0], g = sky[y][1], b = sky[y][2];
      int A = art ? (x & 1 ? al[x >> 1] & 15 : al[x >> 1] >> 4) : 0;
      bool hid = false;
      if (y > 175) for (int k = 6; k >= 0; k--) { int wy = y - (162 + k * 13 + bob[k]); if (wy < 0) continue; if (wy < 30) hid = WAVE_A[wy * 64 + ((x + shift[k]) & 63)] > 249; break; }
      if (hid) A = 0;
      if (A < 15 && y < 176) {
        if (starA > .05f && y < 110) { uint32_t h = (x * 73856093u) ^ (y * 19349663u); h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16;
          if (h % 1500 == 0) { int tw = (int)(starA * (110 + 70 * sinf(now * .0013f + (h >> 12 & 63)))); r = bl(r, 255, tw); g = bl(g, 244, tw); b = bl(b, 220, tw); } }
        int dx = x - SX, d2 = dx * dx + dy * dy;
        if (sGlow > 0 && d2 < 5184) { int k = 256 - d2 * 256 / 5184; k = k * k >> 8; k = k * sGlow >> 8; r = bl(r, 255, k); g = bl(g, 176, k); b = bl(b, 112, k); }
        if (sunI > 0 && d2 < 290) { float d = DR + .5f - sqrtf((float)d2); if (d > 0) { int k = (int)((d > 1 ? 1 : d) * sunI); r = bl(r, 226, k); g = bl(g, 62 + (dy < 0 ? -dy * 2 : 0), k); b = bl(b, 42, k); } }
        dx = x - MX; d2 = dx * dx + dy * dy;
        if (mGlow > 0 && d2 < 5184) { int k = 256 - d2 * 256 / 5184; k = k * k >> 8; k = k * mGlow >> 8; r = bl(r, 214, k); g = bl(g, 224, k); b = bl(b, 255, k); }
        if (d2 < 290) { float d = DR + .5f - sqrtf((float)d2); if (d > 0) {
          float e = d > 1 ? 1 : d, h = (float)(DR * DR - dy * dy), xt = cosE * sqrtf(h > 0 ? h : 0);
          float l = st.elong < 180 ? dx - xt : -xt - dx; l = l * .5f + .5f; l = l < 0 ? 0 : l > 1 ? 1 : l;
          int k = (int)(e * moonI * (.13f + .87f * l)), sh = (dx + 5) * (dx + 5) + (dy + 3) * (dy + 3) < 22 || (dx - 5) * (dx - 5) + (dy - 4) * (dy - 4) < 13 ? 16 : 0;
          r = bl(r, 255 - sh, k); g = bl(g, 247 - sh, k); b = bl(b, 224 - sh, k); } }
      }
      if (A) { int i = px[x];
        int k = A * 17 + (A >> 3); r = bl(r, lut[i][0], k); g = bl(g, lut[i][1], k); b = bl(b, lut[i][2], k); }
      if (!hid && y > 88 && y < 179) { int m = (rA[y] * mA[x] + rB[y] * mB[x]) >> 8; if (m > 255) m = 255; if (m > 2) { r = bl(r, mr, m); g = bl(g, mg, m); b = bl(b, mb, m); } }
      if (y > 178) { r = sea[4][0]; g = sea[4][1]; b = sea[4][2]; }   // deep water behind the crests
      if (y > 156) for (int k = 6; k >= 0; k--) {           // nearest crest first; stop when it is solid
        int wy = y - (162 + k * 13 + bob[k]); if (wy < 0) continue; if (wy > 29) break;
        int i = wy * 64 + ((x + shift[k]) & 63), a = WAVE_A[i]; if (!a) continue;
        const uint8_t* c = sea[WAVE_S[i]]; int far = (6 - k) * 9;
        if (a < 250 && k > 0) { int wz = wy + 13 + bob[k] - bob[k - 1], j; if (wz >= 0 && wz < 30) { j = wz * 64 + ((x + shift[k - 1]) & 63); if (WAVE_A[j]) { const uint8_t* q = sea[WAVE_S[j]]; r = q[0]; g = q[1]; b = q[2]; } } }
        int cr = bl(c[0], mr, far), cg = bl(c[1], mg, far), cb = bl(c[2], mb, far);
        r = bl(r, cr, a + 1); g = bl(g, cg, a + 1); b = bl(b, cb, a + 1); break;
      }
      if (scrim) { r = bl(r, SR, scrim); g = bl(g, SG, scrim); b = bl(b, SB, scrim); }
      int d = BAY[y & 3][x & 3]; r += d >> 1; g += d >> 2; b += d >> 1; if (r > 255) r = 255; if (g > 255) g = 255; if (b > 255) b = 255;
      uint16_t v = (r >> 3) << 11 | (g >> 2) << 5 | b >> 3; o[x] = v << 8 | v >> 8;
    }
  }
  for (auto& p : part) if (p.a) { int n = p.big ? 2 : 1;
    for (int j = 0; j < n; j++) for (int i = 0; i < n; i++) { int x = (int)p.x + i, y = (int)p.y + j - y0; if (x < clipA || x >= clipB || y < 0 || y >= rows || y + y0 > 186) continue;
      uint16_t& w = out[y * 320 + x]; uint16_t v = w << 8 | w >> 8; int a = i & j ? p.a / 2 : p.a;
      int r = bl(v >> 8 & 0xF8, p.r, a), g = bl(v >> 3 & 0xFC, p.g, a), b = bl(v << 3 & 0xF8, p.b, a); v = (r >> 3) << 11 | (g >> 2) << 5 | b >> 3; w = v << 8 | v >> 8; } }
}
