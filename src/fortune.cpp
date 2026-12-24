#include "fortune.h"
#include <cmath>
#include <cstring>
#include "config.h"
#include "text.h"
#include "luck_text.h"

static const double NOON_UTC = 12 - (UTC_OFFSET);
static const long EPOCH = 20454;         // 2026-01-01: sentence rotation starts here

static double norm(double a) { a = fmod(a, 360.0); return a < 0 ? a + 360.0 : a; }
static double sd(double deg) { return sinf((float)(norm(deg) * 0.017453292519943295)); }

long daysFrom(int y, int m, int d) {
  y -= m <= 2;
  long era = (y >= 0 ? y : y - 399) / 400;
  unsigned yoe = (unsigned)(y - era * 400), doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + (long)doe - 719468;
}
static void civil(long z, int& y, int& m, int& d) {
  z += 719468;
  long era = (z >= 0 ? z : z - 146096) / 146097;
  unsigned doe = (unsigned)(z - era * 146097);
  unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
  d = doy - (153 * mp + 2) / 5 + 1;
  m = mp < 10 ? mp + 3 : mp - 9;
  y = (int)(yoe + era * 400) + (m <= 2);
}
// Apparent solar longitude, good to about 0.01 degree.
double sunLon(double jd) {
  double T = (jd - 2451545.0) / 36525.0;
  double M = 357.52911 + 35999.05029 * T;
  double C = (1.914602 - 0.004817 * T) * sd(M) + 0.019993 * sd(2 * M) + 0.000289 * sd(3 * M);
  return norm(280.46646 + 36000.76983 * T + C - 0.00569 - 0.00478 * sd(125.04 - 1934.136 * T));
}
// Lunar longitude, main terms only, good to about 0.1 degree.
double moonLon(double jd) {
  double T = (jd - 2451545.0) / 36525.0;
  double L = 218.3164477 + 481267.88123421 * T, D = 297.8501921 + 445267.1114034 * T;
  double M = 357.5291092 + 35999.0502909 * T, P = 134.9633964 + 477198.8675055 * T;
  double F = 93.272095 + 483202.0175233 * T;
  return norm(L + 6.288774 * sd(P) + 1.274027 * sd(2 * D - P) + 0.658314 * sd(2 * D) + 0.213618 * sd(2 * P) -
              0.185116 * sd(M) - 0.114332 * sd(2 * F) + 0.058793 * sd(2 * D - 2 * P) +
              0.057066 * sd(2 * D - M - P) + 0.053322 * sd(2 * D + P) + 0.045758 * sd(2 * D - M) -
              0.040923 * sd(M - P) - 0.03472 * sd(D) - 0.030383 * sd(M + P) + 0.015327 * sd(2 * D - 2 * F));
}
static int digits(int n) {
  while (n > 9) { int s = 0; for (; n; n /= 10) s += n % 10; n = s; }
  return n;
}

// ---- the birth chart. Everything personal is worked out here from include/personal.h.
static const int BR_EL[12] = {4, 2, 0, 0, 2, 1, 1, 2, 3, 3, 2, 4};       // element of each branch: 0 목 1 화 2 토 3 금 4 수
static struct Chart {
  Birth b;
  Pillars p;
  double jd, age0, mean, sd;
  int sun, path, monthGz, dir;           // dir: ten-year periods run forwards (1) or backwards (-1)
  int row[12];                           // relation of each branch to the birth day's branch
  int need[5], fav[5];                   // points for each element; elements from most to least helpful
  double pts[10][12];
} ch;
static bool ready = false;

