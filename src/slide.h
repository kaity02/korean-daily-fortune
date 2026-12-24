// Slides between pages using the screen chip's own scrolling.
// d is how far the content has moved: 0 = this page, +320 = next page, -320 = previous page.
// With a scroll of d, screen column x shows stored column (x + d) mod 320, so each neighbour is
// simply painted at its normal place, only in the columns that have just come into view.
#pragma once
template <class Draw, class Scroll>   // draw(which, x0, x1): which is -1, 0 or +1.  scroll(0..319)
void slideMove(int& d, int to, Draw draw, Scroll scroll) {
  const int W = 320;
  if (to > W) to = W;
  if (to < -W) to = -W;
  if (to == d) return;
  if ((d > 0 && to < 0) || (d < 0 && to > 0)) slideMove(d, 0, draw, scroll);   // back through this page
  int from = d;
  d = to;
  scroll((to + W) % W);
  if (from >= 0 && to >= 0) { if (to > from) draw(1, from, to); else draw(0, to, from); }
  else { if (to < from) draw(-1, W + to, W + from); else draw(0, W + from, W + to); }
}
