#include "ui.h"
#include <cstdio>
#include <cstring>
#include "decor.h"
#include "fonts.h"
#include "theme.h"
#include "text.h"
#include "luck_text.h"

void scenePaint(uint16_t* out, int y0, int rows);   // main.cpp: sceneBand on both cores
static lgfx::VLWfont f16, f18, f26;
static lgfx::PointerWrapper w16, w18, w26;
// Warm wine and gold.
static const uint32_t BG = 0x2A0F1Bu, PANEL = 0x3D1A29u, CREAM = 0xFFF2DDu, SOFT = 0xD9B3A6u, GOLD = 0xFFC24Bu,
                      CORAL = 0xFF7F66u, DIM = 0x6A3A48u,
                      INKC = 0x2B1B1Au, INK2 = 0x7A5E4Eu, SEAL = 0xB8322Au;

bool uiBegin() {
  w16.set(font16, sizeof font16); w18.set(font18, sizeof font18); w26.set(font26, sizeof font26);
  return f16.loadFont(&w16) && f18.loadFont(&w18) && f26.loadFont(&w26);
}
typedef lgfx::LGFX_Sprite G;
#ifdef SIM
int uiMissing = 0;
#endif
static int text(G& g, const lgfx::IFont* f, uint32_t c, int x, int y, const char* s, textdatum_t d = top_left) {
  g.setFont(f); g.setTextColor(c); g.setTextDatum(d);
#ifdef SIM
  for (const uint8_t* q = (const uint8_t*)s; *q;) {
    uint16_t k = *q < 0x80 ? *q : *q < 0xE0 ? (q[0] & 31) << 6 | (q[1] & 63) : (q[0] & 15) << 12 | (q[1] & 63) << 6 | (q[2] & 63), at;
    q += *q < 0x80 ? 1 : *q < 0xE0 ? 2 : 3;
    if (k > 32 && !((const lgfx::VLWfont*)f)->getUnicodeIndex(k, &at)) { uiMissing++; printf("missing letter in: %s\n", s); }
  }
#endif
  return g.drawString(s, x, y);
}
// Wraps at spaces, as Korean reads best. Returns the number of lines; draws when `draw` is set.
static int para(G& g, const lgfx::IFont* f, uint32_t c, int x, int y, int w, int lh, const char* s, bool draw = true) {
  g.setFont(f);
  char line[200] = "", cand[200];
  int n = 0;
  while (*s) {
    const char* e = strchr(s, ' ');
    int len = e ? (int)(e - s) : (int)strlen(s);
    snprintf(cand, sizeof cand, "%s%s%.*s", line, *line ? " " : "", len, s);
    if (*line && g.textWidth(cand) > w) {
      if (draw) text(g, f, c, x, y + n * lh, line);
      n++;
      snprintf(line, sizeof line, "%.*s", len, s);
    } else strcpy(line, cand);
    s += len; while (*s == ' ') s++;
  }
  if (*line) { if (draw) text(g, f, c, x, y + n * lh, line); n++; }
  return n;
}
static void dots(G& g, int y0, Page p, uint32_t on, uint32_t off) {
  for (int i = 0; i < PAGE_COUNT; i++) g.fillSmoothCircle(160 + (i - PAGE_COUNT / 2) * 12, 233 - y0, i == p ? 3 : 1, i == p ? on : off);
}

static const uint32_t SW[5][5] = {{0x2E9E5Bu,0xA6D854u,0x1FA8A0u,0x8A8F3Cu,0x98E5C4u},{0xE5383Bu,0xFF9EBBu,0xFF8C32u,0xB5316Fu,0xFF7F66u},
  {0xFFD93Bu,0xE8D5B0u,0x9A6238u,0xE0A82Eu,0xFFC9A3u},{0xFFFFFFu,0xC4CAD0u,0xFFF8E1u,0xD9B44Au,0xDDDDDDu},{0x2B4C9Bu,0x111111u,0x2F7BEAu,0x86CCF7u,0x8E5BD0u}};

