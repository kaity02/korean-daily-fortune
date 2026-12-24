// Preview on a computer: checks that every sentence fits and draws the real screens.  sim OUTDIR YYYY MM DD
#include <LovyanGFX.hpp>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include "../src/ui.h"
#include "../src/theme.h"
#include "../src/text.h"
static void save(lgfx::LGFX_Sprite& s, const std::string& p) {
  FILE* f = fopen(p.c_str(), "wb"); fprintf(f, "P6 320 240 255\n");
  for (int y = 0; y < 240; y++) for (int x = 0; x < 320; x++) { auto c = s.readPixelRGB(x, y); uint8_t b[3] = {c.r, c.g, c.b}; fwrite(b, 1, 3, f); }
  fclose(f);
}
int main(int c, char** a) {
  if (!uiBegin()) { puts("fonts failed"); return 2; }
  const char* w = ""; int bad = uiWorstFit(&w); printf("sentences that do not fit: %d\n", bad);
  lgfx::LGFX_Sprite s; s.setColorDepth(16); s.createSprite(320, 240);
  std::string dir = a[1]; long n = daysFrom(atoi(a[2]), atoi(a[3]), atoi(a[4]));
  Fortune f; View v; v.r = f.read(n); v.o = outlook(n); v.morning = true;
  {                                      // painting in strips must match painting whole pages
    lgfx::LGFX_Sprite t; t.setColorDepth(16); t.createSprite(320, 240); int diff = 0;
    sceneSet({9, v.r.day.decl, v.r.day.elong, v.r.day.m, v.r.el, v.r.day.level}); sceneFrame(5000);
    for (int p = 0; p < PAGE_COUNT; p++) { uiPage(s, 0, (Page)p, v); t.fillScreen(0);
      for (int x = 0, w; x < 320; x += w) { w = 1 + (x * 7 + p) % 37; if (x + w > 320) w = 320 - x; sceneClip(x, x + w); t.setClipRect(x, 0, w, 240); uiPage(t, 0, (Page)p, v); }
      t.clearClipRect(); sceneClip(0, 320);
      for (int y = 0; y < 240; y++) for (int x = 0; x < 320; x++) diff += s.readPixel(x, y) != t.readPixel(x, y); }
    printf("%s strips: %d different pixels\n", diff ? "FAIL" : "ok  ", diff);
  }
  if (c > 5 && std::string(a[5]) == "luck") {  // OUT Y M D luck: the money and relationship art, a year of choices, sample days
    decorPaper(s, 0); for (int k = 0; k < 10; k++) { decorArt(s, 0, (Orn)(O_COINS + k), (k % 2) * 160 + 24, (k % 4) / 2 * 118 + 12); if (k % 4 == 3 || k == 9) { save(s, dir + "/luck" + std::to_string(k / 4) + ".ppm"); decorPaper(s, 0); } }
    int use[2][40] = {}, same[2] = {}, last[2] = {-1, -1}, none[2] = {}; const int w[2] = {3, 2};
    for (int i = 0; i < 365; i++) { Reading r = f.read(n + i); const char *m[2] = {r.money, r.moneyTip}, *l[2] = {r.love, r.loveTip};
      int k[2] = {themeOf(MONEY_THEMES, m, w, 2, n + i, (Orn)39), themeOf(LOVE_THEMES, l, w, 2, n + i, (Orn)39)};
      for (int q = 0; q < 2; q++) { use[q][k[q]]++; same[q] += k[q] == last[q]; last[q] = k[q]; none[q] += k[q] == 39; } }
    for (int q = 0; q < 2; q++) { printf(q ? "relationships:" : "money:"); for (int i = 0; i < 40; i++) if (use[q][i]) printf(" %d=%d", i, use[q][i]); printf("  same as day before %d, no match %d\n", same[q], none[q]); }
    for (int i = 0; i < 12; i++) { v.r = f.read(n + i * 5); v.o = outlook(n + i * 5); uiPage(s, 0, i % 2 ? PAGE_LOVE : PAGE_MONEY, v); save(s, dir + "/day" + std::to_string(i) + ".ppm"); }
    return 0;
  }
  if (c > 5 && std::string(a[5]) == "letters") {   // every page for a year, for all ten day stems: no letter may be missing
    extern int uiMissing; lgfx::LGFX_Sprite q; q.setColorDepth(16); q.createSprite(320, 8);
    for (int k = 0; k < 20; k++) { setBirth({1950 + k * 3, 1 + k % 12, 1 + k, 12, 0, true, 9, k % 4 < 2}); Fortune g;
      for (int i = 0; i < 365; i++) { v.r = g.read(n + i); if (i % 5 == 0) v.o = outlook(n + i); for (int p = 1; p < PAGE_COUNT; p++) uiPage(q, 1000, (Page)p, v); } }
    uiSetup(q, 1000, "Fortune-Setup", "abcd2345"); printf("%s letters: %d missing\n", uiMissing ? "FAIL" : "ok  ", uiMissing); return uiMissing != 0;
  }
  if (c > 5 && std::string(a[5]) == "art") {   // OUT Y M D art: every painting, then a year of choices
    decorPaper(s, 0); for (int k = 0; k < 9; k++) { int x = (k % 3) * 106 - 2, y = (k / 3) * 80 - 3; decorArt(s, 0, (Orn)(O_MAGPIE + k), x, y); } save(s, dir + "/art.ppm");
    int use[16] = {}, same = 0, last = -1, none = 0; const int w[3] = {3, 4, 2};
    for (int i = 0; i < 365; i++) { Reading r = f.read(n + i); const char* t[3] = {r.head, r.main, r.advice}; int k = themeOf(THEMES, t, w, 3, n + i, O_CRANE); use[k]++; same += k == last; last = k;
      bool hit = false; for (auto& T : THEMES) for (auto q : T.words) if (q) for (auto z : t) hit |= strstr(z, q) != nullptr; none += !hit; }
    for (auto& T : THEMES) printf("painting %d: %d days\n", T.art, use[T.art]);
    printf("same as the day before: %d, no matching word: %d\n", same, none);
    for (int i = 0; i < 12; i++) { v.r = f.read(n + i * 31 + i); v.o = outlook(n + i * 31 + i); uiPage(s, 0, i % 2 ? PAGE_MONTH : PAGE_TODAY, v); save(s, dir + "/day" + std::to_string(i) + ".ppm"); }
    return 0;
  }
  if (c > 5) {                           // scene mode: OUT Y M D scene HOUR [frames]
    int frames = c > 7 ? atoi(a[7]) : 1; float h = atof(a[6]); v.morning = h >= 6 && h < 11;
    sceneSet({h, v.r.day.decl, v.r.day.elong, v.r.day.m, v.r.el, v.r.day.level});
    for (int i = 0; i < frames; i++) { sceneFrame(20000 + i * 80); uiScene(s, 0, v); save(s, dir + "/scene" + (frames > 1 ? std::to_string(1000 + i) : "") + ".ppm"); }
    return 0;
  }
  for (int p = 1; p < PAGE_COUNT; p++) { uiPage(s, 0, (Page)p, v); save(s, dir + "/" + std::to_string(p) + ".ppm"); }
  uiSetup(s, 0, "Fortune-Setup", "abcd2345"); save(s, dir + "/setup.ppm");
  return bad ? 1 : 0;
}