// Year and month pillars. The year turns at 입춘 (sun at 315 degrees), months at every 절.
static void yearMonth(int y, int m, double sun, int& ys, int& yb, int& ms, int& mb) {
  if (m <= 2 && sun < 315.0 && sun > 180.0) y--;
  ys = ((y - 4) % 10 + 10) % 10; yb = ((y - 4) % 12 + 12) % 12;
  int mi = (int)(norm(sun - 315.0) / 30.0);              // 0 = 인월
  mb = (mi + 2) % 12;
  ms = ((ys % 5) * 2 + 2 + mi) % 10;
}
static int dayGz(long n) { return (int)(((n + 2440588 + 49) % 60 + 60) % 60); }
static int six(int b) { return (13 - b) % 12; }          // 육합 partner
static int harm(int b) { return (19 - b) % 12; }         // 해 partner
static bool punish(int a, int b) {                       // 형
  static const int8_t P[6][2] = {{0, 3}, {2, 5}, {5, 8}, {2, 8}, {1, 10}, {10, 7}};
  for (auto& q : P) if ((q[0] == a && q[1] == b) || (q[0] == b && q[1] == a)) return true;
  return false;
}
// These weights are this project's own reading, not a standard table.
static double relation(int a, int b) {
  int d = (a - b + 12) % 12;
  if (d == 6) return -18;
  double s = d == 0 ? 4 : d == 4 || d == 8 ? 10 : a == six(b) ? 14 : a == harm(b) ? -6 : 0;
  return s - (punish(a, b) ? 8 : 0);
}
static int tenOf(int stem) {                             // 십신 against the birth day's stem
  int me = ch.p.stem[2];
  return ((stem / 2 - me / 2 + 5) % 5) * 2 + ((stem ^ me) & 1);
}
void setBirth(const Birth& b) {
  ch.b = b;
  double h = b.timeKnown ? b.hour + b.min / 60.0 : 12;
  long n = daysFrom(b.y, b.m, b.d);
  ch.jd = n + 2440587.5 + (h - b.utcOffset) / 24.0;
  double sun = sunLon(ch.jd);
  Pillars& p = ch.p;
  yearMonth(b.y, b.m, sun, p.stem[0], p.br[0], p.stem[1], p.br[1]);
  int gz = dayGz(n);
  p.stem[2] = gz % 10; p.br[2] = gz % 12;
  p.hour = b.timeKnown;
  p.br[3] = ((int)(h + 1) / 2) % 12;
  p.stem[3] = (((p.stem[2] + (h >= 23)) % 5) * 2 + p.br[3]) % 10;
  ch.sun = (int)(sun / 30.0) % 12;
  ch.path = digits(digits(b.y) + digits(b.m) + digits(b.d));

  // Which elements help: if the birth day's own element is well supported, those that use its strength; if not, those that feed it.
  double w[5] = {};
  int me = p.stem[2] / 2, pillars = p.hour ? 4 : 3;
  for (int i = 0; i < pillars; i++) { w[p.stem[i] / 2] += 1; w[BR_EL[p.br[i]]] += i == 1 ? 2 : 1; }
  double total = 0, value[5]; for (double v : w) total += v;
  bool strong = w[me] + w[(me + 4) % 5] > total / 2;
  for (int e = 0; e < 5; e++) {
    int r = (e - me + 5) % 5;
    bool feeds = r == 0 || r == 4;
    value[e] = (feeds != strong ? 2.5 : -2.5) - w[e] - e * .01;
    ch.fav[e] = e;
  }
  for (int i = 0; i < 5; i++) for (int j = i + 1; j < 5; j++) if (value[ch.fav[j]] > value[ch.fav[i]]) { int t = ch.fav[i]; ch.fav[i] = ch.fav[j]; ch.fav[j] = t; }
  static const int PTS[5] = {20, 12, 4, 0, -8};
  for (int i = 0; i < 5; i++) ch.need[ch.fav[i]] = PTS[i];

  // ROW: which row of sentences each branch uses.
  int d = p.br[2], next = 6;
  for (int i = 0; i < 12; i++) ch.row[i] = -1;
  ch.row[d] = 0; ch.row[six(d)] = 1; ch.row[(d + 4) % 12] = 2; ch.row[(d + 8) % 12] = 3; ch.row[(d + 6) % 12] = 4; ch.row[harm(d)] = 5;
  for (int i = 1; i < 12; i++) if (ch.row[(d + i) % 12] < 0) ch.row[(d + i) % 12] = next++;

  // Points for each of the sixty day pillars, then their average and spread, so every chart gets a fair mix of days.
  double sum = 0, sq = 0;
  for (int g = 0; g < 60; g++) {
    double s = ch.need[g % 10 / 2] + relation(g % 12, d);
    for (int i = 0; i < pillars; i++) if (i != 2) s += .35 * relation(g % 12, p.br[i]);
    ch.pts[g % 10][g % 12] = s; sum += s; sq += s * s;
  }
  ch.mean = sum / 60; ch.sd = sqrt(sq / 60 - ch.mean * ch.mean);

  // Ten-year periods: count from birth to the next or previous 절; 3 days = 1 year.
  for (int g = 0; g < 60; g++) if (g % 10 == p.stem[1] && g % 12 == p.br[1]) ch.monthGz = g;
  ch.dir = (p.stem[0] % 2 == 0) != b.female ? 1 : -1;
  double into = fmod(norm(sun - 15.0), 30.0), goal = ch.dir > 0 ? 30 - into : into, lo = 0, hi = 33;
  for (int i = 0; i < 40; i++) {
    double mid = (lo + hi) / 2, gone = ch.dir > 0 ? norm(sunLon(ch.jd + mid) - sun) : norm(sun - sunLon(ch.jd - mid));
    if (gone > 180) gone = 0;
    if (gone < goal) lo = mid; else hi = mid;
  }
  ch.age0 = hi / 3.0;
  ready = true;
}
static void need() {
  if (!ready) setBirth({BIRTH_YEAR, BIRTH_MONTH, BIRTH_DAY, BIRTH_HOUR, BIRTH_MINUTE, BIRTH_TIME_KNOWN != 0, BIRTH_UTC_OFFSET, BIRTH_FEMALE != 0});
}
Pillars birthPillars() { need(); return ch.p; }
int birthSign() { need(); return ch.sun; }
int lifePath() { need(); return ch.path; }
double eraStartAge() { need(); return ch.age0; }
static int personalYear(int y) { return digits(digits(ch.b.m) + digits(ch.b.d) + digits(y)); }