// The paintings for today, this month and the two years, chosen from their words once a day.
struct Pictures { long n = -1; Orn today, money, love, month, year[2]; };
static const Pictures& pictures(const View& v) {
  static Pictures p;
  if (p.n == v.r.day.n) return p;
  const char* t[3] = {v.r.head, v.r.main, v.r.advice}; const int w[3] = {3, 4, 2}, one[1] = {1};
  p.today = themeOf(THEMES, t, w, 3, v.r.day.n, O_CRANE);
  const char *m[2] = {v.r.money, v.r.moneyTip}, *l[2] = {v.r.love, v.r.loveTip}; const int w2[2] = {3, 2};
  p.money = themeOf(MONEY_THEMES, m, w2, 2, v.r.day.n, O_COINS);
  p.love = themeOf(LOVE_THEMES, l, w2, 2, v.r.day.n, O_KNOT);
  p.month = themeOf(THEMES, &v.o.monthText, one, 1, v.o.monthMid.m, O_CRANE);
  for (int k = 0; k < 2; k++) p.year[k] = themeOf(THEMES, &v.o.year[k].text, one, 1, v.o.year[k].y, O_CRANE);
  p.n = v.r.day.n;
  return p;
}
// The moon's sign tonight, drawn as stars: x, y pairs, then a new line at each -1.
static const int8_t STARS[12][26] = {
  {-40,14, -8,-8, 22,-10, 36,0, -1}, {-48,-26, -14,-4, 0,6, 14,-6, 44,-32, -1, 0,6, 6,20, 30,34, -1}, {-38,-30, -30,2, -34,32, -1, 6,-34, 12,-2, 34,28, -1, -30,2, 12,-2, -1},
  {-32,30, -4,4, 0,-34, -1, -4,4, 34,24, -1}, {44,20, 8,18, -34,24, -20,-2, 8,18, -1, -20,-2, -16,-20, 0,-32, 14,-26, -1}, {-46,20, -18,6, 4,-4, 30,-22, -1, 4,-4, 12,24, 38,34, -1, -18,6, -12,-26, -1},
  {-30,32, -24,-6, 4,-32, 32,-4, 26,24, -1, -24,-6, 32,-4, -1}, {-38,-34, -24,-14, -10,4, -4,26, 16,36, 36,26, 34,10, -1, -24,-14, -40,-10, -1}, {-38,10, -14,16, 8,20, 28,0, 6,-14, -14,16, -1, 8,20, 6,-14, 12,-34, -1},
  {-42,-18, -10,-8, 40,-24, 14,24, -6,32, -42,-18, -1}, {-44,-18, -22,-24, -4,-10, 14,-18, 28,2, 14,24, -1, -4,-10, -10,18, -1}, {-44,-30, -26,-8, -4,28, 20,14, 46,8, -1, 46,8, 36,-6, 22,0, 20,14, -1}};
