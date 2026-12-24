// Saju, moon-sign and numerology calculations. No hardware code, so it also runs on the Mac.
#pragma once
#include <cstdint>

struct Birth {
  int y, m, d, hour, min; // local clock time at the place of birth
  bool timeKnown;
  double utcOffset;       // hours ahead of UTC at the place of birth
  bool female;            // tradition uses this only for the direction of the ten-year periods
};
struct Pillars { int stem[4], br[4]; bool hour; };   // year, month, day, hour
void setBirth(const Birth& b);       // starts out as include/personal.h
Pillars birthPillars();
int birthSign(), lifePath();         // sun sign, 0 = Aries; life path 1..9

struct Day {
  long n;                 // days since 1970-01-01
  int y, m, d, wd;        // wd: 0 = Sunday
  int stem, br;           // day pillar
  int mStem, mBr;         // month pillar (changes at the solar terms)
  int yStem, yBr;         // year pillar (changes at 입춘)
  int rel;                // day branch against the birth day's branch: 0 same, 1 육합, 2-3 삼합, 4 충, 5 해, 6-11 neutral
  int ten;                // 십신 of the day stem against the birth day's stem: 0 비견 .. 9 정인
  float elong, decl;      // moon minus sun; sun's declination (degrees)
  int moon, phase;        // moon sign 0 = Aries, phase 0..7 (0 new, 4 full)
  int num;                // personal day number 1..9
  int score;              // 0..100
  int stars, level;       // 2..5 stars; level 0 gentle, 1 calm, 2 bright
};

struct Reading {
  Day day;
  const char *head, *main, *advice, *saju, *moon, *num;   // Korean text
  bool adviceFirst;
  const char *money, *moneyTip, *love, *loveTip;
  int moneyLv, loveLv, hour, kin[2];                      // levels 1..5; best 시진 (branch) for money; animals that suit the day
  int el, color, luckyNum;                                // 오행 0 목 1 화 2 토 3 금 4 수
};

struct Outlook {
  Day week[7]; int today, best, careful; const char* weekText;
  Day monthMid; const char *monthText, *monthNum; int monthNo; int good[3];
  struct Year { int y, stem, br, ten, num; const char* text; } year[2];
  struct Era { int stem, br, y, m; const char* text; } era[2];   // current and next 대운
};

long daysFrom(int y, int m, int d);
Day dayOf(long n);
double sunLon(double jd);
double moonLon(double jd);
double eraStartAge();                 // age in years at the first 대운
class Fortune {
 public:
  Reading read(long n);               // same date always gives the same reading
 private:
  void add(const Day& d);
  long upTo_ = -1;
  uint16_t moon_[12], num_[9], level_[3];
};
Outlook outlook(long n);
