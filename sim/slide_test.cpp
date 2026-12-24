// Drags back and forth at random and checks that every screen column shows what a perfect slide would.
#include <cstdio>
#include <cstdlib>
#include "../src/slide.h"
int main() {
  int ram[320], sc = 0, d = 0, bad = 0, moves = 0;            // page * 1000 + column
  srand(7);
  for (int run = 0; run < 400; run++) {
    int page = 5; for (int x = 0; x < 320; x++) ram[x] = page * 1000 + x; d = 0; sc = 0;
    auto draw = [&](int w, int a, int b) { if (a < 0 || b > 320 || a >= b) bad++; for (int x = a; x < b; x++) ram[x] = (page + w) * 1000 + x; };
    auto scroll = [&](int s) { sc = s; };
    for (int i = 0; i < 60; i++, moves++) {
      int to = i == 59 ? (rand() % 3 - 1) * 320 : rand() % 760 - 380;
      slideMove(d, to, draw, scroll);
      for (int x = 0; x < 320; x++) { int v = x + d, p = page + (v < 0 ? -1 : v >= 320 ? 1 : 0), want = p * 1000 + (v + 320) % 320; if (ram[(x + sc) % 320] != want) bad++; }
    }
    if (sc != 0) bad++;                                     // a finished slide always leaves scrolling at zero
  }
  printf("%s slide: %d moves, %d wrong columns\n", bad ? "FAIL" : "ok  ", moves, bad);
  return bad != 0;
}
