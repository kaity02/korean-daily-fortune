// Living 일월오봉도: sun, moon and five peaks, lit by the real time of day.
#pragma once
#include <cstdint>
struct SceneState {
  float hour;      // local standard time, 0..24
  float decl;      // sun's declination, degrees
  float elong;     // moon minus sun, 0 new .. 180 full
  int month;       // picks snow, petals, fireflies or leaves
  int el, level;   // glowing peak; misty (0) to clear (2)
};
void sceneSet(const SceneState& s);
void sceneFrame(uint32_t ms);                           // call once per frame
void sceneBand(uint16_t* out, int y0, int rows);        // 320 wide, byte-swapped RGB565
void sceneClip(int x0, int x1);                         // limit painting to these columns