static void constellation(G& g, int y0, int sign, int cx, int cy) {
  const int8_t* s = STARS[sign]; int px = 0, py = 0; bool pen = false;
  for (int i = 0; i < 26; ) {
    if (s[i] == -1) { pen = false; i++; if (i >= 26 || (s[i] == 0 && s[i + 1] == 0)) break; continue; }
    int x = cx + s[i] * 3 / 2, y = cy + s[i + 1] * 3 / 2; i += 2;
    if (pen) g.drawLine(px, py - y0, x, y - y0, 0x3A4676u);
    px = x; py = y; pen = true; g.fillCircle(x, y - y0, 2, 0x55608Cu); g.fillCircle(x, y - y0, 1, 0xA89C86u);
  }
}
// A letter on hanji with the day's painting.
static void today(G& g, int y0, const View& v) {
  const Reading& r = v.r; const Day& d = r.day;
  char b[256];
  decorPaper(g, y0);
  Orn art = pictures(v).today;
  Tint t;
  if (art == O_PLUM) { t.month = d.m; decorArt(g, y0, art, 202, -8, t); }
  else if (art == O_CRANE) { decorDisc(g, y0, 270, 38, 26, 0xD23A2Au, .88f); decorArt(g, y0, art, 204, 6); }
  else decorArt(g, y0, art, 206, 1);
  snprintf(b, sizeof b, "%d월 %d일 %s요일", d.m, d.d, WDAY[d.wd]);
  text(g, &f16, INK2, 14, 10 - y0, b);
  text(g, &f26, SEAL, 13, 32 - y0, r.head);
  for (int i = 0; i < 5; i++) text(g, &f16, i < d.stars ? SEAL : 0xD8C4A4u, 14 + i * 18, 66 - y0, "★");
  snprintf(b, sizeof b, "%s %s", r.adviceFirst ? r.advice : r.main, r.adviceFirst ? r.main : r.advice);
  para(g, &f18, INKC, 14, 92 - y0, 296, 26, b);
  Tint p; p.red = SW[r.el][r.color];
  decorArt(g, y0, O_POUCH, 12, 194, p);
  text(g, &f16, INKC, 52, 206 - y0, COLORS[r.el][r.color]);
  snprintf(b, sizeof b, "숫자 %d", r.luckyNum);
  text(g, &f16, INKC, 186, 206 - y0, b, top_center);
  text(g, &f16, INKC, 306, 206 - y0, DIRS[r.el], top_right);
  dots(g, y0, PAGE_TODAY, SEAL, 0xBBA283u);
}
// 재물운: gold on lacquer. The day's money luck counted in old coins.
static void money(G& g, int y0, const View& v) {
  const Reading& r = v.r;
  char b[256];
  decorLacquer(g, y0);
  decorGlow(g, y0, 254, 50, 74, 0xFFC873u, .42f);
  decorArt(g, y0, pictures(v).money, 200, 9);
  text(g, &f26, GOLD, 15, 13 - y0, "재물운");
  for (int i = 0; i < 5; i++) {
    int x = 24 + i * 21, y = 53 - y0; bool on = i < r.moneyLv;
    g.fillSmoothCircle(x, y, 8, on ? 0xE8AE3Cu : 0x6A3A30u); g.drawCircle(x, y, 6, on ? 0x9A6418u : 0x4A221Eu); g.fillRect(x - 2, y - 2, 5, 5, on ? 0x5A2414u : 0x3A1614u);
  }
  text(g, &f16, 0xEBC79Au, 15, 68 - y0, MONEY_WORD[r.moneyLv - 1]);
  snprintf(b, sizeof b, "%s %s", r.money, r.moneyTip);
  para(g, &f18, CREAM, 15, 99 - y0, 292, 26, b);
  text(g, &f16, 0xEBC79Au, 15, 206 - y0, "좋은 시간");
  text(g, &f16, GOLD, 305, 206 - y0, HOURS[r.hour], top_right);
  dots(g, y0, PAGE_MONEY, GOLD, 0x8A5A48u);
}
// 인연운: on pieced silk. The day's closeness counted in red and blue pairs.
static void love(G& g, int y0, const View& v) {
  const Reading& r = v.r;
  char b[256];
  decorPatchwork(g, y0);
  decorArt(g, y0, pictures(v).love, 202, 5);
  text(g, &f26, 0xA82A4Au, 13, 10 - y0, "인연운");
  for (int i = 0; i < 5; i++) {
    int x = 22 + i * 22, y = 50 - y0; bool on = i < r.loveLv;
    g.fillSmoothCircle(x - 3, y, 6, on ? 0xC8384Au : 0xDFC2C0u); g.fillSmoothCircle(x + 4, y, 6, on ? 0x3A62A8u : 0xCFC6CEu);
    g.fillRect(x, y - 3, 2, 7, on ? 0x6E3A6Eu : 0xC2B0B8u);
  }
  text(g, &f16, 0x86505Au, 14, 66 - y0, LOVE_WORD[r.loveLv - 1]);
  snprintf(b, sizeof b, "%s %s", r.love, r.loveTip);
  para(g, &f18, INKC, 14, 97 - y0, 296, 26, b);
  snprintf(b, sizeof b, "%s, %s", ANIMALS[r.kin[0]], ANIMALS[r.kin[1]]);
  text(g, &f16, 0x86505Au, 14, 206 - y0, "잘 통하는 띠");
  text(g, &f16, 0xA82A4Au, 306, 206 - y0, b, top_right);
  dots(g, y0, PAGE_LOVE, 0xA82A4Au, 0xC9A3A6u);
}
// Gold on indigo, after the Joseon star chart: a seal, tonight's moon and a number.
static void detail(G& g, int y0, const View& v) {
  const Reading& r = v.r; const Day& d = r.day;
  char lab[3][72], b[16];
  decorSky(g, y0, 0x0C1330u, 0x1B2A55u);
  decorChart(g, y0);
  constellation(g, y0, d.moon, 232, 116);
  snprintf(lab[0], 72, "사주  %s%s일 %s", STEMS[d.stem], BRS[d.br], TEN_NAME[d.ten]);
  snprintf(lab[1], 72, "별자리  달이 %s", SIGNS[d.moon]);
  snprintf(lab[2], 72, "숫자  오늘은 %d", d.num);
  const char* t[3] = {r.saju, r.moon, r.num};
  for (int i = 0; i < 3; i++) {
    int y = 10 + i * 73;
    text(g, &f16, GOLD, 68, y - y0, lab[i]);
    para(g, &f18, CREAM, 68, y + 21 - y0, 244, 23, t[i]);
  }
  g.fillRoundRect(18, 13 - y0, 32, 50, 4, SEAL); g.drawRoundRect(20, 15 - y0, 28, 46, 3, 0xF3D9C4u);
  text(g, &f18, CREAM, 34, 18 - y0, STEMS[d.stem], top_center); text(g, &f18, CREAM, 34, 38 - y0, BRS[d.br], top_center);
  decorGlow(g, y0, 34, 110, 34, 0xB9C8FFu, .34f);
  decorDisc(g, y0, 34, 110, 17, 0xFFF6DEu, 1, d.elong);
  g.drawCircle(34, 183 - y0, 19, GOLD); g.drawCircle(34, 183 - y0, 22, 0x8A6A3Au);
  snprintf(b, sizeof b, "%d", d.num);
  text(g, &f26, GOLD, 34, 169 - y0, b, top_center);
  dots(g, y0, PAGE_DETAIL, GOLD, 0x5A6796u);
}
// Seven silk lanterns under the eaves. A better day hangs higher and burns brighter.
static void week(G& g, int y0, const View& v) {
  const Outlook& o = v.o;
  char b[96];
  static const uint32_t SKY[3][2] = {{0x1B2A55u, 0x5A3448u}, {0x103A4Au, 0x1C2C50u}, {0x14183Au, 0x3B2140u}};   // best days early: dawn; midweek: clear; weekend: dusk
  int part = o.best < 2 ? 0 : o.best < 5 ? 1 : 2;
  decorSky(g, y0, SKY[part][0], SKY[part][1]);
  for (int i = 0; i < 7; i++) {
    int x = 31 + i * 43, s = o.week[i].score, y = 14 + (100 - s) * 30 / 100;
    float k = (s - 25) / 75.f; if (k < 0) k = 0;
    if (i != o.careful) decorGlow(g, y0, x, y + 29, 38, 0xFFA24Eu, .16f + .5f * k * k + (i == o.best ? .16f : 0));
    g.drawFastVLine(x, 10 - y0, y - 9, 0x8A6A4Au);
    Tint t; t.light = i == o.careful ? .42f : .66f + .34f * k;
    decorArt(g, y0, O_LANTERN, x - 19, y, t);
    if (i == o.today) g.fillRoundRect(x - 16, 112 - y0, 32, 21, 6, CREAM);
    text(g, &f16, i == o.today ? 0x2A1430u : i == o.best ? GOLD : SOFT, x, 115 - y0, WDAY[o.week[i].wd], top_center);
  }
  for (int i = 0; i < 10; i++) decorArt(g, y0, O_EAVE, i * 32, -6);
  snprintf(b, sizeof b, "좋은 날 %s요일", WDAY[o.week[o.best].wd]);
  text(g, &f16, GOLD, 12, 139 - y0, b);
  snprintf(b, sizeof b, "쉬어 갈 날 %s요일", WDAY[o.week[o.careful].wd]);
  text(g, &f16, SOFT, 308, 139 - y0, b, top_right);
  para(g, &f18, CREAM, 12, 160 - y0, 300, 22, o.weekText);
  dots(g, y0, PAGE_WEEK, GOLD, 0x7A5A72u);
}
// The month's painting in a round paper window, or a white moon jar holding the season's branch.
static void month(G& g, int y0, const View& v) {
  const Outlook& o = v.o; const Day& m = o.monthMid;
  char b[96];
  decorSky(g, y0, 0x234A48u, 0x102625u);
  decorGlow(g, y0, 262, 92, 84, 0xD9EBDCu, .30f);
  Tint t; Orn art = pictures(v).month;
  if (art == O_PLUM) { t.month = m.m; decorArt(g, y0, O_JAR, 206, 2, t); }
  else {
    decorDisc(g, y0, 262, 84, 54, GOLD, 1); decorDisc(g, y0, 262, 84, 52, 0xF1E4C6u, 1);
    decorArt(g, y0, art, 206, art == O_CRANE ? 46 : 41);
  }
  snprintf(b, sizeof b, "%d월의 운세", m.m);
  text(g, &f26, GOLD, 13, 10 - y0, b);
  para(g, &f18, CREAM, 14, 44 - y0, 194, 24, o.monthText);
  snprintf(b, sizeof b, "이달의 숫자 %d", o.monthNo);
  text(g, &f16, 0x9FD3BCu, 14, 158 - y0, b);
  text(g, &f18, CREAM, 14, 179 - y0, o.monthNum);
  text(g, &f16, 0x9FD3BCu, 14, 210 - y0, "좋은 날");
  for (int k = 0; k < 3; k++) {
    snprintf(b, sizeof b, "%d일", o.good[k]);
    text(g, &f16, o.good[k] < v.r.day.d ? 0x4F7570u : GOLD, 112 + k * 56, 210 - y0, b, top_center);
  }
  dots(g, y0, PAGE_MONTH, GOLD, 0x4F7570u);
}
// This year and next, over ink-wash hills and a red sun.
static void future(G& g, int y0, const View& v) {
  const Outlook& o = v.o;
  char b[96];
  decorPaper(g, y0);
  static const uint32_t HILL[5] = {0x2C5A48u, 0x6A3A34u, 0x6A5230u, 0x4A4F58u, 0x24425Eu};   // wood, fire, earth, metal, water
  decorDisc(g, y0, 276, 132, 22, 0xD23A2Au, .88f);
  decorRidges(g, y0, HILL[o.year[1].stem / 2]);
  for (int k = 0; k < 2; k++) {
    int y = 18 + k * 102 - y0;
    const auto& Y = o.year[k];
    Tint t; t.half = true;
    decorArt(g, y0, pictures(v).year[k], 252, 2 + k * 104, t);
    snprintf(b, sizeof b, "%d %s%s년", Y.y, STEMS[Y.stem], BRS[Y.br]);
    int w = text(g, &f18, SEAL, 14, y, b);
    text(g, &f16, INK2, 24 + w, y + 3, YEAR_WORD[Y.num - 1]);
    para(g, &f18, INKC, 14, y + 29, 296, 25, Y.text);
  }
  dots(g, y0, PAGE_FUTURE, SEAL, 0xA08C74u);
}
// The next ten years: cranes, for long life, crossing the moon.
static void era(G& g, int y0, const View& v) {
  const auto& E = v.o.era[1];
  char b[96];
  static const uint32_t AIR[4] = {0x1B3560u, 0x1C4A48u, 0x123A4Cu, 0x4A2A3Au};   // winter, spring, summer, autumn
  int mo = v.r.day.m; decorSky(g, y0, AIR[mo == 12 || mo <= 2 ? 0 : mo <= 5 ? 1 : mo <= 8 ? 2 : 3], 0x0B1B30u);
  decorGlow(g, y0, 160, 58, 100, 0xFFD9A0u, .34f);
  decorDisc(g, y0, 160, 58, 44, 0xFFE9C2u, .96f);
  Tint c; c.alpha = 200; c.light = .82f;
  decorArt(g, y0, O_CLOUD, -22, 62, c); c.flip = true; decorArt(g, y0, O_CLOUD, 236, 74, c);
  decorArt(g, y0, O_CRANE, 100, 14);
  Tint f; f.light = .86f; decorArt(g, y0, O_CRANE, 6, -6, f); decorArt(g, y0, O_CRANE, 208, 26, f);
  c.flip = false; c.alpha = 230; decorArt(g, y0, O_CLOUD, 126, 84, c);
  snprintf(b, sizeof b, "%s%s 대운", STEMS[E.stem], BRS[E.br]);
  text(g, &f26, GOLD, 14, 124 - y0, b);
  snprintf(b, sizeof b, "%d년 %d월부터 10년", E.y, E.m);
  text(g, &f16, 0xA9C8D6u, 306, 133 - y0, b, top_right);
  para(g, &f18, CREAM, 14, 160 - y0, 296, 24, E.text);
  dots(g, y0, PAGE_ERA, GOLD, 0x4A6A80u);
}
void uiScene(G& g, int y0, const View& v) {
#ifdef SIM
  sceneBand((uint16_t*)g.getBuffer(), y0, g.height());
#else
  scenePaint((uint16_t*)g.getBuffer(), y0, g.height());
#endif
  if (y0 + g.height() <= 180) return;
  const Day& d = v.r.day;
  char b[64];
  if (v.morning) snprintf(b, sizeof b, "좋은 아침이에요");
  else snprintf(b, sizeof b, "%d월 %d일 %s요일", d.m, d.d, WDAY[d.wd]);
  text(g, &f16, CREAM, 14, 184 - y0, b);
  for (int i = 0; i < d.stars; i++) text(g, &f16, GOLD, 306 - (d.stars - i) * 17, 184 - y0, "★");
  text(g, &f26, GOLD, 13, 204 - y0, v.r.head);
}
void uiPage(G& g, int y0, Page p, const View& v) {
  if (p == PAGE_SCENE) return uiScene(g, y0, v);
  if (p == PAGE_TODAY) today(g, y0, v); else if (p == PAGE_DETAIL) detail(g, y0, v);
  else if (p == PAGE_MONEY) money(g, y0, v); else if (p == PAGE_LOVE) love(g, y0, v);
  else if (p == PAGE_WEEK) week(g, y0, v); else if (p == PAGE_MONTH) month(g, y0, v); else if (p == PAGE_FUTURE) future(g, y0, v); else era(g, y0, v);
}
void uiMessage(G& g, int y0, const char* t, const char* a, const char* b) {
  g.fillScreen(BG);
  text(g, &f26, GOLD, 160, 72 - y0, t, top_center);
  text(g, &f18, CREAM, 160, 118 - y0, a, top_center);
  text(g, &f18, SOFT, 160, 146 - y0, b, top_center);
}
void uiSetup(G& g, int y0, const char* ap, const char* pass) {
  g.fillScreen(BG);
  char qr[96];
  snprintf(qr, sizeof qr, "WIFI:T:WPA;S:%s;P:%s;;", ap, pass);
  text(g, &f26, GOLD, 160, 12 - y0, "와이파이 연결", top_center);
  g.fillRect(10, 56 - y0, 136, 136, 0xFFFFFFu);
  g.qrcode(qr, 16, 62 - y0, 124, 4);
  text(g, &f16, SOFT, 158, 56 - y0, "휴대폰으로 찍거나");
  text(g, &f16, SOFT, 158, 77 - y0, "아래에 연결하세요");
  text(g, &f16, CREAM, 158, 104 - y0, ap);
  text(g, &f16, SOFT, 158, 132 - y0, "비밀번호");
  text(g, &f18, GOLD, 158, 154 - y0, pass);
  text(g, &f16, CREAM, 160, 204 - y0, "열린 화면에서 집 와이파이를 고르세요", top_center);
}
int uiWorstFit(const char** worst) {
  static G g; g.setColorDepth(16); if (!g.getBuffer()) g.createSprite(8, 8);
  int bad = 0;
  auto fit = [&](const lgfx::IFont* f, const char* s, int w, int lines) {
    if (para(g, f, 0, 0, 0, w, 1, s, false) > lines) { bad++; *worst = s; printf("does not fit: %s\n", s); }
  };
  char b[300];
  auto pairs = [&](const char* m, const char* const* a, int n) {
    for (int i = 0; i < n; i++) { snprintf(b, sizeof b, "%s %s", m, a[i]); fit(&f18, b, 296, 4); snprintf(b, sizeof b, "%s %s", a[i], m); fit(&f18, b, 296, 4); }
  };
  for (auto& r : BRANCH) for (auto s : r) { pairs(s, ADV_HIGH, HIGH_N); pairs(s, ADV_MID, MID_N); pairs(s, ADV_LOW, LOW_N); }
  auto two = [&](const char* m, const char* const* a, int n, int w) { for (int i = 0; i < n; i++) { snprintf(b, sizeof b, "%s %s", m, a[i]); fit(&f18, b, w, 4); } };
  for (auto& r : MONEY) for (auto s : r) two(s, MONEY_TIP, MONEY_TIP_N, 292);
  for (auto& r : LOVE) for (auto s : r) two(s, LOVE_TIP, LOVE_TIP_N, 296);
  for (auto s : MONEY_WORD) fit(&f16, s, 184, 1);
  for (auto s : LOVE_WORD) fit(&f16, s, 184, 1);
  for (auto& r : HEAD) for (auto s : r) fit(&f26, s, 298, 1);
  for (auto& r : TEN) for (auto s : r) fit(&f18, s, 244, 2);
  for (auto& r : MOON) for (auto s : r) fit(&f18, s, 244, 2);
  for (auto& r : NUM) for (auto s : r) fit(&f18, s, 244, 2);
  for (auto& r : WEEK) for (auto s : r) fit(&f18, s, 300, 3);
  for (auto& r : MONTH_TEN) for (auto s : r) fit(&f18, s, 194, 5);
  for (auto& r : MONTH_NUM) for (auto s : r) fit(&f18, s, 300, 1);
  for (auto& r : YEAR_TEN) for (auto s : r) fit(&f18, s, 296, 3);
  for (auto s : ERA) fit(&f18, s, 296, 3);
  return bad;
}