static const int NUM_PTS[10] = {0, 2, 0, 3, -2, 2, 5, -2, 4, 5};
static int moonPts(int sign) {                           // the moon's angle to the birth sun sign
  static const int A[12] = {6, 0, 4, -6, 8, 0, -6, 0, 8, -6, 4, 0};
  return A[(sign - ch.sun + 12) % 12];
}

Day dayOf(long n) {
  need();
  Day r;
  r.n = n;
  civil(n, r.y, r.m, r.d);
  r.wd = (int)(((n + 4) % 7 + 7) % 7);
  int gz = dayGz(n);
  r.stem = gz % 10; r.br = gz % 12;
  double jd = n + 2440587.5 + NOON_UTC / 24.0, sun = sunLon(jd), moon = moonLon(jd);
  yearMonth(r.y, r.m, sun, r.yStem, r.yBr, r.mStem, r.mBr);
  r.ten = tenOf(r.stem);
  r.rel = ch.row[r.br];
  r.moon = (int)(moon / 30.0) % 12;
  r.elong = (float)norm(moon - sun);
  r.decl = asinf(0.39779f * (float)sd(sun)) * 57.29578f;
  r.phase = (int)(norm(moon - sun + 22.5) / 45.0) % 8;
  r.num = digits(personalYear(r.y) + digits(r.m) + digits(r.d));
  int s = (int)lround(57 + 17 * (ch.pts[r.stem][r.br] - ch.mean) / ch.sd) + moonPts(r.moon) + NUM_PTS[r.num] + (r.num == ch.path ? 4 : 0);
  if ((r.rel == 4 || r.rel == 5) && s > 55) s = 55;       // 충 and 해 days stay calm
  r.score = s < 0 ? 0 : s > 100 ? 100 : s;
  r.level = r.score < 49 ? 0 : r.score < 64 ? 1 : 2;
  r.stars = r.score < 40 ? 2 : r.score < 56 ? 3 : r.score < 74 ? 4 : 5;
  return r;
}

void Fortune::add(const Day& d) { moon_[d.moon]++; num_[d.num - 1]++; level_[d.level]++; }

Reading Fortune::read(long n) {
  if (n < EPOCH) n = EPOCH;
  if (upTo_ < 0 || n < upTo_) {
    memset(moon_, 0, sizeof moon_); memset(num_, 0, sizeof num_); memset(level_, 0, sizeof level_);
    upTo_ = EPOCH - 1;
  }
  while (upTo_ < n) add(dayOf(++upTo_));
  Reading r;
  Day& d = r.day;
  d = dayOf(n);
  // Take the next unused sentence of each kind, so none returns until its whole set is used.
  r.head = HEAD[d.ten][(n / 10) % 4];
  r.main = BRANCH[d.rel][(n / 12) % 6];
  r.saju = TEN[d.ten][(n / 10) % 7];
  r.moon = MOON[d.moon][(moon_[d.moon] - 1) % 9];
  r.num = NUM[d.num - 1][(num_[d.num - 1] - 1) % NUM_N];
  int k = level_[d.level] - 1;
  r.advice = d.level == 0 ? ADV_LOW[k % LOW_N] : d.level == 1 ? ADV_MID[k % MID_N] : ADV_HIGH[k % HIGH_N];
  r.adviceFirst = n % 3 == 2;
  static const int LUCK[10] = {0, 0, 1, 2, 0, 1, 0, 2, 1, 0};   // turns among the three most helpful elements
  r.el = ch.fav[LUCK[d.stem]];
  r.color = (int)((n / 5) % 5);
  static const int NUMS[5][2] = {{3, 8}, {2, 7}, {5, 10}, {4, 9}, {1, 6}};
  r.luckyNum = NUMS[r.el][d.num % 2];

  // Money: by the 십신, better when the branch is the 재성 element or feeds it. Relationships: the birth day's branch stands for people close by.
  static const int M10[10] = {50, 30, 78, 66, 92, 88, 40, 62, 38, 54};
  static const int LREL[12] = {60, 95, 85, 85, 32, 38, 64, 64, 64, 64, 64, 64};
  static const int L10[10] = {0, -5, 5, 0, 5, 5, -5, 5, -3, 5};
  int e = (BR_EL[d.br] - ch.p.stem[2] / 2 + 5) % 5;       // 0 own element, 1 feeds money, 2 money
  int m = M10[d.ten] + (e == 2 ? 6 : e == 1 ? 4 : e == 0 ? -6 : 0) + (d.num == 8 || d.num == 4 ? 5 : 0) + (d.moon == 1 || d.moon == 5 || d.moon == 9 ? 4 : 0);
  int l = LREL[d.rel] + L10[d.ten] + (d.num == 6 || d.num == 2 ? 5 : 0) + (d.moon == 3 || d.moon == 6 || d.moon == 11 ? 4 : 0);
  auto level = [](int s) { return s < 42 ? 1 : s < 56 ? 2 : s < 70 ? 3 : s < 84 ? 4 : 5; };
  r.moneyLv = level(m); r.loveLv = level(l);
  r.money = MONEY[d.ten][(n / 10) % 7];
  r.moneyTip = MONEY_TIP[n % MONEY_TIP_N];
  r.love = LOVE[d.rel][(n / 12) % 6];
  r.loveTip = LOVE_TIP[n % LOVE_TIP_N];
  // 육합 partner of the day, then 삼합: first one that is a waking hour.
  int c[3] = {six(d.br), (d.br + 4) % 12, (d.br + 8) % 12};
  r.hour = 6;
  for (int i = 2; i >= 0; i--) if (c[i] >= 4 && c[i] <= 10) r.hour = c[i];
  r.kin[0] = c[0]; r.kin[1] = c[1];
  return r;
}

