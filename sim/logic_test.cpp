// Checks the calendar and astronomy against known values, then ten years of readings for many made-up birth dates.
#include "../src/fortune.h"
#include "../src/text.h"
#include "../src/luck_text.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <string>
static int fails = 0;
static void ck(bool ok, const char* w) { printf("%s %s\n", ok ? "ok  " : "FAIL", w); if (!ok) fails++; }
static std::string gz(int s, int b) { return std::string(STEMS[s]) + BRS[b]; }
int main(int argc, char** argv) {
  int births = argc > 1 ? atoi(argv[1]) : 240;
  auto jd = [](int y, int m, int d, double h) { return daysFrom(y, m, d) + 2440587.5 + h / 24; };
  // Meeus worked examples and well-known events (UT)
  ck(fabs(sunLon(jd(1992, 10, 13, 0)) - 199.909) < 0.01, "sun 1992-10-13 (Meeus 25.a)");
  ck(fabs(moonLon(jd(1992, 4, 12, 0)) - 133.163) < 0.15, "moon 1992-04-12 (Meeus 47.a)");
  double t = jd(2000, 1, 21, 4.67), e = fmod(moonLon(t) - sunLon(t) - 180 + 900, 360) - 180; ck(fabs(e) < 0.4, "full moon 2000-01-21 04:40 UT");
  double q = sunLon(jd(2000, 3, 20, 7.583)); ck(q < 0.02 || q > 359.98, "equinox 2000-03-20 07:35 UT");
  Day x = dayOf(daysFrom(2000, 1, 1)); ck(gz(x.stem, x.br) == "무오", "2000-01-01 is 무오일");
  Day a = dayOf(daysFrom(2024, 2, 10)); ck(gz(a.yStem, a.yBr) == "갑진" && gz(a.mStem, a.mBr) == "병인" && gz(a.stem, a.br) == "갑진", "2024-02-10 is 갑진년 병인월 갑진일");
  Day c = dayOf(daysFrom(2024, 2, 3)); ck(gz(c.yStem, c.yBr) == "계묘", "the saju year turns at 입춘");
  setBirth({2000, 1, 1, 12, 0, true, 9, true}); Pillars p = birthPillars();
  ck(gz(p.stem[0], p.br[0]) == "기묘" && gz(p.stem[1], p.br[1]) == "병자" && gz(p.stem[2], p.br[2]) == "무오" && gz(p.stem[3], p.br[3]) == "무오", "sample birth is 기묘 병자 무오 무오");
  ck(birthSign() == 9 && lifePath() == 4, "sample birth: 염소자리, life path 4");
  Outlook o = outlook(daysFrom(2026, 6, 1)); ck(gz(o.era[0].stem, o.era[0].br) == "기묘" && gz(o.era[1].stem, o.era[1].br) == "경진", "sample ten-year periods at 26: 기묘, then 경진");

  long n0 = daysFrom(2026, 1, 1), N = 3653; int worst = 9999, repeats = 0, clash = 0, odd = 0, hour = 0, unsteady = 0, lowMin = 9999, lowMax = 0, highMin = 9999, highMax = 0; unsigned seed = 1;
  auto rnd = [&](int lo, int hi) { seed = seed * 1103515245u + 12345u; return lo + (int)((seed >> 16) % (unsigned)(hi - lo + 1)); };
  std::set<int> masters, dayPillars;
  for (int k = 0; k < births; k++) {
    Birth b = {rnd(1930, 2024), rnd(1, 12), rnd(1, 28), rnd(0, 23), rnd(0, 59), k % 5 != 0, (double)rnd(-8, 12), k % 2 == 0};
    setBirth(b); Pillars pl = birthPillars(); masters.insert(pl.stem[2]); dayPillars.insert(pl.stem[2] * 12 + pl.br[2]);
    if (eraStartAge() < 0 || eraStartAge() > 10.7) odd++;
    Fortune f; std::map<const char*, long> last; std::set<std::string> full; int lv[3] = {};
    for (long n = n0; n < n0 + N; n++) {
      Reading r = f.read(n); lv[r.day.level]++;
      if (r.day.level == 2 && (r.day.rel == 4 || r.day.rel == 5)) clash++;
      if ((r.day.ten == 4 || r.day.ten == 5) && r.moneyLv < 4) odd++;
      if (r.day.rel == 4 && r.loveLv > 2) odd++;
      if (r.hour < 4 || r.hour > 10) hour++;
      const char* s[9] = {r.main, r.advice, r.saju, r.moon, r.num, r.money, r.moneyTip, r.love, r.loveTip}; std::string all;
      for (auto z : s) { auto it = last.find(z); if (it != last.end()) worst = std::min(worst, (int)(n - it->second)); last[z] = n; all += z; }
      repeats += !full.insert(all).second;
    }
    Fortune g; unsteady += std::string(g.read(n0 + 500).advice) != f.read(n0 + 500).advice;
    lowMin = std::min(lowMin, lv[0]); lowMax = std::max(lowMax, lv[0]); highMin = std::min(highMin, lv[2]); highMax = std::max(highMax, lv[2]);
  }
  printf("%d birth dates, %zu of 10 day stems, %zu of 60 day pillars; gentle days %d-%d%%, bright days %d-%d%%; shortest gap %d days\n", births, masters.size(), dayPillars.size(),
         (int)(lowMin * 100 / N), (int)(lowMax * 100 / N), (int)(highMin * 100 / N), (int)(highMax * 100 / N), worst);
  ck(masters.size() == 10, "every day stem was tried");
  ck(worst > 45, "no daily sentence returns within 45 days"); ck(repeats == 0, "no full reading repeats in ten years");
  ck(clash == 0, "no bright advice on 충 and 해 days"); ck(odd == 0, "재성 days are good for money, 충 days gentle for relationships"); ck(hour == 0, "money hour is always a waking hour");
  ck(unsteady == 0, "same date, same reading");
  return fails;
}