Outlook outlook(long n) {
  Outlook o;
  Day t = dayOf(n);
  long mon = n - (t.wd + 6) % 7;
  o.today = (int)(n - mon); o.best = o.careful = 0;
  for (int i = 0; i < 7; i++) {
    o.week[i] = dayOf(mon + i);
    if (o.week[i].score > o.week[o.best].score) o.best = i;
    if (o.week[i].score < o.week[o.careful].score) o.careful = i;
  }
  int part = o.best < 2 ? 0 : o.best < 5 ? 1 : 2;
  o.weekText = WEEK[part][(mon / 7) % 8];

  o.monthMid = dayOf(daysFrom(t.y, t.m, 15));             // the pillar covering most of the calendar month
  int mk = t.y * 12 + t.m;
  o.monthText = MONTH_TEN[tenOf(o.monthMid.mStem)][(mk / 10) % 3];
  o.monthNo = digits(personalYear(t.y) + digits(t.m));
  o.monthNum = MONTH_NUM[o.monthNo - 1][(mk / 9) % 2];
  long first = daysFrom(t.y, t.m, 1), next = t.m == 12 ? daysFrom(t.y + 1, 1, 1) : daysFrom(t.y, t.m + 1, 1);
  int len = (int)(next - first), best[3] = {-1, -1, -1}, sc[3] = {-1, -1, -1};
  for (int i = 0; i < len; i++) {
    int s = dayOf(first + i).score;
    for (int k = 0; k < 3; k++) if (s > sc[k]) {
      for (int j = 2; j > k; j--) { sc[j] = sc[j - 1]; best[j] = best[j - 1]; }
      sc[k] = s; best[k] = i + 1; break;
    }
  }
  for (int a = 0; a < 2; a++) for (int b = 0; b < 2 - a; b++) if (best[b] > best[b + 1]) { int x = best[b]; best[b] = best[b + 1]; best[b + 1] = x; }
  for (int k = 0; k < 3; k++) o.good[k] = best[k];

  int sy = t.yStem == ((t.y - 4) % 10) ? t.y : t.y - 1;
  for (int k = 0; k < 2; k++) {
    auto& Y = o.year[k];
    Y.y = sy + k; Y.stem = (Y.y - 4) % 10; Y.br = (Y.y - 4) % 12; Y.ten = tenOf(Y.stem); Y.num = personalYear(Y.y);
    Y.text = YEAR_TEN[Y.ten][(Y.y / 10) % 2];
  }
  double age = (n + 2440588.0 - ch.jd) / 365.2425;
  int e = (int)floor((age - ch.age0) / 10.0);             // 0 = first period, -1 = childhood before it
  if (e < -1) e = -1;
  for (int k = 0; k < 2; k++) {
    int gz = ((ch.monthGz + ch.dir * (e + k + 1)) % 60 + 60) % 60, y, m, d;
    civil((long)floor(ch.jd + (ch.age0 + 10 * (e + k)) * 365.2425 - 2440587.5), y, m, d);
    o.era[k] = {gz % 10, gz % 12, y, m, ERA[tenOf(gz % 10)]};
  }
  return o;
}
